#ifndef IRIS_ZZ_ENUM_FORMAT_HPP
#define IRIS_ZZ_ENUM_FORMAT_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/enum/enum.hpp>

#include <format>
#include <type_traits>
#include <utility>

namespace iris::detail {

template<class T, class CharT>
constexpr bool to_string_formattable = requires(T const& val) {
    { to_string(val) } -> std::formattable<CharT>;
};

template<class T>
using to_string_t = std::remove_cvref_t<decltype(to_string(std::declval<T const&>()))>;

} // iris::detail

template<iris::Enum EnumT, class CharT>
    requires iris::detail::to_string_formattable<EnumT, CharT>
struct std::formatter<EnumT, CharT> : std::formatter<iris::detail::to_string_t<EnumT>, CharT>
{
    using base_formatter = std::formatter<iris::detail::to_string_t<EnumT>, CharT>;

    template<class Context>
    auto format(EnumT const& val, Context& ctx) const
    {
        return base_formatter::format(to_string(val), ctx);
    }
};

template<iris::Enum EnumT, class CharT>
    requires (!iris::detail::to_string_formattable<EnumT, CharT>)
struct std::formatter<EnumT, CharT> : std::formatter<std::underlying_type_t<EnumT>, CharT>
{
    using base_formatter = std::formatter<std::underlying_type_t<EnumT>, CharT>;

    template<class Context>
    auto format(EnumT const& val, Context& ctx) const
    {
        return base_formatter::format(std::to_underlying(val), ctx);
    }
};

#endif
