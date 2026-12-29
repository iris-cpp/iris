#ifndef IRIS_ZZ_UNITS_DETAIL_QUANTITY_BASE_HPP
#define IRIS_ZZ_UNITS_DETAIL_QUANTITY_BASE_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/units/format_traits.hpp>
#include <iris/units/traits.hpp>

#include <iris/type_traits.hpp>
#include <iris/math.hpp>

#include <iris/bits/detail/int128.hpp>

#include <bit>
#include <format>
#include <numeric>
#include <algorithm>
#include <functional>
#include <limits>
#include <ratio>
#include <type_traits>
#include <concepts>
#include <compare> // IWYU pragma: keep
#include <utility>

#include <cassert>
#include <cmath> // IWYU pragma: keep
#include <cstddef> // IWYU pragma: keep
#include <cstdint>

namespace iris::units::detail {

template<class T>
class quantity_base;

template<class Q>
concept quantity_base_class =
    unit_class<Q> &&
    std::derived_from<std::remove_cvref_t<Q>, quantity_base<value_type_t<Q>>>;

template<class A, class B>
concept quantity_base_family =
    quantity_base_class<A> &&
    quantity_base_class<B> &&
    requires {
        typename std::common_type_t<A, B>;
    } &&
    quantity_base_class<std::common_type_t<A, B>>;

template<class... Qs>
struct common_quantity : std::common_type<Qs...> {};
template<class... Qs>
using common_quantity_t = common_quantity<Qs...>::type;

template<class Q, class... Qs>
using rebind_to_common_value_t = rebind_t<Q, symmetric_common_type_t<value_type_t<Qs>...>>;

// `std::common_type_t<int, unsigned, double>` of the units does not exist, since it is
// determined from the first two
template<class... Qs>
    requires
        (std::floating_point<value_type_t<Qs>> || ...) &&
        requires { typename std::common_type_t<rebind_to_common_value_t<Qs, Qs...>...>; }
struct common_quantity<Qs...> : std::common_type<rebind_to_common_value_t<Qs, Qs...>...> {};

template<class... Qs>
concept convertible_to_common_quantity =
    (quantity_base_class<Qs> && ...) &&
    requires { typename common_quantity_t<Qs...>; } &&
    quantity_base_class<common_quantity_t<Qs...>> &&
    (std::convertible_to<Qs, common_quantity_t<Qs...>> && ...);

// ----------------------------------------------------

inline void value_is_out_of_range() noexcept {}

constexpr void expect_in_range(bool in_range) noexcept
{
    if consteval {
        if (!in_range) {
            detail::value_is_out_of_range(); // not a constant expression
        }

    } else {
        assert(in_range);
    }
}

template<std::integral To, std::floating_point From>
[[nodiscard]] constexpr bool truncates_in_range(From value) noexcept
{
    constexpr From min = static_cast<From>((std::numeric_limits<To>::min)());
    constexpr From end = static_cast<From>((std::numeric_limits<To>::max)() / 2 + 1) * 2; // `max + 1` may overflow
    return (value >= min || value > min - 1) && value < end;
}

template<numeric_arithmetic To, class From>
[[nodiscard]] constexpr To checked_cast(From value) noexcept
{
    if constexpr (std::integral<To>) {
        if constexpr (std::floating_point<From>) {
            bool const in_range = detail::truncates_in_range<To>(value);
            detail::expect_in_range(in_range);
            if (!in_range) {
                if (value > 0) return (std::numeric_limits<To>::max)();
                if (value < 0) return (std::numeric_limits<To>::min)();
                return To{}; // NaN
            }

        } else {
            detail::expect_in_range(iris::detail::in_range<To>(value));
        }
    }
    return static_cast<To>(value);
}

// ----------------------------------------------------

template<class Q, class Common>
inline constexpr std::intmax_t unit_scale = std::ratio_divide<unit_ratio_t<Q>, unit_ratio_t<Common>>::num;

template<class Q, class Common>
inline constexpr int scaled_digits =
    std::numeric_limits<value_type_t<Q>>::digits +
    std::bit_width(static_cast<std::uintmax_t>(unit_scale<Q, Common>));

template<class T>
struct operands
{
    T first;
    T second;
};

template<class Common, class A, class B>
[[nodiscard]] constexpr auto exact_operands(A const& a, B const& b) noexcept
{
    using T = value_type_t<Common>;
    if constexpr (std::floating_point<T>) {
        return operands<T>{static_cast<Common>(a).value, static_cast<Common>(b).value};

    } else {
        using exact = iris::detail::exact_integer_t<(std::max)(scaled_digits<A, Common>, scaled_digits<B, Common>)>;
        return operands<exact>{
            exact(a.value) * exact(unit_scale<A, Common>),
            exact(b.value) * exact(unit_scale<B, Common>)
        };
    }
}

// Avoids 128-bit comparison and division of 64-bit integers which are not scaled
template<class Common, class A, class B>
[[nodiscard]] constexpr auto common_operands(A const& a, B const& b) noexcept
{
    using T = value_type_t<Common>;
    if constexpr (std::integral<T> && unit_scale<A, Common> == 1 && unit_scale<B, Common> == 1) {
        return operands<T>{static_cast<T>(a.value), static_cast<T>(b.value)};
    } else {
        return detail::exact_operands<Common>(a, b);
    }
}

template<numeric_arithmetic To, class T>
[[nodiscard]] constexpr To divide(T a, T b) noexcept
{
    if constexpr (!std::floating_point<T>) {
        assert(b != T(0));
    }
    if constexpr (std::signed_integral<T>) {
        if (b == -1) { // `min / -1` is undefined
            using exact = iris::detail::exact_integer_t<std::numeric_limits<T>::digits + 1>;
            return detail::checked_cast<To>(-exact(a));
        }
    }
    return detail::checked_cast<To>(a / b);
}

template<numeric_arithmetic To, class T>
[[nodiscard]] constexpr To modulo(T a, T b) noexcept
{
    if constexpr (std::floating_point<T>) {
        return std::fmod(a, b);

    } else {
        assert(b != T(0));
        if constexpr (std::signed_integral<T>) {
            if (b == -1) return To{}; // `min % -1` is undefined
        }
        return detail::checked_cast<To>(a % b);
    }
}

template<class Q, class U>
using scaled_t = rebind_t<Q, sign_preserving_common_type_t<value_type_t<Q>, U>>;

template<class Q, class U>
concept scalable_by = !mixed_signedness<value_type_t<Q>, U>;

// ----------------------------------------------------

// The part of a "quantity" which does not depend on how the values of different
// specializations are converted to each other
template<class T>
class quantity_base
{
    static_assert(numeric_arithmetic<T>);
    static_assert(std::same_as<std::remove_cv_t<T>, T>);

public:
    using value_type = T;

