#ifndef IRIS_ZZ_UNITS_DETAIL_QUANTITY_BASE_HPP
#define IRIS_ZZ_UNITS_DETAIL_QUANTITY_BASE_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/units/format_traits.hpp>
#include <iris/units/traits.hpp>

#include <iris/type_traits.hpp>
#include <iris/math.hpp>

#include <format>
#include <numeric>
#include <algorithm>
#include <functional>
#include <limits>
#include <type_traits>
#include <concepts>
#include <compare> // IWYU pragma: keep
#include <utility>

#include <cmath> // IWYU pragma: keep
#include <cstddef> // IWYU pragma: keep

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

template<class First, class... Rest>
using common_quantity_t = std::common_type_t<
    rebind_t<First, symmetric_common_type_t<value_type_t<First>, value_type_t<Rest>...>>,
    rebind_t<Rest, symmetric_common_type_t<value_type_t<First>, value_type_t<Rest>...>>...
>;

template<class First, class... Rest>
concept convertible_to_common_quantity =
    (quantity_base_family<First, Rest> && ...) &&
    std::convertible_to<First, common_quantity_t<First, Rest...>> &&
    (std::convertible_to<Rest, common_quantity_t<First, Rest...>> && ...);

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
        using common = std::common_type_t<Self, Other>;
        return static_cast<common>(self).value == static_cast<common>(other).value;
    }

    template<class Self, class Other>
        requires quantity_base_family<Self, Other>
    [[nodiscard]] constexpr auto
    operator<=>(this Self const& self, Other const& other) noexcept
    {
        using common = std::common_type_t<Self, Other>;
        return static_cast<common>(self).value <=> static_cast<common>(other).value;
    }

    // ----------------------------------------------------

    template<quantity_base_class Self>
    [[nodiscard]] constexpr Self
    operator+(this Self const& self) noexcept
    {
        return self;
    }

    template<quantity_base_class Self>
    [[nodiscard]] constexpr Self
    operator-(this Self const& self) noexcept
    {
        return Self{static_cast<value_type_t<Self>>(-self.value)};
    }

    template<class Self>
        requires std::integral<value_type_t<Self>>
    constexpr Self&
    operator++(this Self& self) noexcept
    {
        ++self.value;
        return self;
    }

    template<class Self>
        requires std::integral<value_type_t<Self>>
    [[nodiscard]] constexpr Self
    operator++(this Self& self, int) noexcept
    {
        return Self{self.value++};
    }

    template<class Self>
        requires std::integral<value_type_t<Self>>
    constexpr Self&
    operator--(this Self& self) noexcept
    {
        --self.value;
        return self;
    }

    template<class Self>
        requires std::integral<value_type_t<Self>>
    [[nodiscard]] constexpr Self
    operator--(this Self& self, int) noexcept
    {
        return Self{self.value--};
    }

    // ----------------------------------------------------

    template<class Self, class Other>
        requires quantity_base_family<Self, Other>
    [[nodiscard]] constexpr std::common_type_t<Self, Other>
    operator+(this Self const& self, Other const& other) noexcept
    {
        using result = std::common_type_t<Self, Other>;
        return result{static_cast<value_type_t<result>>(
            static_cast<result>(self).value + static_cast<result>(other).value
        )};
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
        return result{static_cast<value_type_t<result>>(
            static_cast<result>(self).value - static_cast<result>(other).value
        )};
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
    [[nodiscard]] constexpr auto
    operator*(this Self const& self, U scalar) noexcept
        -> rebind_t<Self, std::common_type_t<value_type_t<Self>, U>>
    {
        using common = std::common_type_t<value_type_t<Self>, U>;
        return rebind_t<Self, common>{static_cast<common>(self.value * scalar)};
    }

    // Scalar on the left (cannot use explicit object parameter)
    template<numeric_arithmetic U, quantity_base_class Q>
        requires std::derived_from<Q, quantity_base> // depend on self type to avoid ODR
    [[nodiscard]] friend constexpr auto
    operator*(U scalar, Q const& q) noexcept
        -> rebind_t<Q, std::common_type_t<value_type_t<Q>, U>>
    {
        using common = std::common_type_t<value_type_t<Q>, U>;
        return rebind_t<Q, common>{static_cast<common>(scalar * q.value)};
    }

    template<class Self, quantity_base_class Other>
    void operator*(this Self const&, Other const&) = delete;

    // ----------------------------------------------------

    template<class Self, numeric_arithmetic U>
    [[nodiscard]] constexpr auto
    operator/(this Self const& self, U scalar) noexcept
        -> rebind_t<Self, std::common_type_t<value_type_t<Self>, U>>
    {
        using common = std::common_type_t<value_type_t<Self>, U>;
        return rebind_t<Self, common>{static_cast<common>(self.value / scalar)};
    }

    template<class Self, class Other>
        requires quantity_base_family<Self, Other>
    [[nodiscard]] constexpr value_type_t<std::common_type_t<Self, Other>>
    operator/(this Self const& self, Other const& other) noexcept
    {
        using common = std::common_type_t<Self, Other>;
        return static_cast<value_type_t<common>>(
            static_cast<common>(self).value / static_cast<common>(other).value
        );
    }

    template<numeric_arithmetic U, quantity_base_class Q>
        requires std::derived_from<Q, quantity_base> // depend on self type to avoid ODR
    friend void operator/(U, Q const&) = delete;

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
        requires std::integral<value_type_t<Self>> && std::integral<U>
    [[nodiscard]] constexpr auto
    operator%(this Self const& self, U scalar) noexcept
        -> rebind_t<Self, std::common_type_t<value_type_t<Self>, U>>
    {
        using common = std::common_type_t<value_type_t<Self>, U>;
        return rebind_t<Self, common>{static_cast<common>(self.value % scalar)};
    }

    template<class Self, class Other>
        requires
            std::integral<value_type_t<Self>> &&
            std::integral<value_type_t<Other>> &&
            quantity_base_family<Self, Other>
    [[nodiscard]] constexpr std::common_type_t<Self, Other>
    operator%(this Self const& self, Other const& other) noexcept
    {
        using result = std::common_type_t<Self, Other>;
        return result{static_cast<value_type_t<result>>(
            static_cast<result>(self).value % static_cast<result>(other).value
        )};
    }

    template<numeric_arithmetic U, quantity_base_class Q>
        requires std::derived_from<Q, quantity_base> // depend on self type to avoid ODR
    friend void operator%(U, Q const&) = delete;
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
    return detail::rebind_t<Q, ToValueT>{static_cast<ToValueT>(q.value)};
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
    } else {
        return Q{static_cast<detail::value_type_t<Q>>(std::abs(q.value))};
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
    return (std::min)(static_cast<result>(a), static_cast<result>(b));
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
    return (std::max)(static_cast<result>(a), static_cast<result>(b));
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
    return std::clamp(static_cast<result>(v), static_cast<result>(lo), static_cast<result>(hi));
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
    return result{std::midpoint(static_cast<result>(a).value, static_cast<result>(b).value)};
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
