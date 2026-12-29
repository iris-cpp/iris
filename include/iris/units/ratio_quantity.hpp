#ifndef IRIS_ZZ_UNITS_RATIO_QUANTITY_HPP
#define IRIS_ZZ_UNITS_RATIO_QUANTITY_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/units/detail/quantity_base.hpp> // IWYU pragma: export
#include <iris/units/traits.hpp>

#include <iris/pp/namespace.hpp>

#include <iris/ratio.hpp> // IWYU pragma: export
#include <iris/type_traits.hpp>
#include <iris/type_list.hpp>

#include <concepts>
#include <limits>
#include <type_traits>

#include <cstdint>

namespace iris::units {

template<class T, class RatioT = std::ratio<1>>
class ratio_quantity;

template<template<class...> class DerivedTT, numeric_arithmetic T, class RatioT, class... Rest>
    requires
        enable_unit<DerivedTT<T, RatioT, Rest...>> &&
        requires { sizeof(DerivedTT<T, RatioT, Rest...>); } &&
        std::derived_from<DerivedTT<T, RatioT, Rest...>, ratio_quantity<T, RatioT>> &&
        (!std::same_as<DerivedTT<T, RatioT, Rest...>, ratio_quantity<T, RatioT>>)
struct unit_traits<DerivedTT<T, RatioT, Rest...>>
{
    using value_type = T;
    using ratio_type = RatioT;

    template<class U>
    using base_rebind = ratio_quantity<U, RatioT>;

    template<class U>
    using rebind = DerivedTT<U, RatioT, Rest...>;

    template<class U, class OtherRatioT>
    using rebind_ratio = DerivedTT<U, OtherRatioT, Rest...>;
};

namespace detail {

template<class Derived>
using ratio_type_t = unit_traits<std::remove_cvref_t<Derived>>::ratio_type;

template<class Derived, class U, class RatioT>
using rebind_ratio_t = unit_traits<std::remove_cvref_t<Derived>>::template rebind_ratio<U, RatioT>;

} // detail

template<class Q>
concept ratio_quantity_class =
    unit_class<Q> &&
    requires {
        typename detail::ratio_type_t<Q>;
    } &&
    std::same_as<
        detail::base_rebind_t<Q, detail::value_type_t<Q>>,
        ratio_quantity<detail::value_type_t<Q>, detail::ratio_type_t<Q>>
    >;

template<class A, class B>
concept ratio_quantity_family_with =
    ratio_quantity_class<A> &&
    ratio_quantity_class<B> &&
    std::same_as<
        detail::rebind_ratio_t<A, detail::value_type_t<B>, detail::ratio_type_t<B>>,
        std::remove_cvref_t<B>
    > &&
    std::same_as<
        detail::rebind_ratio_t<B, detail::value_type_t<A>, detail::ratio_type_t<A>>,
        std::remove_cvref_t<A>
    > &&
    compatible_value_type<detail::value_type_t<A>, detail::value_type_t<B>>;

template<class... Qs>
concept ratio_quantity_family =
    sizeof...(Qs) > 0 &&
    (ratio_quantity_class<Qs> && ...) &&
    (ratio_quantity_family_with<IRIS_PACK_INDEXING(0, Qs...), Qs> && ...);

namespace detail {

template<class Factor, class T>
concept factor_in_range =
    static_cast<std::uintmax_t>(Factor::num / Factor::den) <= static_cast<std::uintmax_t>((std::numeric_limits<T>::max)());

template<class FromValueT, class FromRatioT, class ToValueT, class ToRatioT>
concept ratio_castable =
    ratio_divisible_by<FromRatioT, ToRatioT> &&
    (
        std::floating_point<FromValueT> ||
        std::floating_point<ToValueT> ||
        factor_in_range<std::ratio_divide<FromRatioT, ToRatioT>, ToValueT>
    );

template<class From, class To>
concept non_truncating_conversion =
    implicitly_convertible_value<value_type_t<From>, value_type_t<To>> &&
    non_truncating_ratio_conversion<value_type_t<From>, ratio_type_t<From>, value_type_t<To>, ratio_type_t<To>> &&
    ratio_castable<value_type_t<From>, ratio_type_t<From>, value_type_t<To>, ratio_type_t<To>>;

// Integers of different ratios are widened, since the conversion to the common ratio
// multiplies the values
template<class T, class U>
struct widened_common_type
{
private:
    using common = sign_preserving_common_type_t<T, U>;
    using widest = std::conditional_t<std::is_signed_v<common>, long long, unsigned long long>;

    // `std::int64_t` may be `long`
    static constexpr bool is_wide_enough =
        std::floating_point<common> ||
        std::numeric_limits<common>::digits >= std::numeric_limits<widest>::digits;

public:
    using type = std::conditional_t<is_wide_enough, common, widest>;
};

template<class A, class B>
using common_ratio_value_t = std::conditional_t<
    std::ratio_equal_v<ratio_type_t<A>, ratio_type_t<B>>,
    sign_preserving_common_type<value_type_t<A>, value_type_t<B>>,
    widened_common_type<value_type_t<A>, value_type_t<B>>
>::type;

template<class A, class B>
using common_ratio_quantity_t = rebind_ratio_t<
    A,
    common_ratio_value_t<A, B>,
    common_ratio_t<ratio_type_t<A>, ratio_type_t<B>>
>;

template<class A, class B>
struct common_ratio_quantity
{
    // No `::type`
};

template<class A, class B>
    requires
        (!mixed_signedness<value_type_t<A>, value_type_t<B>>) &&
        ratio_divisible_by<ratio_type_t<A>, ratio_type_t<B>> &&
        requires { typename common_ratio_quantity_t<A, B>; }
struct common_ratio_quantity<A, B>
{
    using type = common_ratio_quantity_t<A, B>;
};

template<numeric_arithmetic To, class Factor, numeric_arithmetic From>
[[nodiscard]] constexpr To checked_multiply_by_ratio(From value) noexcept
{
    if constexpr (std::floating_point<To>) {
        return iris::multiply_by_ratio<To, Factor>(value);

    } else if constexpr (std::floating_point<From>) {
        // `float` cannot represent the products required for the range check
        using wide = std::common_type_t<From, double>;
        return detail::checked_cast<To>(iris::multiply_by_ratio<wide, Factor>(value));

    } else {
        return detail::checked_cast<To>(iris::detail::multiply_by_ratio_exactly<Factor>(value));
    }
}

} // detail

} // iris::units