    T value{};

    constexpr quantity_base() noexcept = default;

    constexpr explicit quantity_base(T value) noexcept
        : value(value)
    {}

    template<std::floating_point U>
        requires std::integral<T>
    explicit quantity_base(U) = delete;

    [[nodiscard]] constexpr explicit operator T() const noexcept
    {
        return value;
    }

    // ----------------------------------------------------

    template<class Self, class Other>
        requires quantity_base_family<Self, Other>
    [[nodiscard]] constexpr bool
    operator==(this Self const& self, Other const& other) noexcept
    {
        auto const [a, b] = detail::common_operands<std::common_type_t<Self, Other>>(self, other);
        return a == b;
    }

    template<class Self, class Other>
        requires quantity_base_family<Self, Other>
    [[nodiscard]] constexpr auto
    operator<=>(this Self const& self, Other const& other) noexcept
    {
        auto const [a, b] = detail::common_operands<std::common_type_t<Self, Other>>(self, other);
        return a <=> b;
    }

    // ----------------------------------------------------

    template<quantity_base_class Self>
    [[nodiscard]] constexpr Self
    operator+(this Self const& self) noexcept
    {
        return self;
    }

    template<quantity_base_class Self>
        requires (!std::unsigned_integral<value_type_t<Self>>)
    [[nodiscard]] constexpr Self
    operator-(this Self const& self) noexcept
    {
        if constexpr (std::integral<T>) {
            using exact = iris::detail::exact_integer_t<std::numeric_limits<T>::digits + 1>;
            return Self{detail::checked_cast<T>(-exact(self.value))};
        } else {
            return Self{-self.value};
        }
    }

