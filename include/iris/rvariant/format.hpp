#ifndef IRIS_ZZ_RVARIANT_FORMAT_HPP
#define IRIS_ZZ_RVARIANT_FORMAT_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/rvariant/rvariant.hpp>

#include <iris/format_traits.hpp>
#include <iris/type_traits.hpp>

#include <iris/bits/specialization_of.hpp>

#include <format>

namespace iris {

namespace detail {

template<class charT, class T>
struct variant_format_string_overload
{
    using fmt_type = std::basic_format_string<charT, T const&>;
    fmt_type fmt;

    [[nodiscard]] constexpr fmt_type const& operator()(std::in_place_type_t<T>) const noexcept
    {
        return fmt;
    }
};

template<class... Fs>
struct variant_format_string : Fs...
{
    static_assert(sizeof...(Fs) > 0);
    using Fs::operator()...;
};

template<class charT, class... Ts>
using variant_format_string_t = variant_format_string<variant_format_string_overload<charT, Ts>...>;

template<class VFormat, class Variant>
struct variant_format_proxy
{
    static_assert(!std::is_rvalue_reference_v<VFormat>);
    static_assert(!std::is_rvalue_reference_v<Variant>);
    // NOLINTBEGIN(cppcoreguidelines-avoid-const-or-ref-data-members)
    VFormat v_fmt;
    Variant v;
    // NOLINTEND(cppcoreguidelines-avoid-const-or-ref-data-members)
};

template<class charT, class Variant>
struct variant_format_for_impl;

template<class charT, class... Ts>
struct variant_format_for_impl<charT, rvariant<Ts...>>
{
    using spec_type = variant_format_string_t<charT, Ts...>;

    template<class... Fmts>
    [[nodiscard]] static consteval spec_type
    apply(Fmts&&... fmts) noexcept
    {
        return variant_format_string{variant_format_string_overload<charT, Ts>{
            std::forward<Fmts>(fmts)
        }...};
    }
};

}  // detail


template<class... Ts, class... Fmts, class charT = select_char_t<Fmts...>>
[[nodiscard]] consteval detail::variant_format_string_t<charT, Ts...>
variant_format(Fmts&&... fmts) noexcept
{
    static_assert(sizeof...(Ts) > 0);
    return detail::variant_format_string{detail::variant_format_string_overload<charT, Ts>{
        std::forward<Fmts>(fmts)
    }...};
}

template<class Variant, class... Fmts, class charT = select_char_t<Fmts...>>
[[nodiscard]] consteval detail::variant_format_for_impl<charT, std::remove_cvref_t<Variant>>::spec_type
variant_format_for(Fmts&&... fmts) noexcept
{
    static_assert(is_ttp_specialization_of_v<std::remove_cvref_t<Variant>, rvariant>);
    return detail::variant_format_for_impl<charT, std::remove_cvref_t<Variant>>::apply(
        std::forward<Fmts>(fmts)...
    );
}

template<class VFormat, class Variant>
    requires
        is_ttp_specialization_of_v<std::remove_cvref_t<VFormat>, detail::variant_format_string> &&
        is_ttp_specialization_of_v<std::remove_cvref_t<Variant>, rvariant>
[[nodiscard]] constexpr detail::variant_format_proxy<VFormat, Variant>
format_by(VFormat&& v_fmt IRIS_LIFETIMEBOUND, Variant&& v IRIS_LIFETIMEBOUND) noexcept
{
    return detail::variant_format_proxy<VFormat, Variant>{
        std::forward<VFormat>(v_fmt), std::forward<Variant>(v)
    };
}

namespace detail {

template<class charT, class Variant>
struct variant_alts_formattable : std::false_type
{
    static_assert(is_ttp_specialization_of_v<Variant, rvariant>);
};

template<class charT, class... Ts>
struct variant_alts_formattable<charT, rvariant<Ts...>>
    : std::bool_constant<(std::formattable<unwrap_recursive_t<Ts>, charT> && ...)>
{};

} // detail

}  // iris


template<class... Ts, class charT>
    requires (std::formattable<iris::unwrap_recursive_t<Ts>, charT> && ...)
struct std::formatter<iris::rvariant<Ts...>, charT>  // NOLINT(cert-dcl58-cpp)
{
    static constexpr std::basic_format_parse_context<charT>::const_iterator
    parse(std::basic_format_parse_context<charT>& ctx)
    {
        if (ctx.begin() == ctx.end()) return ctx.begin();
        if (*ctx.begin() == iris::format_traits<charT>::brace_close) return ctx.begin();
        throw std::format_error(
            "rvariant itself only accepts empty format spec `{}`; use "
            "`format_by` or manually dispatch alternatives in `visit` "
            "if you need more controls."
        );
    }

    template<class OutIt>
    static OutIt format(iris::rvariant<Ts...> const& v, std::basic_format_context<OutIt, charT>& ctx)
    {
        return iris::detail::raw_visit(
            v,
            [&]<std::size_t i, class VT>(std::in_place_index_t<i>, VT const& alt) -> OutIt {
                if constexpr (i == std::variant_npos) {
                    (void)alt;
                    iris::detail::throw_bad_variant_access();
                } else {
                    return std::format_to(
                        ctx.out(),
                        iris::format_traits<charT>::template brace_full<iris::unwrap_recursive_t<VT> const&>,
                        iris::unwrap_recursive(alt)
                    );
                }
            }
        );
    }
};

template<class VFormat, class Variant, class charT>
    requires
        iris::is_ttp_specialization_of_v<std::remove_cvref_t<VFormat>, iris::detail::variant_format_string> &&
        iris::is_ttp_specialization_of_v<std::remove_cvref_t<Variant>, iris::rvariant> &&
        iris::detail::variant_alts_formattable<charT, std::remove_cvref_t<Variant>>::value
struct std::formatter<iris::detail::variant_format_proxy<VFormat, Variant>, charT>  // NOLINT(cert-dcl58-cpp)
{
    static constexpr std::basic_format_parse_context<charT>::const_iterator
    parse(std::basic_format_parse_context<charT>& ctx)
    {
        if (ctx.begin() == ctx.end()) return ctx.begin();
        if (*ctx.begin() == iris::format_traits<charT>::brace_close) return ctx.begin();
        throw std::format_error(
            "format_by only accepts empty format spec; use "
            "`variant_format` for full controls."
        );
    }

    template<class OutIt>
    static OutIt format(iris::detail::variant_format_proxy<VFormat, Variant> const& proxy, std::basic_format_context<OutIt, charT>& ctx)
    {
        return iris::detail::raw_visit(
            proxy.v,
            [&]<std::size_t i, class VT>(std::in_place_index_t<i>, VT const& alt) -> OutIt {
                if constexpr (i == std::variant_npos) {
                    (void)alt;
                    iris::detail::throw_bad_variant_access();
                } else {
                    static_assert(
                        iris::is_directly_invocable_v<VFormat, std::in_place_type_t<iris::unwrap_recursive_t<VT>>>,
                        "`VFormat` must provide format string for all alternative types."
                    );
                    return std::format_to(
                        ctx.out(),
                        proxy.v_fmt(std::in_place_type<iris::unwrap_recursive_t<VT>>),
                        iris::unwrap_recursive(alt)
                    );
                }
            }
        );
    }
};

#endif
