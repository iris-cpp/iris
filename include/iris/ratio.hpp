#ifndef IRIS_ZZ_RATIO_HPP
#define IRIS_ZZ_RATIO_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/type_traits.hpp>

#include <iris/bits/detail/int128.hpp>

#include <bit>
#include <concepts>
#include <limits>
#include <numeric>
#include <ratio> // IWYU pragma: export
#include <string_view>

#include <cstdint>

namespace iris {

template<class T>
concept positive_ratio =
    std::same_as<typename T::type, std::ratio<T::num, T::den>> &&
    (T::num > 0);

namespace detail {

[[nodiscard]] consteval bool is_product_representable(std::intmax_t positive_a, std::intmax_t positive_b) noexcept
{
    return positive_a <= (std::numeric_limits<std::intmax_t>::max)() / positive_b;
}

template<positive_ratio A, positive_ratio B>
struct ratio_quotient
{
private:
    static constexpr std::intmax_t gcd_num = std::gcd(A::num, B::num);
    static constexpr std::intmax_t gcd_den = std::gcd(A::den, B::den);

public:
    static constexpr bool is_representable =
        detail::is_product_representable(A::num / gcd_num, B::den / gcd_den) &&
        detail::is_product_representable(A::den / gcd_den, B::num / gcd_num);

    static constexpr bool is_integral = A::den == gcd_den && B::num == gcd_num;
};

} // detail

template<class A, class B>
concept ratio_divisible_by =
    positive_ratio<A> &&
    positive_ratio<B> &&
    detail::ratio_quotient<A, B>::is_representable;

template<class A, class B>
concept ratio_multiple_of =
    ratio_divisible_by<A, B> &&
    detail::ratio_quotient<A, B>::is_integral;

template<class FromValueT, class FromRatioT, class ToValueT, class ToRatioT>
concept non_truncating_ratio_conversion =
    numeric_arithmetic<FromValueT> &&
    numeric_arithmetic<ToValueT> && (
        (std::floating_point<ToValueT> && ratio_divisible_by<FromRatioT, ToRatioT>) ||
        (std::integral<FromValueT> && ratio_multiple_of<FromRatioT, ToRatioT>)
    );

template<class A, class B>
struct common_ratio
{
    // No `::type`
};

template<class A, class B>
using common_ratio_t = common_ratio<A, B>::type;

template<positive_ratio A, positive_ratio B>
    requires (detail::is_product_representable(A::den / std::gcd(A::den, B::den), B::den))
struct common_ratio<A, B>
{
    using type = std::ratio<std::gcd(A::num, B::num), std::lcm(A::den, B::den)>;
};

// --------------------------------------------------------------------

namespace detail {

template<class RatioT>
inline constexpr std::string_view si_prefix{};

template<> inline constexpr std::string_view si_prefix<std::atto> = "a";
template<> inline constexpr std::string_view si_prefix<std::femto> = "f";
template<> inline constexpr std::string_view si_prefix<std::pico> = "p";
template<> inline constexpr std::string_view si_prefix<std::nano> = "n";
template<> inline constexpr std::string_view si_prefix<std::micro> = "u";
template<> inline constexpr std::string_view si_prefix<std::milli> = "m";
template<> inline constexpr std::string_view si_prefix<std::centi> = "c";
template<> inline constexpr std::string_view si_prefix<std::deci> = "d";
template<> inline constexpr std::string_view si_prefix<std::deca> = "da";
template<> inline constexpr std::string_view si_prefix<std::hecto> = "h";
template<> inline constexpr std::string_view si_prefix<std::kilo> = "k";
template<> inline constexpr std::string_view si_prefix<std::mega> = "M";
template<> inline constexpr std::string_view si_prefix<std::giga> = "G";
template<> inline constexpr std::string_view si_prefix<std::tera> = "T";
template<> inline constexpr std::string_view si_prefix<std::peta> = "P";
template<> inline constexpr std::string_view si_prefix<std::exa> = "E";

} // detail

// --------------------------------------------------------------------

namespace detail {

template<positive_ratio RatioT, numeric_integral T>
[[nodiscard]] constexpr auto multiply_by_ratio_exactly(T value) noexcept
{
    using wide = std::conditional_t<std::is_signed_v<T>, std::intmax_t, std::uintmax_t>;
    constexpr wide den = static_cast<wide>(RatioT::den);

    if constexpr (RatioT::num == 1 && RatioT::den != 1) {
        return static_cast<std::intmax_t>(static_cast<wide>(value) / den);

    } else {
        using exact = exact_integer_t<std::numeric_limits<T>::digits + std::bit_width(static_cast<std::uintmax_t>(RatioT::num))>;
        constexpr exact num(RatioT::num);

        if constexpr (RatioT::den == 1) {
            return exact(value) * num;

        } else if constexpr (
            std::same_as<exact, int128> &&
            detail::is_product_representable(RatioT::den - 1, RatioT::num)
        ) {
            // Avoids the 128-bit division
            wide const quotient = static_cast<wide>(value) / den;
            std::intmax_t const remainder = static_cast<std::intmax_t>(static_cast<wide>(value) % den);
            return exact(quotient) * num + exact(remainder * RatioT::num / RatioT::den);

        } else {
            return exact(value) * num / exact(RatioT::den);
        }
    }
}

} // detail

template<numeric_arithmetic To, positive_ratio RatioT, numeric_arithmetic From>
[[nodiscard]] constexpr To multiply_by_ratio(From value) noexcept
{
    if constexpr (RatioT::num == 1 && RatioT::den == 1) {
        return static_cast<To>(value);

    } else if constexpr (std::integral<To> && std::integral<From>) {
        return static_cast<To>(detail::multiply_by_ratio_exactly<RatioT>(value));

    } else {
        using common = symmetric_common_type_t<To, From, std::intmax_t>;
        constexpr common num = static_cast<common>(RatioT::num);
        constexpr common den = static_cast<common>(RatioT::den);
        common const x = static_cast<common>(value);

        if constexpr (RatioT::den == 1) {
            return static_cast<To>(x * num);
        } else if constexpr (RatioT::num == 1) {
            return static_cast<To>(x / den);
        } else {
            return static_cast<To>(x * num / den);
        }
    }
}

} // iris

#endif