    template<class Self>
        requires std::integral<value_type_t<Self>>
    constexpr Self&
    operator++(this Self& self) noexcept
    {
        return self = self + Self{T{1}};
    }

    template<class Self>
        requires std::integral<value_type_t<Self>>
    [[nodiscard]] constexpr Self
    operator++(this Self& self, int) noexcept
    {
        Self const old = self;
        ++self;
        return old;
    }

    template<class Self>
        requires std::integral<value_type_t<Self>>
    constexpr Self&
    operator--(this Self& self) noexcept
    {
        return self = self - Self{T{1}};
    }

    template<class Self>
        requires std::integral<value_type_t<Self>>
    [[nodiscard]] constexpr Self
    operator--(this Self& self, int) noexcept
    {
        Self const old = self;
        --self;
        return old;
    }

    // ----------------------------------------------------

    template<class Self, class Other>
        requires quantity_base_family<Self, Other>
    [[nodiscard]] constexpr std::common_type_t<Self, Other>
    operator+(this Self const& self, Other const& other) noexcept
    {
        using result = std::common_type_t<Self, Other>;
        auto const [a, b] = detail::exact_operands<result>(self, other);
        return result{detail::checked_cast<value_type_t<result>>(a + b)};
    }

    template<class Self, quantity_base_class Other>
        requires requires(Self& self, Other const& other) { self = self + other; }
    constexpr Self&
    operator+=(this Self& self, Other const& other) noexcept
    {
        return self = self + other;
    }

    template<class Self, class Other>
        requires quantity_base_family<Self, Other>
    [[nodiscard]] constexpr std::common_type_t<Self, Other>
    operator-(this Self const& self, Other const& other) noexcept
    {
        using result = std::common_type_t<Self, Other>;
        auto const [a, b] = detail::exact_operands<result>(self, other);
        return result{detail::checked_cast<value_type_t<result>>(a - b)};
    }

    template<class Self, quantity_base_class Other>
        requires requires(Self& self, Other const& other) { self = self - other; }
    constexpr Self&
    operator-=(this Self& self, Other const& other) noexcept
    {
        return self = self - other;
    }

    // ----------------------------------------------------

    template<class Self, numeric_arithmetic U>
        requires requires(Self& self, U scalar) { self = self * scalar; }
    constexpr Self&
    operator*=(this Self& self, U scalar) noexcept
    {
        return self = self * scalar;
    }

    template<class Self, numeric_arithmetic U>
        requires requires(Self& self, U scalar) { self = self / scalar; }
    constexpr Self&
    operator/=(this Self& self, U scalar) noexcept
    {
        return self = self / scalar;
    }

    // ----------------------------------------------------

    template<class Self, numeric_arithmetic U>
        requires scalable_by<Self, U>
    [[nodiscard]] constexpr auto
    operator*(this Self const& self, U scalar) noexcept
        -> scaled_t<Self, U>
    {
        using common = value_type_t<scaled_t<Self, U>>;
        if constexpr (std::integral<common>) {
            using exact = iris::detail::exact_integer_t<std::numeric_limits<T>::digits + std::numeric_limits<U>::digits>;
            return scaled_t<Self, U>{detail::checked_cast<common>(exact(self.value) * exact(scalar))};
        } else {
            return scaled_t<Self, U>{static_cast<common>(self.value) * static_cast<common>(scalar)};
        }
    }

    // Scalar on the left (cannot use explicit object parameter)
    template<numeric_arithmetic U, quantity_base_class Q>
        requires
            std::derived_from<Q, quantity_base> && // depend on self type to avoid ODR
            scalable_by<Q, U>
    [[nodiscard]] friend constexpr auto
    operator*(U scalar, Q const& q) noexcept
        -> scaled_t<Q, U>
    {
        return q * scalar;
    }

    // ----------------------------------------------------

    template<class Self, numeric_arithmetic U>
        requires scalable_by<Self, U>
    [[nodiscard]] constexpr auto
    operator/(this Self const& self, U scalar) noexcept
        -> scaled_t<Self, U>
    {
        using common = value_type_t<scaled_t<Self, U>>;
        return scaled_t<Self, U>{detail::divide<common>(static_cast<common>(self.value), static_cast<common>(scalar))};
    }

