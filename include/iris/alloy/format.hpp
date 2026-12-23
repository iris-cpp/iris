#ifndef IRIS_ZZ_ALLOY_FORMAT_HPP
#define IRIS_ZZ_ALLOY_FORMAT_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/alloy/tuple.hpp>

#include <iris/format.hpp>
#include <iris/format_traits.hpp>

#include <format>
#include <type_traits>
#include <utility>

#include <cstddef> // IWYU pragma: keep

template<class... Ts, class CharT>
    requires (std::formattable<std::remove_reference_t<Ts> const, CharT> && ...)
struct std::formatter<iris::alloy::tuple<Ts...>, CharT>  // NOLINT(cert-dcl58-cpp)
    : iris::no_spec_formatter<CharT>
{
    template<class OutIt>
    static OutIt format([[maybe_unused]] iris::alloy::tuple<Ts...> const& t, std::basic_format_context<OutIt, CharT>& ctx)
    {
        OutIt out = ctx.out();
        *out++ = static_cast<CharT>('(');
        [&]<std::size_t... Is>(std::index_sequence<Is...>) {
            ((out = formatter::format_element<Is>(std::move(out), iris::alloy::get<Is>(t))), ...);
        }(std::index_sequence_for<Ts...>{});
        *out++ = iris::format_traits<CharT>::paren_close;
        return out;
    }

private:
    template<std::size_t I, class OutIt, class T>
    static OutIt format_element(OutIt out, T const& elem)
    {
        if constexpr (I != 0) {
            *out++ = iris::format_traits<CharT>::comma;
            *out++ = static_cast<CharT>(' ');
        }
        return std::format_to(std::move(out), iris::format_traits<CharT>::template brace_full<T const&>, elem);
    }
};

#endif
