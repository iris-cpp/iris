#ifndef IRIS_ZZ_UNITS_FORMAT_TRAITS_HPP
#define IRIS_ZZ_UNITS_FORMAT_TRAITS_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/units/traits.hpp>

#include <iris/fixed_string.hpp>
#include <iris/ratio.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <concepts>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>

#include <cstdint>

namespace iris::units {

// Specialize this for a unit class to define `base_symbol`, the symbol of the unit
// without the prefix for its ratio (e.g., "m" for both meters and kilometers)
template<class Q, class CharT>
struct unit_format_traits;

template<class Q, class CharT = char>
concept has_unit_symbol =
    unit_class<Q> &&
    requires {
        unit_format_traits<std::remove_cvref_t<Q>, CharT>::base_symbol;
    };

namespace detail {

template<class CharT>
constexpr void append_integer(std::basic_string<CharT>& str, std::intmax_t value)
{
    std::array<char, std::numeric_limits<std::intmax_t>::digits10 + 2> buf;
    auto const result = std::to_chars(buf.data(), buf.data() + buf.size(), value);
    str.append(buf.data(), result.ptr);
}

template<class Q, class CharT>
[[nodiscard]] constexpr std::basic_string<CharT> make_unit_symbol()
{
    std::basic_string<CharT> str;

    if constexpr (requires { typename unit_traits<Q>::ratio_type; }) {
        using ratio_type = unit_traits<Q>::ratio_type::type;

        if constexpr (requires { iris::detail::ratio_format_traits<ratio_type, CharT>::short_prefix; }) {
            str += iris::detail::ratio_format_traits<ratio_type, CharT>::short_prefix;

        } else if constexpr (!std::same_as<ratio_type, std::ratio<1>>) {
            str += CharT('[');
            detail::append_integer(str, ratio_type::num);
            if constexpr (ratio_type::den != 1) {
                str += CharT('/');
                detail::append_integer(str, ratio_type::den);
            }
            str += CharT(']');
        }
    }

    str += unit_format_traits<Q, CharT>::base_symbol;
    return str;
}

template<class Q, class CharT>
inline constexpr auto unit_symbol_storage = [] {
    basic_fixed_string<CharT, detail::make_unit_symbol<Q, CharT>().size()> storage;
    std::ranges::copy(detail::make_unit_symbol<Q, CharT>(), storage.begin());
    return storage;
}();

} // detail

template<class Q, class CharT = char>
    requires has_unit_symbol<Q, CharT>
inline constexpr std::basic_string_view<CharT> unit_symbol_v =
    detail::unit_symbol_storage<std::remove_cvref_t<Q>, CharT>;

} // iris::units

#endif