    template<class Self, class Other>
        requires quantity_base_family<Self, Other>
    [[nodiscard]] constexpr value_type_t<std::common_type_t<Self, Other>>
    operator/(this Self const& self, Other const& other) noexcept
    {
        using common = std::common_type_t<Self, Other>;
        auto const [a, b] = detail::common_operands<common>(self, other);
        return detail::divide<value_type_t<common>>(a, b);
    }

    // ----------------------------------------------------

    template<class Self, numeric_arithmetic U>
        requires requires(Self& self, U scalar) { self = self % scalar; }
    constexpr Self&
    operator%=(this Self& self, U scalar) noexcept
    {
        return self = self % scalar;
    }

    template<class Self, quantity_base_class Other>
        requires requires(Self& self, Other const& other) { self = self % other; }
    constexpr Self&
    operator%=(this Self& self, Other const& other) noexcept
    {
        return self = self % other;
    }

    template<class Self, numeric_arithmetic U>
        requires scalable_by<Self, U>
    [[nodiscard]] constexpr auto
    operator%(this Self const& self, U scalar) noexcept
        -> scaled_t<Self, U>
    {
        using common = value_type_t<scaled_t<Self, U>>;
        return scaled_t<Self, U>{detail::modulo<common>(static_cast<common>(self.value), static_cast<common>(scalar))};
    }

    template<class Self, class Other>
        requires quantity_base_family<Self, Other>
    [[nodiscard]] constexpr std::common_type_t<Self, Other>
    operator%(this Self const& self, Other const& other) noexcept
    {
        using result = std::common_type_t<Self, Other>;
        auto const [a, b] = detail::common_operands<result>(self, other);
        return result{detail::modulo<value_type_t<result>>(a, b)};
    }
};

} // iris::units::detail

template<iris::units::detail::quantity_base_class Q>
    requires std::same_as<std::remove_cvref_t<Q>, Q>
class std::numeric_limits<Q> : public std::numeric_limits<iris::units::detail::value_type_t<Q>>
{
    using base = std::numeric_limits<iris::units::detail::value_type_t<Q>>;

public:
    [[nodiscard]] static constexpr Q (min)() noexcept { return Q{(base::min)()}; }
    [[nodiscard]] static constexpr Q (max)() noexcept { return Q{(base::max)()}; }
    [[nodiscard]] static constexpr Q lowest() noexcept { return Q{base::lowest()}; }
    [[nodiscard]] static constexpr Q epsilon() noexcept { return Q{base::epsilon()}; }
    [[nodiscard]] static constexpr Q round_error() noexcept { return Q{base::round_error()}; }
    [[nodiscard]] static constexpr Q infinity() noexcept { return Q{base::infinity()}; }
    [[nodiscard]] static constexpr Q quiet_NaN() noexcept { return Q{base::quiet_NaN()}; }
    [[nodiscard]] static constexpr Q signaling_NaN() noexcept { return Q{base::signaling_NaN()}; }
    [[nodiscard]] static constexpr Q denorm_min() noexcept { return Q{base::denorm_min()}; }
};

