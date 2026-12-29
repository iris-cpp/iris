#ifndef IRIS_ZZ_RATIO_HPP
#define IRIS_ZZ_RATIO_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/type_traits.hpp>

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

// Long division in base 2, since `x_mod_den * num` may overflow
[[nodiscard]] constexpr std::uintmax_t
multiply_remainder_by_ratio(std::uintmax_t x_mod_den, std::uintmax_t num, std::uintmax_t den) noexcept
{
    std::uintmax_t quotient = 0;
    std::uintmax_t remainder = 0;

    for (int bit = std::bit_width(num) - 1; bit >= 0; --bit) {
        quotient *= 2;
        remainder *= 2;
        if (remainder >= den) {
            remainder -= den;
            ++quotient;
        }

        if ((num >> bit) & 1) {
            remainder += x_mod_den;
            if (remainder >= den) {
                remainder -= den;
                ++quotient;
            }
        }
    }
    return quotient;
}

} // detail

template<numeric_arithmetic To, positive_ratio RatioT, numeric_arithmetic From>
[[nodiscard]] constexpr To multiply_by_ratio(From value) noexcept
{
    if constexpr (RatioT::num == 1 && RatioT::den == 1) {
        return static_cast<To>(value);

    } else {
        using common = symmetric_common_type_t<To, From, std::intmax_t>;
        constexpr common num = static_cast<common>(RatioT::num);
        constexpr common den = static_cast<common>(RatioT::den);
        common const x = static_cast<common>(value);

        if constexpr (RatioT::den == 1) {
            return static_cast<To>(x * num);
        } else if constexpr (RatioT::num == 1) {
            return static_cast<To>(x / den);
        } else if constexpr (std::integral<common>) {
            // `x * num / den` may overflow even if the result is representable
            common const quotient = x / den;
            common const remainder = x % den;

            if constexpr (detail::is_product_representable(RatioT::den - 1, RatioT::num)) {
                return static_cast<To>(quotient * num + remainder * num / den);

            } else {
                if constexpr (std::signed_integral<common>) {
                    if (remainder < 0) {
                        return static_cast<To>(quotient * num - static_cast<common>(
                            detail::multiply_remainder_by_ratio(static_cast<std::uintmax_t>(-remainder), RatioT::num, RatioT::den)
                        ));
                    }
                }
                return static_cast<To>(quotient * num + static_cast<common>(
                    detail::multiply_remainder_by_ratio(static_cast<std::uintmax_t>(remainder), RatioT::num, RatioT::den)
                ));
            }

        } else {
            return static_cast<To>(x * num / den);
        }
    }
}

} // iris

#endif