template<
    template<class...> class DerivedTT,
    class T, class RatioT, class U, class RatioU, class... Rest
>
    requires
        iris::units::ratio_quantity_family<DerivedTT<T, RatioT, Rest...>, DerivedTT<U, RatioU, Rest...>> &&
        (!std::same_as<RatioT, RatioU>)
struct std::common_type<DerivedTT<T, RatioT, Rest...>, DerivedTT<U, RatioU, Rest...>>
    : iris::units::detail::common_ratio_quantity<DerivedTT<T, RatioT, Rest...>, DerivedTT<U, RatioU, Rest...>>
{};

namespace iris::units {

// Base class for defining a strongly-typed "quantity" class which has a ratio to
// the base unit, e.g., `meter<T, std::kilo>` for kilometers.
//
// The derived class must be a class template whose first and second parameters are
// the representation type (`T`) and the ratio (`RatioT`), and must derive publicly
// from `ratio_quantity<T, RatioT>`.
//
// Marking the derived class `final` is strongly advised, since deriving from
// a derived quantity usually has no meaning in this model.
//
// Derived classes should provide the following definitions:
//
// 1. `using iris::units::ratio_quantity<T, RatioT>::ratio_quantity;`
// 2. `IRIS_UNITS_RATIO_QUANTITY(ns, class_name);`
template<class T, class RatioT>
class ratio_quantity
    // Workaround for MSVC's incorrect resolution of inherited deduction guides
    : public std::type_identity_t<detail::quantity_base<T>>
{
    static_assert(std::ratio_greater_v<RatioT, std::ratio<0>>);

public:
    using ratio_type = RatioT;

    constexpr ratio_quantity() noexcept = default;

protected:
    // Using `ratio_quantity<T, RatioT>` without deriving is prohibited as a "quantity"
    // without target domain is meaningless
    constexpr ~ratio_quantity() noexcept = default;

public:
    // We need to resurrect defaulted special members since we declare destructor
    constexpr ratio_quantity(ratio_quantity const&) noexcept = default;
    constexpr ratio_quantity(ratio_quantity&&) noexcept = default;
    constexpr ratio_quantity& operator=(ratio_quantity const&) noexcept = default;
    constexpr ratio_quantity& operator=(ratio_quantity&&) noexcept = default;

    // ----------------------------------------------------

    using detail::quantity_base<T>::quantity_base;

    template<class Self, class Target>
        requires
            (!std::same_as<Self, Target>) &&
            ratio_quantity_family<Self, Target> &&
            detail::non_truncating_conversion<Self, Target>
    [[nodiscard]] constexpr
    operator Target(this Self const& self) noexcept;
};

template<class To, ratio_quantity_class Q>
    requires
        std::same_as<std::remove_cvref_t<To>, To> &&
        ratio_quantity_family<To, Q> &&
        detail::ratio_castable<
            detail::value_type_t<Q>, detail::ratio_type_t<Q>,
            detail::value_type_t<To>, detail::ratio_type_t<To>
        >
[[nodiscard]] constexpr To
quantity_cast(Q const& q) noexcept
{
    using factor = std::ratio_divide<detail::ratio_type_t<Q>, detail::ratio_type_t<To>>;
    return To{detail::checked_multiply_by_ratio<detail::value_type_t<To>, factor>(q.value)};
}

template<numeric_arithmetic ToValueT, positive_ratio ToRatioT, ratio_quantity_class Q>
    requires detail::ratio_castable<detail::value_type_t<Q>, detail::ratio_type_t<Q>, ToValueT, ToRatioT>
[[nodiscard]] constexpr detail::rebind_ratio_t<Q, ToValueT, ToRatioT>
quantity_cast(Q const& q) noexcept
{
    using factor = std::ratio_divide<detail::ratio_type_t<Q>, ToRatioT>;
    return detail::rebind_ratio_t<Q, ToValueT, ToRatioT>{detail::checked_multiply_by_ratio<ToValueT, factor>(q.value)};
}

template<class T, class RatioT>
template<class Self, class Target>
    requires
        (!std::same_as<Self, Target>) &&
        ratio_quantity_family<Self, Target> &&
        detail::non_truncating_conversion<Self, Target>
constexpr ratio_quantity<T, RatioT>::operator Target(this Self const& self) noexcept
{
    return units::quantity_cast<Target>(self);
}

// Enables a ratio_quantity family, and declares its deduction guide so that
// `DerivedClass{value}` deduces `DerivedClass<decltype(value), std::ratio<1>>`.
#define IRIS_UNITS_RATIO_QUANTITY(ns, class_name, ...) \
    IRIS_PP_NAMESPACE_BEGIN(ns) \
    template<::iris::numeric_arithmetic T> \
    class_name(T) -> class_name<T, ::std::ratio<1> __VA_OPT__(,) __VA_ARGS__>; \
    IRIS_PP_NAMESPACE_END(ns) \
    IRIS_UNITS_ENABLE(ns, class_name)

} // iris::units

#endif