namespace iris::units {

template<numeric_arithmetic ToValueT, detail::quantity_base_class Q>
[[nodiscard]] constexpr detail::rebind_t<Q, ToValueT>
quantity_cast(Q const& q) noexcept
{
    return detail::rebind_t<Q, ToValueT>{detail::checked_cast<ToValueT>(q.value)};
}

// --------------------------------------------------

using iris::isnan;

// Takes `q` by value to be preferred over the unconstrained `std::isnan(T)` of MSVC,
// which is also found by ADL when `Q` has a template argument in `std`.
template<detail::quantity_base_class Q>
[[nodiscard]] constexpr bool isnan(Q q) noexcept
{
    return iris::isnan(q.value);
}

// --------------------------------------------------

template<detail::quantity_base_class Q>
    requires std::floating_point<detail::value_type_t<Q>>
[[nodiscard]] constexpr Q trunc(Q const& q) noexcept
{
    return Q{std::trunc(q.value)};
}

template<detail::quantity_base_class Q>
    requires std::integral<detail::value_type_t<Q>>
[[nodiscard]] constexpr Q trunc(Q const& q) noexcept
{
    return q;
}

template<detail::quantity_base_class Q>
    requires std::floating_point<detail::value_type_t<Q>>
[[nodiscard]] constexpr Q floor(Q const& q) noexcept
{
    return Q{std::floor(q.value)};
}

template<detail::quantity_base_class Q>
    requires std::integral<detail::value_type_t<Q>>
[[nodiscard]] constexpr Q floor(Q const& q) noexcept
{
    return q;
}

template<detail::quantity_base_class Q>
    requires std::floating_point<detail::value_type_t<Q>>
[[nodiscard]] constexpr Q ceil(Q const& q) noexcept
{
    return Q{std::ceil(q.value)};
}

template<detail::quantity_base_class Q>
    requires std::integral<detail::value_type_t<Q>>
[[nodiscard]] constexpr Q ceil(Q const& q) noexcept
{
    return q;
}

template<detail::quantity_base_class Q>
    requires std::floating_point<detail::value_type_t<Q>>
[[nodiscard]] constexpr Q round(Q const& q) noexcept
{
    return Q{std::round(q.value)};
}

template<detail::quantity_base_class Q>
    requires std::integral<detail::value_type_t<Q>>
[[nodiscard]] constexpr Q round(Q const& q) noexcept
{
    return q;
}

template<detail::quantity_base_class Q>
[[nodiscard]] constexpr Q abs(Q const& q) noexcept
{
    if constexpr (std::unsigned_integral<detail::value_type_t<Q>>) {
        return q;
    } else if constexpr (std::integral<detail::value_type_t<Q>>) {
        return q.value < 0 ? -q : q;
    } else {
        return Q{std::abs(q.value)};
    }
}

// --------------------------------------------------

// Returns by value, unlike `std::min`, since the result is in the common
// representation and may not be any of the arguments. `std::min` remains
// available when a reference is wanted, but only for a single representation.
template<detail::quantity_base_class A, detail::quantity_base_class B>
    requires detail::quantity_base_family<A, B>
[[nodiscard]] constexpr std::common_type_t<A, B>
(min)(A const& a, B const& b) noexcept
{
    using result = std::common_type_t<A, B>;
    return b < a ? static_cast<result>(b) : static_cast<result>(a);
}

// Returns by value, unlike `std::min`, since the result is in the common
// representation and may not be any of the arguments. `std::min` remains
// available when a reference is wanted, but only for a single representation.
template<detail::quantity_base_class A, detail::quantity_base_class B, class Comp>
    requires
        detail::quantity_base_family<A, B> &&
        std::strict_weak_order<Comp&, std::common_type_t<A, B> const&, std::common_type_t<A, B> const&>
[[nodiscard]] constexpr std::common_type_t<A, B>
(min)(A const& a, B const& b, Comp&& comp)
    noexcept(std::is_nothrow_invocable_v<Comp&, std::common_type_t<A, B> const&, std::common_type_t<A, B> const&>)
{
    using result = std::common_type_t<A, B>;
    return (std::min)(static_cast<result>(a), static_cast<result>(b), std::forward<Comp>(comp));
}

// Returns by value, unlike `std::max`, since the result is in the common
// representation and may not be any of the arguments. `std::max` remains
// available when a reference is wanted, but only for a single representation.
template<detail::quantity_base_class A, detail::quantity_base_class B>
    requires detail::quantity_base_family<A, B>
[[nodiscard]] constexpr std::common_type_t<A, B>
(max)(A const& a, B const& b) noexcept
{
    using result = std::common_type_t<A, B>;
    return a < b ? static_cast<result>(b) : static_cast<result>(a);
}

// Returns by value, unlike `std::max`, since the result is in the common
// representation and may not be any of the arguments. `std::max` remains
// available when a reference is wanted, but only for a single representation.
template<detail::quantity_base_class A, detail::quantity_base_class B, class Comp>
    requires
        detail::quantity_base_family<A, B> &&
        std::strict_weak_order<Comp&, std::common_type_t<A, B> const&, std::common_type_t<A, B> const&>
[[nodiscard]] constexpr std::common_type_t<A, B>
(max)(A const& a, B const& b, Comp&& comp)
    noexcept(std::is_nothrow_invocable_v<Comp&, std::common_type_t<A, B> const&, std::common_type_t<A, B> const&>)
{
    using result = std::common_type_t<A, B>;
    return (std::max)(static_cast<result>(a), static_cast<result>(b), std::forward<Comp>(comp));
}

// Returns by value, unlike `std::clamp`, since the result is in the common
// representation and may not be any of the arguments. `std::clamp` remains
// available when a reference is wanted, but only for a single representation.
template<detail::quantity_base_class Q, detail::quantity_base_class Lo, detail::quantity_base_class Hi>
    requires detail::convertible_to_common_quantity<Q, Lo, Hi>
[[nodiscard]] constexpr detail::common_quantity_t<Q, Lo, Hi>
clamp(Q const& v, Lo const& lo, Hi const& hi) noexcept
{
    using result = detail::common_quantity_t<Q, Lo, Hi>;
    if constexpr (std::integral<detail::value_type_t<result>>) {
        if (v < lo) return static_cast<result>(lo);
        if (hi < v) return static_cast<result>(hi);
        return static_cast<result>(v);

    } else {
        return std::clamp(static_cast<result>(v), static_cast<result>(lo), static_cast<result>(hi));
    }
}

// Returns by value, unlike `std::clamp`, since the result is in the common
// representation and may not be any of the arguments. `std::clamp` remains
// available when a reference is wanted, but only for a single representation.
template<detail::quantity_base_class Q, detail::quantity_base_class Lo, detail::quantity_base_class Hi, class Comp>
    requires
        detail::convertible_to_common_quantity<Q, Lo, Hi> &&
        std::strict_weak_order<Comp&, detail::common_quantity_t<Q, Lo, Hi> const&, detail::common_quantity_t<Q, Lo, Hi> const&>
[[nodiscard]] constexpr detail::common_quantity_t<Q, Lo, Hi>
clamp(Q const& v, Lo const& lo, Hi const& hi, Comp&& comp)
    noexcept(std::is_nothrow_invocable_v<Comp&, detail::common_quantity_t<Q, Lo, Hi> const&, detail::common_quantity_t<Q, Lo, Hi> const&>)
{
    using result = detail::common_quantity_t<Q, Lo, Hi>;
    return std::clamp(static_cast<result>(v), static_cast<result>(lo), static_cast<result>(hi), std::forward<Comp>(comp));
}

// ---------------------------------------------------

template<detail::quantity_base_class A, detail::quantity_base_class B>
    requires detail::quantity_base_family<A, B>
[[nodiscard]] constexpr std::common_type_t<A, B>
midpoint(A a, B b) noexcept
{
    using result = std::common_type_t<A, B>;
    auto const [from, to] = detail::exact_operands<result>(a, b);
    if constexpr (std::integral<detail::value_type_t<result>>) {
        using exact = std::remove_const_t<decltype(from)>;
        return result{detail::checked_cast<detail::value_type_t<result>>(from + (to - from) / exact(2))};
    } else {
        return result{std::midpoint(from, to)};
    }
}

template<detail::quantity_base_class A, detail::quantity_base_class B, numeric_arithmetic T>
    requires
        detail::quantity_base_family<A, B> &&
        std::floating_point<detail::value_type_t<std::common_type_t<A, B>>>
[[nodiscard]] constexpr std::common_type_t<A, B>
lerp(A a, B b, T t) noexcept
{
    using result = std::common_type_t<A, B>;
    using common = detail::value_type_t<result>;
    return result{std::lerp(static_cast<result>(a).value, static_cast<result>(b).value, static_cast<common>(t))};
}

} // iris::units

template<iris::units::detail::quantity_base_class Q>
struct std::hash<Q>
{
    [[nodiscard]] static std::size_t operator()(Q const& q) noexcept
    {
        return std::hash<iris::units::detail::value_type_t<Q>>{}(q.value);
    }
};

template<iris::units::detail::quantity_base_class Q, class CharT>
struct std::formatter<Q, CharT> : std::formatter<iris::units::detail::value_type_t<Q>, CharT>
{
    auto format(Q const& q, auto& ctx) const
    {
        return std::formatter<iris::units::detail::value_type_t<Q>, CharT>::format(q.value, ctx);
    }
};

template<iris::units::detail::quantity_base_class Q, class CharT>
    requires iris::units::has_unit_symbol<Q, CharT>
struct std::formatter<Q, CharT> : iris::units::detail::unit_formatter<Q, CharT>
{};

#endif
