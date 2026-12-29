#ifndef IRIS_ZZ_BITS_DETAIL_INT128_HPP
#define IRIS_ZZ_BITS_DETAIL_INT128_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <compare>
#include <concepts>
#include <type_traits>
#include <utility>

#include <cstdint>

namespace iris::detail {

struct uint128
{
    std::uint64_t high;
    std::uint64_t low;

    [[nodiscard]] friend constexpr auto operator<=>(uint128 const&, uint128 const&) noexcept = default;

    [[nodiscard]] friend constexpr uint128 operator+(uint128 const& a, uint128 const& b) noexcept
    {
        std::uint64_t const low = a.low + b.low;
        return {a.high + b.high + (low < a.low ? 1 : 0), low};
    }

    [[nodiscard]] friend constexpr uint128 operator-(uint128 const& a, uint128 const& b) noexcept
    {
        return {a.high - b.high - (a.low < b.low ? 1 : 0), a.low - b.low};
    }

    [[nodiscard]] friend constexpr uint128 operator*(uint128 const& a, uint128 const& b) noexcept
    {
        constexpr std::uint64_t mask = 0xFFFF'FFFF;
        std::uint64_t const a_low = a.low & mask;
        std::uint64_t const a_high = a.low >> 32;
        std::uint64_t const b_low = b.low & mask;
        std::uint64_t const b_high = b.low >> 32;

        std::uint64_t const middle1 = a_high * b_low + (a_low * b_low >> 32);
        std::uint64_t const middle2 = a_low * b_high + (middle1 & mask);
        std::uint64_t const carry = a_high * b_high + (middle1 >> 32) + (middle2 >> 32);
        return {carry + a.high * b.low + a.low * b.high, a.low * b.low};
    }

    [[nodiscard]] constexpr uint128 halved() const noexcept
    {
        return {high >> 1, (high << 63) | (low >> 1)};
    }
};

struct uint128_division
{
    uint128 quotient;
    uint128 remainder;
};

[[nodiscard]] constexpr uint128_division divide(uint128 const& a, uint128 const& b) noexcept
{
    if (b.high == 0 && a.high % b.low == 0) {
        return {{a.high / b.low, a.low / b.low}, {0, a.low % b.low}};
    }

    uint128_division result{{0, 0}, a};
    if (a < b) return result;

    uint128 divisor = b;
    uint128 bit{0, 1};
    while (divisor <= a - divisor) {
        divisor = divisor + divisor;
        bit = bit + bit;
    }

    for (; bit != uint128{0, 0}; bit = bit.halved(), divisor = divisor.halved()) {
        if (result.remainder >= divisor) {
            result.remainder = result.remainder - divisor;
            result.quotient = result.quotient + bit;
        }
    }
    return result;
}

class int128
{
public:
    template<std::integral T>
    constexpr explicit int128(T value) noexcept
        : bits_{std::cmp_less(value, 0) ? ~std::uint64_t{0} : 0, static_cast<std::uint64_t>(value)}
    {}

    template<std::integral T>
    [[nodiscard]] constexpr explicit operator T() const noexcept
    {
        return static_cast<T>(bits_.low);
    }

    [[nodiscard]] friend constexpr bool operator==(int128 const&, int128 const&) noexcept = default;

    [[nodiscard]] friend constexpr std::strong_ordering operator<=>(int128 const& a, int128 const& b) noexcept
    {
        if (a.is_negative() != b.is_negative()) {
            return a.is_negative() ? std::strong_ordering::less : std::strong_ordering::greater;
        }
        return a.bits_ <=> b.bits_;
    }

    [[nodiscard]] constexpr int128 operator-() const noexcept { return int128{uint128{0, 0} - bits_}; }

    [[nodiscard]] friend constexpr int128 operator+(int128 const& a, int128 const& b) noexcept { return int128{a.bits_ + b.bits_}; }
    [[nodiscard]] friend constexpr int128 operator-(int128 const& a, int128 const& b) noexcept { return int128{a.bits_ - b.bits_}; }
    [[nodiscard]] friend constexpr int128 operator*(int128 const& a, int128 const& b) noexcept { return int128{a.bits_ * b.bits_}; }

    [[nodiscard]] friend constexpr int128 operator/(int128 const& a, int128 const& b) noexcept
    {
        int128 const quotient{detail::divide(a.magnitude(), b.magnitude()).quotient};
        return a.is_negative() != b.is_negative() ? -quotient : quotient;
    }

    [[nodiscard]] friend constexpr int128 operator%(int128 const& a, int128 const& b) noexcept
    {
        int128 const remainder{detail::divide(a.magnitude(), b.magnitude()).remainder};
        return a.is_negative() ? -remainder : remainder;
    }

private:
    constexpr explicit int128(uint128 const& bits) noexcept
        : bits_(bits)
    {}

    [[nodiscard]] constexpr bool is_negative() const noexcept { return (bits_.high >> 63) != 0; }
    [[nodiscard]] constexpr uint128 magnitude() const noexcept { return is_negative() ? uint128{0, 0} - bits_ : bits_; }

    uint128 bits_;
};

template<std::integral To, std::integral From>
[[nodiscard]] constexpr bool in_range(From value) noexcept
{
    return std::in_range<To>(value);
}

template<std::integral To>
[[nodiscard]] constexpr bool in_range(int128 const& value) noexcept
{
    return int128(static_cast<To>(value)) == value;
}

// One bit is reserved for addition
template<int Bits>
using exact_integer_t = std::conditional_t<(Bits <= 62), std::intmax_t, int128>;

} // iris::detail

#endif
