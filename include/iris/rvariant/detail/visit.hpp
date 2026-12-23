#ifndef IRIS_ZZ_RVARIANT_DETAIL_VISIT_HPP
#define IRIS_ZZ_RVARIANT_DETAIL_VISIT_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

// IWYU pragma: private, include <iris/rvariant.hpp>

#include <iris/rvariant/detail/variant_storage.hpp>
#include <iris/rvariant/variant_helper.hpp>
#include <iris/rvariant/rvariant_fwd.hpp>

#include <iris/type_list.hpp>
#include <iris/type_traits.hpp>

#include <concepts>
#include <variant> // std::bad_variant_access
#include <utility>
#include <functional>
#include <type_traits>

#include <cstddef>
#include <cassert>

namespace iris {

namespace detail {

[[noreturn]] inline void throw_bad_variant_access()
{
    throw std::bad_variant_access{};
}

// Each case number is a single token, because an expression such as `(((0) + 64) + 16) + 4`
// is duplicated for each use in `def` and bloats the preprocessed code
#define IRIS_VISIT_CASES_4(def, hi, a, b, c, d) \
    def(0x ## hi ## a); \
    def(0x ## hi ## b); \
    def(0x ## hi ## c); \
    def(0x ## hi ## d)

#define IRIS_VISIT_CASES_16(def, hi) \
    IRIS_VISIT_CASES_4(def, hi, 0, 1, 2, 3); \
    IRIS_VISIT_CASES_4(def, hi, 4, 5, 6, 7); \
    IRIS_VISIT_CASES_4(def, hi, 8, 9, A, B); \
    IRIS_VISIT_CASES_4(def, hi, C, D, E, F)

#define IRIS_VISIT_CASES_64(def, a, b, c, d) \
    IRIS_VISIT_CASES_16(def, a); \
    IRIS_VISIT_CASES_16(def, b); \
    IRIS_VISIT_CASES_16(def, c); \
    IRIS_VISIT_CASES_16(def, d)

#define IRIS_VISIT_CASES_0(def) \
    IRIS_VISIT_CASES_4(def, 0, 0, 1, 2, 3)

#define IRIS_VISIT_CASES_1(def) \
    IRIS_VISIT_CASES_16(def, 0)

#define IRIS_VISIT_CASES_2(def) \
    IRIS_VISIT_CASES_64(def, 0, 1, 2, 3)

#define IRIS_VISIT_CASES_3(def) \
    IRIS_VISIT_CASES_64(def, 0, 1, 2, 3); \
    IRIS_VISIT_CASES_64(def, 4, 5, 6, 7); \
    IRIS_VISIT_CASES_64(def, 8, 9, A, B); \
    IRIS_VISIT_CASES_64(def, C, D, E, F)

template<std::size_t OverloadSeqSize>
constexpr int visit_strategy =
    OverloadSeqSize <= 4 ? 0 :
    OverloadSeqSize <= 16 ? 1 :
    OverloadSeqSize <= 64 ? 2 :
    OverloadSeqSize <= 256 ? 3 : -1;


template<std::size_t I, class Visitor, class Storage>
struct raw_visit_noexcept
{
    struct lazy_invoke
    {
        static constexpr std::size_t RealI = detail::valueless_unbias<Storage>(I);
        using type = is_nothrow_directly_invocable<
            Visitor,
            std::in_place_index_t<RealI>,
            raw_get_t<RealI, Storage>
        >;
    };

    static constexpr bool value = std::conditional_t<
        !std::remove_cvref_t<Storage>::never_valueless && I == 0,
        std::type_identity<is_nothrow_directly_invocable<
            Visitor,
            std::in_place_index_t<std::variant_npos>,
            Storage
        >>,
        lazy_invoke
    >::type::value;
};

template<class Visitor, class Storage, class Is = std::make_index_sequence<detail::valueless_bias<Storage>(std::remove_cvref_t<Storage>::size)>>
constexpr bool raw_visit_noexcept_all = false;

template<class Visitor, class Storage, std::size_t... Is>
constexpr bool raw_visit_noexcept_all<Visitor, Storage, std::index_sequence<Is...>> = std::conjunction_v<
    raw_visit_noexcept<Is, Visitor, Storage>...
>;

template<class Visitor, class Storage>
using raw_visit_result_t = decltype(std::declval<Visitor>()(
    std::declval<std::in_place_index_t<0>>(), std::declval<raw_get_t<0, Storage>>()
));

template<std::size_t I, class Visitor, class Storage, bool IsNoexcept = raw_visit_noexcept<I, Visitor, Storage>::value>
constexpr raw_visit_result_t<Visitor, Storage>
do_raw_visit(Visitor&& vis, Storage&& storage)  // NOLINT(cppcoreguidelines-rvalue-reference-param-not-moved)
    noexcept(IsNoexcept)
{
    if constexpr (!std::remove_cvref_t<Storage>::never_valueless && I == 0) {
        return static_cast<Visitor&&>(vis)(std::in_place_index<std::variant_npos>, static_cast<Storage&&>(storage));

    } else {
        constexpr std::size_t RealI = valueless_unbias<Storage>(I);
        return static_cast<Visitor&&>(vis)(std::in_place_index<RealI>, detail::raw_get<RealI>(static_cast<Storage&&>(storage)));
    }
}


template<class Visitor, class Storage, bool IsNoexcept = raw_visit_noexcept_all<Visitor, Storage>>
using raw_visit_function_ptr = raw_visit_result_t<Visitor, Storage>(*) (Visitor&&, Storage&&)
    noexcept(IsNoexcept);

template<
    class Visitor, class Storage, bool IsNoexcept = raw_visit_noexcept_all<Visitor, Storage>,
    class Seq = std::make_index_sequence<detail::valueless_bias<Storage>(std::remove_cvref_t<Storage>::size)>
>
struct raw_visit_table;

template<class Visitor, class Storage, bool IsNoexcept, std::size_t... Is>
struct raw_visit_table<Visitor, Storage, IsNoexcept, std::index_sequence<Is...>>
{
    static constexpr raw_visit_function_ptr<Visitor, Storage, IsNoexcept> table[] = {
        &do_raw_visit<Is, Visitor, Storage, IsNoexcept>...
    };
};

// --------------------------------------------

// When `raw_visit` is well-inlined,
// GCC yields false-positive "-Wmaybe-uninitialized" on
// the inactive `case` branch regardless of the actual
// value of `(n)`.
#ifdef NDEBUG // Release build
#if defined(__GNUC__) && !defined(__clang__)
# define IRIS_RVARIANT_DISABLE_UNINITIALIZED_WARNING_BEGIN \
    _Pragma("GCC diagnostic push") \
    _Pragma("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")

# define IRIS_RVARIANT_DISABLE_UNINITIALIZED_WARNING_END \
    _Pragma("GCC diagnostic pop")

#else // non-GCC
# define IRIS_RVARIANT_DISABLE_UNINITIALIZED_WARNING_BEGIN
# define IRIS_RVARIANT_DISABLE_UNINITIALIZED_WARNING_END
#endif

#else // Debug build
# define IRIS_RVARIANT_DISABLE_UNINITIALIZED_WARNING_BEGIN
# define IRIS_RVARIANT_DISABLE_UNINITIALIZED_WARNING_END
#endif

template<bool NeverValueless, int Strategy>
struct raw_visit_dispatch;

template<bool NeverValueless>
struct raw_visit_dispatch<NeverValueless, -1>
{
    template<std::size_t N, class Visitor, class Storage, bool IsNoexcept = raw_visit_noexcept_all<Visitor, Storage>>
    [[nodiscard]] IRIS_FORCEINLINE static constexpr raw_visit_result_t<Visitor, Storage>
    apply(std::size_t const i, [[maybe_unused]] Visitor&& vis, [[maybe_unused]] Storage&& storage)
        noexcept(IsNoexcept)
    {
        constexpr auto const& table = raw_visit_table<Visitor, Storage, IsNoexcept>::table;
        auto const& f = table[i];
        return f(static_cast<Visitor&&>(vis), static_cast<Storage&&>(storage));
    }
};

#define IRIS_RAW_VISIT_NEVER_VALUELESS_CASE(n) \
    case (n): \
        if constexpr ((n) < N) { \
            return static_cast<Visitor&&>(vis)(std::in_place_index<(n)>, detail::raw_get<(n)>(static_cast<Storage&&>(storage))); \
        } else std::unreachable(); [[fallthrough]]

#define IRIS_RAW_VISIT_MAYBE_VALUELESS_CASE(n) \
    case (n) + 1: \
        if constexpr ((n) < N - 1) { \
            return static_cast<Visitor&&>(vis)(std::in_place_index<(n)>, detail::raw_get<(n)>(static_cast<Storage&&>(storage))); \
        } else std::unreachable(); [[fallthrough]]

#if IRIS_CI
# define IRIS_RAW_VISIT_ASSERT(flag_flip, strategy) \
    static_assert(flag_flip std::remove_cvref_t<Storage>::never_valueless); \
    static_assert((1uz << ((strategy) * 2uz)) <= N && N <= (1uz << (((strategy) + 1) * 2uz)));
#else
# define IRIS_RAW_VISIT_ASSERT(flag_flip, strategy)
#endif

#define IRIS_RAW_VISIT_DISPATCH_DEF(strategy) \
    template<> \
    struct raw_visit_dispatch<true, (strategy)> \
    { \
        template<std::size_t N, class Visitor, class Storage, bool IsNoexcept = detail::raw_visit_noexcept_all<Visitor, Storage>> \
        [[nodiscard]] IRIS_FORCEINLINE static constexpr detail::raw_visit_result_t<Visitor, Storage> \
        apply(std::size_t const i, [[maybe_unused]] Visitor&& vis, [[maybe_unused]] Storage&& storage) \
            noexcept(IsNoexcept) \
        { \
            IRIS_RAW_VISIT_ASSERT(!!, strategy) \
            switch (i) { \
            IRIS_VISIT_CASES_ ## strategy (IRIS_RAW_VISIT_NEVER_VALUELESS_CASE); \
            default: std::unreachable(); \
            } \
        } \
    }; \
    template<> \
    struct raw_visit_dispatch<false, (strategy)> \
    { \
        template<std::size_t N, class Visitor, class Storage, bool IsNoexcept = detail::raw_visit_noexcept_all<Visitor, Storage>> \
        [[nodiscard]] IRIS_FORCEINLINE static constexpr detail::raw_visit_result_t<Visitor, Storage> \
        apply(std::size_t const i, [[maybe_unused]] Visitor&& vis, [[maybe_unused]] Storage&& storage) \
            noexcept(IsNoexcept) \
        { \
            IRIS_RAW_VISIT_ASSERT(!, strategy) \
            switch (i) { \
            case 0: return static_cast<Visitor&&>(vis)(std::in_place_index<std::variant_npos>, static_cast<Storage&&>(storage)); \
            IRIS_VISIT_CASES_ ## strategy (IRIS_RAW_VISIT_MAYBE_VALUELESS_CASE); \
            default: std::unreachable(); \
            } \
        } \
    }

IRIS_RAW_VISIT_DISPATCH_DEF(0);
IRIS_RAW_VISIT_DISPATCH_DEF(1);
IRIS_RAW_VISIT_DISPATCH_DEF(2);
IRIS_RAW_VISIT_DISPATCH_DEF(3);

#undef IRIS_RAW_VISIT_NEVER_VALUELESS_CASE
#undef IRIS_RAW_VISIT_MAYBE_VALUELESS_CASE
#undef IRIS_RAW_VISIT_DISPATCH_DEF
#undef IRIS_RAW_VISIT_ASSERT

template<class Variant, class Visitor>
IRIS_FORCEINLINE constexpr raw_visit_result_t<Visitor, forward_storage_t<Variant>>
raw_visit(Variant&& v, Visitor&& vis)  // NOLINT(cppcoreguidelines-missing-std-forward)
    noexcept(raw_visit_noexcept_all<Visitor, forward_storage_t<Variant>>)
{
    constexpr std::size_t N = detail::valueless_bias<Variant>(iris::variant_size_v<std::remove_reference_t<Variant>>);
    return raw_visit_dispatch<std::remove_cvref_t<Variant>::never_valueless, visit_strategy<N>>::template apply<
        N, Visitor, forward_storage_t<Variant>
    >(
        detail::valueless_bias<Variant>(v.index_),
        static_cast<Visitor&&>(vis),
        detail::forward_storage<Variant>(v)
    );
}

// The caller passes the exception specification it already knows,
// because deducing it from every alternative of the visitor is costly
template<bool IsNoexcept, class Variant, class Visitor>
IRIS_FORCEINLINE constexpr raw_visit_result_t<Visitor, forward_storage_t<Variant>>
raw_visit_i(std::size_t const biased_i, Variant&& v, Visitor&& vis)  // NOLINT(cppcoreguidelines-missing-std-forward)
    noexcept(IsNoexcept)
{
#if IRIS_CI
    static_assert(IsNoexcept == raw_visit_noexcept_all<Visitor, forward_storage_t<Variant>>);
#endif
    constexpr std::size_t N = detail::valueless_bias<Variant>(iris::variant_size_v<std::remove_reference_t<Variant>>);
    return raw_visit_dispatch<std::remove_cvref_t<forward_storage_t<Variant>>::never_valueless, visit_strategy<N>>::template apply<
        N, Visitor, forward_storage_t<Variant>, IsNoexcept
    >(
        biased_i,
        static_cast<Visitor&&>(vis),
        detail::forward_storage<Variant>(v)
    );
}


// --------------------------------------------------

template<class Variant>
struct visit_args;

template<class... Ts>
struct visit_args<rvariant<Ts...>&> { using type = type_list<unwrap_recursive_t<Ts>&...>; };
template<class... Ts>
struct visit_args<rvariant<Ts...> const&> { using type = type_list<unwrap_recursive_t<Ts> const&...>; };
template<class... Ts>
struct visit_args<rvariant<Ts...>&&> { using type = type_list<unwrap_recursive_t<Ts>...>; };
template<class... Ts>
struct visit_args<rvariant<Ts...> const&&> { using type = type_list<unwrap_recursive_t<Ts> const...>; };


template<class T0R, class Visitor, class... Args>
concept visit_returns_same = requires(Visitor&& vis, Args&&... args) {
    { static_cast<Visitor&&>(vis)(static_cast<Args&&>(args)...) } -> std::same_as<T0R>;
};

template<class R, class Visitor, class... Args>
concept visit_nothrow = requires(Visitor&& vis, Args&&... args) {
    { static_cast<Visitor&&>(vis)(static_cast<Args&&>(args)...) } noexcept -> nothrow_invoke_convertible<R>;
};

// Folds over the last variant, because instantiating a class for every combination is costly
template<class Visitor, class ArgsList, class... ArgLists>
struct visit_combinations;

template<class Visitor, class... Args, class... LastArgs>
struct visit_combinations<Visitor, type_list<Args...>, type_list<LastArgs...>>
{
    static constexpr bool all_invocable = (directly_invocable<Visitor, Args..., LastArgs> && ...);

    template<class T0R>
    static constexpr bool all_returns_same = (visit_returns_same<T0R, Visitor, Args..., LastArgs> && ...);

    template<class R>
    static constexpr bool all_returns_convertible = (directly_invocable_r<R, Visitor, Args..., LastArgs> && ...);

    template<class R>
    static constexpr bool all_nothrow = (visit_nothrow<R, Visitor, Args..., LastArgs> && ...);
};

template<class Visitor, class... Args, class... Ts, class Next, class... Rest>
struct visit_combinations<Visitor, type_list<Args...>, type_list<Ts...>, Next, Rest...>
{
    static constexpr bool all_invocable =
        (visit_combinations<Visitor, type_list<Args..., Ts>, Next, Rest...>::all_invocable && ...);

    template<class T0R>
    static constexpr bool all_returns_same =
        (visit_combinations<Visitor, type_list<Args..., Ts>, Next, Rest...>::template all_returns_same<T0R> && ...);

    template<class R>
    static constexpr bool all_returns_convertible =
        (visit_combinations<Visitor, type_list<Args..., Ts>, Next, Rest...>::template all_returns_convertible<R> && ...);

    template<class R>
    static constexpr bool all_nothrow =
        (visit_combinations<Visitor, type_list<Args..., Ts>, Next, Rest...>::template all_nothrow<R> && ...);
};

template<class MemberPointer>
struct member_pointer_signature
{
    member_pointer_signature() = delete;

    template<class... Args>
    static std::invoke_result_t<MemberPointer, Args...> operator()(Args&&...)
        noexcept(std::is_nothrow_invocable_v<MemberPointer, Args...>);
};

template<class Visitor, class... Variants>
using visit_combinations_for = visit_combinations<
    std::conditional_t<std::is_member_pointer_v<std::remove_cvref_t<Visitor>>, member_pointer_signature<Visitor>, Visitor>,
    type_list<>,
    typename visit_args<Variants>::type...
>;

// Evaluating the conditions other than `value` is costly, so they are evaluated only for the errors
template<class T0R, class Visitor, class... Variants>
struct visit_check
{
    static constexpr bool value = visit_combinations_for<Visitor, Variants...>::template all_returns_same<T0R>;
    static constexpr bool accepts_all_alternatives = visit_combinations_for<Visitor, Variants...>::all_invocable;

    // In case of `accepts_all_alternatives == false`, this
    // intentionally reports false-positive `true` to avoid
    // two `static_assert` errors.
    static constexpr bool same_return_type = value || !accepts_all_alternatives;
};

template<class R, class Visitor, class... Variants>
struct visit_R_check
{
    static constexpr bool value = visit_combinations_for<Visitor, Variants...>::template all_returns_convertible<R>;

    // Note that this can't be `std::is_invocable_r_v`,
    // because we make sure the conditions for `static_assert` be
    // mutually exclusive in order to provide better errors.
    static constexpr bool accepts_all_alternatives = visit_combinations_for<Visitor, Variants...>::all_invocable;

    // In case of `accepts_all_alternatives == false`, this
    // intentionally reports false-positive `true` to avoid
    // two `static_assert` errors.
    static constexpr bool return_type_convertible_to_R = value || !accepts_all_alternatives;
};

// --------------------------------------------------

template<bool NeverValueless, class R, class Visitor, class... Variants>
constexpr bool visit_noexcept_impl = false; // throw std::bad_variant_access{};

template<class R, class Visitor, class... Variants>
constexpr bool visit_noexcept_impl<true, R, Visitor, Variants...> =
    visit_combinations_for<Visitor, Variants...>::template all_nothrow<R>;

template<class R, class Visitor, class... Variants>
constexpr bool visit_noexcept = visit_noexcept_impl<
    (storage_never_valueless<forward_storage_t<Variants>>::value && ...),
    R, Visitor, Variants...
>;


// Checks only the first alternatives, because checking every combination is costly
template<class Visitor, class... Storage>
constexpr bool is_directly_invocable_visitor =
    directly_invocable<Visitor, unwrap_recursive_t<raw_get_t<0, Storage>>...>;

template<class FlatIndex, class Ks>
struct visit_table_entry;

template<class FlatIndex, std::size_t... Ks>
struct visit_table_entry<FlatIndex, std::index_sequence<Ks...>>
{
    template<std::size_t FlatI, bool IsNoexcept, class R, class Visitor, class... Storage>
    // ReSharper disable once CppNotAllPathsReturnValue
    static constexpr R apply([[maybe_unused]] Visitor&& vis, [[maybe_unused]] Storage&&... storage)  // NOLINT(cppcoreguidelines-rvalue-reference-param-not-moved)
        noexcept(IsNoexcept)
    {
        if constexpr (FlatIndex::is_valueless(FlatI)) {
            detail::throw_bad_variant_access();

        } else if constexpr (!is_directly_invocable_visitor<Visitor, Storage...>) {
            return std::invoke_r<R>(
                static_cast<Visitor&&>(vis),
                unwrap_recursive(detail::raw_get<FlatIndex::alternative_index(FlatI, Ks)>(static_cast<Storage&&>(storage)))...
            );

        } else if constexpr (std::is_void_v<R>) {
            (void)static_cast<Visitor&&>(vis)(
                unwrap_recursive(detail::raw_get<FlatIndex::alternative_index(FlatI, Ks)>(static_cast<Storage&&>(storage)))...
            );

        } else {
            return static_cast<Visitor&&>(vis)(
                unwrap_recursive(detail::raw_get<FlatIndex::alternative_index(FlatI, Ks)>(static_cast<Storage&&>(storage)))...
            );
        }
    }
};

template<class FlatIndex, bool IsNoexcept, class R, class FlatIs, class Visitor, class... Storage>
struct visit_table;

template<class FlatIndex, bool IsNoexcept, class R, std::size_t... FlatIs, class Visitor, class... Storage>
struct visit_table<FlatIndex, IsNoexcept, R, std::index_sequence<FlatIs...>, Visitor, Storage...>
{
    using function_type = R(*)(Visitor&&, Storage&&...) noexcept(IsNoexcept);

    static constexpr function_type table[] = {
        &visit_table_entry<FlatIndex, std::index_sequence_for<Storage...>>::template apply<FlatIs, IsNoexcept, R, Visitor, Storage...>...
    };
};

template<int Strategy, class Ks>
struct visit_dispatch;

template<class Ks>
struct visit_dispatch<-1, Ks>
{
    template<class FlatIndex, bool IsNoexcept, class R, class Visitor, class... Storage>
    [[nodiscard]] IRIS_FORCEINLINE static constexpr R
    apply(std::size_t const flat_i, Visitor&& vis, Storage&&... storage)
        noexcept(IsNoexcept)
    {
        constexpr auto const& table = visit_table<FlatIndex, IsNoexcept, R, std::make_index_sequence<FlatIndex::size>, Visitor, Storage...>::table;
        auto const& f = table[flat_i];
        return f(static_cast<Visitor&&>(vis), static_cast<Storage&&>(storage)...);
    }
};

// Do not delegate these calls to a wrapper function such as `iris::invoke`. Instantiating it for
// every combination increases the compilation time by 10-20% and doubles the object file size.
#define IRIS_VISIT_CASE(n) \
    case (n): \
        if constexpr ((n) < FlatIndex::size) { \
            if constexpr (FlatIndex::is_valueless(n)) { \
                detail::throw_bad_variant_access(); \
            } else if constexpr (!is_directly_invocable_visitor<Visitor, Storage...>) { \
                return std::invoke_r<R>( \
                    static_cast<Visitor&&>(vis), \
                    unwrap_recursive(detail::raw_get<FlatIndex::alternative_index((n), Ks)>(static_cast<Storage&&>(storage)))... \
                ); \
            } else if constexpr (std::is_void_v<R>) { \
                return (void)static_cast<Visitor&&>(vis)( \
                    unwrap_recursive(detail::raw_get<FlatIndex::alternative_index((n), Ks)>(static_cast<Storage&&>(storage)))... \
                ); \
            } else { \
                return static_cast<Visitor&&>(vis)( \
                    unwrap_recursive(detail::raw_get<FlatIndex::alternative_index((n), Ks)>(static_cast<Storage&&>(storage)))... \
                ); \
            } \
        } else { std::unreachable(); } [[fallthrough]]

#if IRIS_CI
# define IRIS_VISIT_ASSERT(strategy) \
    static_assert((1uz << ((strategy) * 2uz)) <= FlatIndex::size && FlatIndex::size <= (1uz << (((strategy) + 1) * 2uz)));
#else
# define IRIS_VISIT_ASSERT(strategy)
#endif

#define IRIS_VISIT_DISPATCH_DEF(strategy) \
    template<std::size_t... Ks> \
    struct visit_dispatch<(strategy), std::index_sequence<Ks...>> \
    { \
        template<class FlatIndex, bool IsNoexcept, class R, class Visitor, class... Storage> \
        [[nodiscard]] static constexpr R \
        apply(std::size_t const flat_i, [[maybe_unused]] Visitor&& vis, [[maybe_unused]] Storage&&... storage) \
            noexcept(IsNoexcept) \
        { \
            IRIS_VISIT_ASSERT(strategy) \
            switch (flat_i) { \
            IRIS_VISIT_CASES_ ## strategy (IRIS_VISIT_CASE); \
            default: std::unreachable(); \
            } \
        } \
    }

IRIS_VISIT_DISPATCH_DEF(0);
IRIS_VISIT_DISPATCH_DEF(1);
IRIS_VISIT_DISPATCH_DEF(2);
IRIS_VISIT_DISPATCH_DEF(3);

#undef IRIS_VISIT_DISPATCH_DEF
#undef IRIS_VISIT_CASE

#undef IRIS_VISIT_CASES_0
#undef IRIS_VISIT_CASES_1
#undef IRIS_VISIT_CASES_2
#undef IRIS_VISIT_CASES_3
#undef IRIS_VISIT_CASES_4
#undef IRIS_VISIT_CASES_16
#undef IRIS_VISIT_CASES_64

#undef IRIS_VISIT_ASSERT

// ---------------------------------------------------------------

template<class Ns, bool... NeverValueless>
struct flat_index;

template<std::size_t... Ns, bool... NeverValueless>
struct flat_index<std::index_sequence<Ns...>, NeverValueless...>
{
    static constexpr std::size_t size = (detail::valueless_bias<NeverValueless>(Ns) * ...);

    [[nodiscard]] static consteval std::size_t alternative_index(std::size_t const flat_i, std::size_t const variant_i) noexcept
    {
        return flat_index::biased_index(flat_i, variant_i) - (never_valueless[variant_i] ? 0 : 1);
    }

    [[nodiscard]] static consteval bool is_valueless(std::size_t const flat_i) noexcept
    {
        for (std::size_t i = 0; i < sizeof...(Ns); ++i) {
            if (!never_valueless[i] && flat_index::biased_index(flat_i, i) == 0) return true;
        }
        return false;
    }

    template<class... RuntimeIndex>
    [[nodiscard]] IRIS_FORCEINLINE static constexpr std::size_t
    get(RuntimeIndex... index) noexcept
    {
        static_assert(sizeof...(RuntimeIndex) == sizeof...(Ns));
        assert(((detail::valueless_bias<NeverValueless>(index) < detail::valueless_bias<NeverValueless>(Ns)) && ...));
        return flat_index::get_impl(flat_index::strides, index...);
    }

private:
    static constexpr std::size_t biased_sizes[] = {detail::valueless_bias<NeverValueless>(Ns)...};
    static constexpr bool never_valueless[] = {NeverValueless...};

    [[nodiscard]] static consteval std::size_t biased_index(std::size_t flat_i, std::size_t const variant_i) noexcept
    {
        for (std::size_t i = sizeof...(Ns) - 1; i > variant_i; --i) {
            flat_i /= biased_sizes[i];
        }
        return flat_i % biased_sizes[variant_i];
    }

    template<std::size_t... Stride, class... RuntimeIndex>
    [[nodiscard]] IRIS_FORCEINLINE static constexpr std::size_t
    get_impl(std::index_sequence<Stride...>, RuntimeIndex... index) noexcept
    {
        return ((Stride * detail::valueless_bias<NeverValueless>(index)) + ...);
    }

    static constexpr std::size_t Ns_i_max = sizeof...(Ns) - 1;

    template<std::size_t Ns_i, std::size_t i, std::size_t... i_rest, std::size_t... biased_Ns>
    [[nodiscard]] static consteval std::size_t
    calc_single_stride(std::index_sequence<i, i_rest...>, std::index_sequence<biased_Ns...>, std::size_t stride = 1) noexcept
    {
        if constexpr (sizeof...(i_rest) == 0 || (Ns_i_max - i) == Ns_i) {
            return stride;
        } else {
            return flat_index::calc_single_stride<Ns_i>(
                std::index_sequence<i_rest...>{},
                std::index_sequence<biased_Ns...>{},
                stride * cpack_indexing_v<Ns_i_max - i, biased_Ns...>
            );
        }
    }

    static constexpr auto strides = []<std::size_t... Ns_i>(std::index_sequence<Ns_i...>) static consteval {
        return std::index_sequence<flat_index::calc_single_stride<Ns_i>(
            std::make_index_sequence<sizeof...(Ns)>{},
            std::index_sequence<detail::valueless_bias<NeverValueless>(Ns)...>{}
        )...>{};
    }(std::make_index_sequence<sizeof...(Ns)>{});
};

// -------------------------------------------------------------

// https://eel.is/c++draft/variant.visit

namespace as_variant_impl {

template<class... Ts>
constexpr auto&& as_variant(rvariant<Ts...>& var) { return var; }

template<class... Ts>
constexpr auto&& as_variant(rvariant<Ts...> const& var) { return var; }

template<class... Ts>
constexpr auto&& as_variant(rvariant<Ts...>&& var) { return std::move(var); }

template<class... Ts>
constexpr auto&& as_variant(rvariant<Ts...> const&& var) { return std::move(var); }

} // as_variant_impl

template<class T>
using as_variant_t = decltype(as_variant_impl::as_variant(std::declval<T>()));

// -------------------------------------------------------------

template<class R, class V, std::size_t... n>
struct visit_impl;

template<class R, class... V, std::size_t... n>
struct visit_impl<
    R,
    type_list<V...>,
    n...
>
{
    template<class Visitor, class... Variants>
    static constexpr R apply(Visitor&& vis, Variants&&... vars)  // NOLINT(cppcoreguidelines-missing-std-forward)
        noexcept(visit_noexcept<R, Visitor, as_variant_t<Variants>...>)
    {
        using FlatIndex = flat_index<
            std::index_sequence<n...>,
            std::remove_cvref_t<as_variant_t<Variants>>::never_valueless...
        >;
        constexpr bool is_noexcept = visit_noexcept<R, Visitor, as_variant_t<Variants>...>;

        return visit_dispatch<
            visit_strategy<FlatIndex::size>, std::index_sequence_for<Variants...>
        >::template apply<FlatIndex, is_noexcept, R>(
            FlatIndex::get(vars.index_...),
            static_cast<Visitor&&>(vis),
            detail::forward_storage<as_variant_t<Variants>>(vars)...
        );
    }
};

template<class Visitor, class... Variants>
using visit_result_t = std::invoke_result_t< // If you see an error here, your `T0` is not eligible for the `Visitor`.
    Visitor,
    decltype(unwrap_recursive(detail::raw_get<0>(detail::forward_storage<Variants>(std::declval<Variants>()))))...
>;

// https://eel.is/c++draft/variant.visit#2
template<class T>
concept variant_or_derived = requires { as_variant_impl::as_variant(std::declval<T>()); };

} // detail


template<class Visitor, detail::variant_or_derived... Variants>
detail::visit_result_t<Visitor, detail::as_variant_t<Variants>...>
IRIS_FORCEINLINE constexpr visit(Visitor&& vis, Variants&&... vars)
    noexcept(detail::visit_noexcept<
        detail::visit_result_t<Visitor, detail::as_variant_t<Variants>...>,
        Visitor,
        detail::as_variant_t<Variants>...
    >)
{
    using T0R = detail::visit_result_t<Visitor, detail::as_variant_t<Variants>...>;
    using Check = detail::visit_check<T0R, Visitor, detail::as_variant_t<Variants>...>;
    if constexpr (!Check::value) {
        static_assert(
            Check::accepts_all_alternatives,
            "The spec mandates that the Visitor accept all combinations of alternative types "
            "(https://eel.is/c++draft/variant.visit#5)."
        );
        static_assert(
            Check::same_return_type,
            "The spec mandates that the Visitor return the same type and value category "
            "for all combinations of alternative types (https://eel.is/c++draft/variant.visit#5)."
        );
    }
    return detail::visit_impl<
        T0R,
        type_list<detail::as_variant_t<Variants>...>,
        variant_size_v<std::remove_reference_t<detail::as_variant_t<Variants>>>...
    >::apply(std::forward<Visitor>(vis), std::forward<Variants>(vars)...);
}

template<class R, class Visitor, detail::variant_or_derived... Variants>
IRIS_FORCEINLINE constexpr R visit(Visitor&& vis, Variants&&... vars)
    noexcept(detail::visit_noexcept<R, Visitor, detail::as_variant_t<Variants>...>)
{
    using Check = detail::visit_R_check<R, Visitor, detail::as_variant_t<Variants>...>;
    if constexpr (!Check::value) {
        static_assert(
            Check::accepts_all_alternatives,
            "The spec mandates that the Visitor accept all combinations of alternative types "
            "(https://eel.is/c++draft/variant.visit#5)."
        );
        static_assert(
            Check::return_type_convertible_to_R,
            "The spec mandates that each return type of the Visitor be implicitly convertible to `R` "
            "(https://eel.is/c++draft/variant.visit#6)."
        );
    }
    return detail::visit_impl<
        R,
        type_list<detail::as_variant_t<Variants>...>,
        variant_size_v<std::remove_reference_t<detail::as_variant_t<Variants>>>...
    >::apply(std::forward<Visitor>(vis), std::forward<Variants>(vars)...);
}

} // iris

#endif
