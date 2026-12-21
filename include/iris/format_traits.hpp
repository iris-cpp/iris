#ifndef IRIS_ZZ_FORMAT_TRAITS_HPP
#define IRIS_ZZ_FORMAT_TRAITS_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <string_view>
#include <format>
#include <type_traits>

namespace iris {

template<class charT>
struct format_traits;

template<>
struct format_traits<char>
{
    using char_type = char;
    static constexpr char_type square_brace_open = '[';
    static constexpr char_type paren_close = ')';
    static constexpr char_type brace_open = '{';
    static constexpr char_type brace_close = '}';
    static constexpr char_type comma = ',';

    template<class T>
    static constexpr std::basic_format_string<char_type, std::type_identity_t<T>>
        brace_full = "{}";
};

template<>
struct format_traits<wchar_t>
{
    using char_type = wchar_t;
    static constexpr char_type square_brace_open = L'[';
    static constexpr char_type paren_close = L')';
    static constexpr char_type brace_open = L'{';
    static constexpr char_type brace_close = L'}';
    static constexpr char_type comma = L',';

    template<class T>
    static constexpr std::basic_format_string<char_type, std::type_identity_t<T>>
        brace_full = L"{}";
};

namespace detail {

template<class... CharLike>
struct select_char_t_impl
{
    static_assert(sizeof...(CharLike) > 0);
    // ReSharper disable once CppStaticAssertFailure
    static_assert(
        false,
        "All char-like arguments must be convertible to the identical "
        "`std::basic_string_view` variant for the same char type."
    );
};

template<class... CharLike>
    requires std::conjunction_v<std::is_convertible<CharLike, std::basic_string_view<char>>...>
struct select_char_t_impl<CharLike...>
{
    using type = char;
};

template<class... CharLike>
    requires std::conjunction_v<std::is_convertible<CharLike, std::basic_string_view<wchar_t>>...>
struct select_char_t_impl<CharLike...>
{
    using type = wchar_t;
};

} // detail

template<class... CharLike>
using select_char_t = detail::select_char_t_impl<CharLike...>::type;

} // iris

#endif
