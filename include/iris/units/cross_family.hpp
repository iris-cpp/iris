#ifndef IRIS_ZZ_UNITS_CROSS_FAMILY_HPP
#define IRIS_ZZ_UNITS_CROSS_FAMILY_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/units/detail/quantity_base.hpp> // IWYU pragma: export
#include <iris/units/format_traits.hpp>
#include <iris/units/quantity.hpp>
#include <iris/units/ratio_quantity.hpp>
#include <iris/units/traits.hpp>

#include <iris/fixed_string.hpp>
#include <iris/ratio.hpp>
#include <iris/type_traits.hpp>

#include <algorithm>
#include <concepts>
#include <type_traits>

namespace iris::units {

namespace detail {

template<class A, class B>
concept same_kind = unit_family_with<A, B> || ratio_quantity_family_with<A, B>;

template<class Q>
concept quotient_operand =
    std::same_as<std::remove_cvref_t<Q>, Q> &&
    (quantity_class<Q> || ratio_quantity_class<Q>);

template<class Num, class Den>
concept quotient_operands =
    quotient_operand<Num> &&
    quotient_operand<Den> &&
    !same_kind<Num, Den> &&
    std::floating_point<value_type_t<Num>> &&
    std::same_as<value_type_t<Num>, value_type_t<Den>>;

} // detail

// The quotient of two quantities of different kinds, e.g., pixels per meter. It is
// obtained by dividing the quantities, and is a quantity by itself:
//
//   auto const px_per_m = Pixel{4600.0} / meter{1.0};
//   auto const px = centimeter<int>{151} * px_per_m;
//   auto const m = Pixel{2300.0} / px_per_m;
//
// Neither `Num` nor `Den` can be a quotient, since the type of nested quotient is not
// unique. For example, `(m/s) / ((m/s)/s)` would be `m/(m/s)` rather than `s`.
//
// Note: In order to lift the above limitation, we would need type-level strong ordering
// (and sort-unique operation) for the normalization. Although technically possible, we
// currently do not provide such feature due to lack of use case.
template<class Num, class Den>
    requires detail::quotient_operands<Num, Den>
class quotient_quantity;

template<class Num, class Den>
inline constexpr bool enable_unit<quotient_quantity<Num, Den>> = true;

template<class Num, class Den>
struct unit_traits<quotient_quantity<Num, Den>>
{
    using value_type = detail::value_type_t<Num>;

    template<class U>
    using base_rebind = detail::quantity_base<U>;

    // The constraint is required for MSVC, which substitutes the return type of
    // `quantity_cast` before checking the constraints of the function.
    template<numeric_arithmetic U>
    using rebind = quotient_quantity<detail::rebind_t<Num, U>, detail::rebind_t<Den, U>>;
};

namespace detail {

template<class Q>
inline constexpr bool is_quotient_quantity = false;

template<class Num, class Den>
inline constexpr bool is_quotient_quantity<quotient_quantity<Num, Den>> = true;

} // detail

template<class Q>
concept quotient_quantity_class = detail::is_quotient_quantity<std::remove_cvref_t<Q>>;

namespace detail {

template<class Q>
struct unit_ratio
{
    using type = std::ratio<1>;
};

template<ratio_quantity_class Q>
struct unit_ratio<Q>
{
    using type = ratio_type_t<Q>;
};

template<class Q>
using numerator_t = std::remove_cvref_t<Q>::numerator_type;

template<class Q>
using denominator_t = std::remove_cvref_t<Q>::denominator_type;

template<class Q>
using numerator_ratio_t = unit_ratio<numerator_t<Q>>::type;

template<class Q>
using denominator_ratio_t = unit_ratio<denominator_t<Q>>::type;

template<class From, class To>
concept quotient_convertible_to =
    quotient_quantity_class<From> &&
    quotient_quantity_class<To> &&
    same_kind<numerator_t<From>, numerator_t<To>> &&
    same_kind<denominator_t<From>, denominator_t<To>> &&
    ratio_divisible_by<numerator_ratio_t<From>, numerator_ratio_t<To>> &&
    ratio_divisible_by<denominator_ratio_t<From>, denominator_ratio_t<To>> &&
    ratio_divisible_by<
        std::ratio_divide<numerator_ratio_t<From>, numerator_ratio_t<To>>,
        std::ratio_divide<denominator_ratio_t<From>, denominator_ratio_t<To>>
    >;

template<class... Qs>
using common_value_t = std::common_type_t<value_type_t<Qs>...>;

template<class Num, class Den, class T>
using make_quotient_t = quotient_quantity<rebind_t<Num, T>, rebind_t<Den, T>>;

template<class Num, class Den, class T>
concept quotient_constructible = requires { typename make_quotient_t<Num, Den, T>; };

} // detail

template<class To, quotient_quantity_class Q>
    requires std::same_as<std::remove_cvref_t<To>, To> && detail::quotient_convertible_to<Q, To>
[[nodiscard]] constexpr To
quantity_cast(Q const& q) noexcept
{
    using factor = std::ratio_divide<
        std::ratio_divide<detail::numerator_ratio_t<Q>, detail::numerator_ratio_t<To>>,
        std::ratio_divide<detail::denominator_ratio_t<Q>, detail::denominator_ratio_t<To>>
    >;
    return To{iris::multiply_by_ratio<detail::value_type_t<To>, factor>(q.value)};
}

template<numeric_arithmetic ToValueT, quotient_quantity_class Q>
[[nodiscard]] constexpr detail::rebind_t<Q, ToValueT>
quantity_cast(Q const& q) noexcept
{
    return detail::rebind_t<Q, ToValueT>{static_cast<ToValueT>(q.value)};
}

template<class Num, class Den>
    requires detail::quotient_operands<Num, Den>
class quotient_quantity final : public detail::quantity_base<detail::value_type_t<Num>>
{
public:
    using numerator_type = Num;
    using denominator_type = Den;

    constexpr quotient_quantity() noexcept = default;

    constexpr explicit quotient_quantity(detail::value_type_t<Num> value) noexcept
        : detail::quantity_base<detail::value_type_t<Num>>(value)
    {}

    template<class Self, class Target>
        requires
            (!std::same_as<Self, Target>) &&
            detail::quotient_convertible_to<Self, Target>
    [[nodiscard]] constexpr
    operator Target(this Self const& self) noexcept
    {
        return units::quantity_cast<Target>(self);
    }
};

// ----------------------------------------------------

// A / B -> A/B
template<detail::quotient_operand A, detail::quotient_operand B>
    requires detail::quotient_constructible<A, B, detail::common_value_t<A, B>>
[[nodiscard]] constexpr detail::make_quotient_t<A, B, detail::common_value_t<A, B>>
operator/(A const& a, B const& b) noexcept
{
    using common = detail::common_value_t<A, B>;
    return detail::make_quotient_t<A, B, common>{static_cast<common>(a.value) / static_cast<common>(b.value)};
}

// s / (A/B) -> B/A
template<numeric_arithmetic U, class Num, class Den>
    requires detail::quotient_constructible<Den, Num, std::common_type_t<U, detail::value_type_t<Num>>>
[[nodiscard]] constexpr detail::make_quotient_t<Den, Num, std::common_type_t<U, detail::value_type_t<Num>>>
operator/(U scalar, quotient_quantity<Num, Den> const& q) noexcept
{
    using common = std::common_type_t<U, detail::value_type_t<Num>>;
    return detail::make_quotient_t<Den, Num, common>{static_cast<common>(scalar) / static_cast<common>(q.value)};
}

// (A/B) * B -> A
template<class Num, class Den, detail::quotient_operand Q>
    requires std::convertible_to<Q, detail::rebind_t<Den, detail::common_value_t<Den, Q>>>
[[nodiscard]] constexpr detail::rebind_t<Num, detail::common_value_t<Num, Q>>
operator*(quotient_quantity<Num, Den> const& a, Q const& b) noexcept
{
    using common = detail::common_value_t<Num, Q>;
    return detail::rebind_t<Num, common>{
        static_cast<common>(a.value) * static_cast<detail::rebind_t<Den, common>>(b).value
    };
}

// B * (A/B) -> A
template<class Num, class Den, detail::quotient_operand Q>
    requires std::convertible_to<Q, detail::rebind_t<Den, detail::common_value_t<Den, Q>>>
[[nodiscard]] constexpr detail::rebind_t<Num, detail::common_value_t<Num, Q>>
operator*(Q const& a, quotient_quantity<Num, Den> const& b) noexcept
{
    return b * a;
}

// A / (A/B) -> B
template<class Num, class Den, detail::quotient_operand Q>
    requires std::convertible_to<Q, detail::rebind_t<Num, detail::common_value_t<Num, Q>>>
[[nodiscard]] constexpr detail::rebind_t<Den, detail::common_value_t<Den, Q>>
operator/(Q const& a, quotient_quantity<Num, Den> const& b) noexcept
{
    using common = detail::common_value_t<Den, Q>;
    return detail::rebind_t<Den, common>{
        static_cast<detail::rebind_t<Num, common>>(a).value / static_cast<common>(b.value)
    };
}

// (A/B) * (B/A) -> scalar
template<class A1, class B1, class B2, class A2>
    requires
        detail::same_kind<A1, A2> &&
        detail::quotient_convertible_to<
            quotient_quantity<B2, A2>,
            detail::make_quotient_t<B1, A1, detail::common_value_t<A1, A2>>
        >
[[nodiscard]] constexpr detail::common_value_t<A1, A2>
operator*(quotient_quantity<A1, B1> const& a, quotient_quantity<B2, A2> const& b) noexcept
{
    using common = detail::common_value_t<A1, A2>;
    return static_cast<common>(a.value) * static_cast<detail::make_quotient_t<B1, A1, common>>(b).value;
}

// (A/B) * (B/C) -> A/C
template<class A, class B1, class B2, class C>
    requires
        detail::quotient_constructible<A, C, detail::common_value_t<A, C>> &&
        detail::quotient_convertible_to<
            quotient_quantity<B2, C>,
            detail::make_quotient_t<B1, C, detail::common_value_t<A, C>>
        >
[[nodiscard]] constexpr detail::make_quotient_t<A, C, detail::common_value_t<A, C>>
operator*(quotient_quantity<A, B1> const& a, quotient_quantity<B2, C> const& b) noexcept
{
    using common = detail::common_value_t<A, C>;
    return detail::make_quotient_t<A, C, common>{
        static_cast<common>(a.value) * static_cast<detail::make_quotient_t<B1, C, common>>(b).value
    };
}

// (B/C) * (A/B) -> A/C
template<class B1, class C, class A, class B2>
    requires
        detail::quotient_constructible<A, C, detail::common_value_t<A, C>> &&
        detail::quotient_convertible_to<
            quotient_quantity<B1, C>,
            detail::make_quotient_t<B2, C, detail::common_value_t<A, C>>
        >
[[nodiscard]] constexpr detail::make_quotient_t<A, C, detail::common_value_t<A, C>>
operator*(quotient_quantity<B1, C> const& a, quotient_quantity<A, B2> const& b) noexcept
{
    return b * a;
}

// (A/C) / (B/C) -> A/B
template<class A, class C1, class B, class C2>
    requires
        detail::quotient_constructible<A, B, detail::common_value_t<A, B>> &&
        detail::quotient_convertible_to<
            quotient_quantity<B, C2>,
            detail::make_quotient_t<B, C1, detail::common_value_t<A, B>>
        >
[[nodiscard]] constexpr detail::make_quotient_t<A, B, detail::common_value_t<A, B>>
operator/(quotient_quantity<A, C1> const& a, quotient_quantity<B, C2> const& b) noexcept
{
    using common = detail::common_value_t<A, B>;
    return detail::make_quotient_t<A, B, common>{
        static_cast<common>(a.value) / static_cast<detail::make_quotient_t<B, C1, common>>(b).value
    };
}

// (A/B) / (A/C) -> C/B
template<class A1, class B, class A2, class C>
    requires
        detail::quotient_constructible<C, B, detail::common_value_t<B, C>> &&
        detail::quotient_convertible_to<
            quotient_quantity<A2, C>,
            detail::make_quotient_t<A1, C, detail::common_value_t<B, C>>
        >
[[nodiscard]] constexpr detail::make_quotient_t<C, B, detail::common_value_t<B, C>>
operator/(quotient_quantity<A1, B> const& a, quotient_quantity<A2, C> const& b) noexcept
{
    using common = detail::common_value_t<B, C>;
    return detail::make_quotient_t<C, B, common>{
        static_cast<common>(a.value) / static_cast<detail::make_quotient_t<A1, C, common>>(b).value
    };
}

// ----------------------------------------------------

template<class Num, class Den, class CharT>
    requires has_unit_symbol<Num, CharT> && has_unit_symbol<Den, CharT>
struct unit_format_traits<quotient_quantity<Num, Den>, CharT>
{
    static constexpr auto base_symbol = [] {
        basic_fixed_string<CharT, unit_symbol_v<Num, CharT>.size() + 1 + unit_symbol_v<Den, CharT>.size()> symbol;
        auto out = std::ranges::copy(unit_symbol_v<Num, CharT>, symbol.begin()).out;
        *out++ = CharT('/');
        std::ranges::copy(unit_symbol_v<Den, CharT>, out);
        return symbol;
    }();
};

} // iris::units

template<class Num1, class Den1, class Num2, class Den2>
    requires
        (!std::same_as<
            iris::units::quotient_quantity<Num1, Den1>,
            iris::units::quotient_quantity<Num2, Den2>
        >) &&
        iris::units::detail::quotient_convertible_to<
            iris::units::quotient_quantity<Num1, Den1>,
            iris::units::quotient_quantity<std::common_type_t<Num1, Num2>, std::common_type_t<Den1, Den2>>
        > &&
        iris::units::detail::quotient_convertible_to<
            iris::units::quotient_quantity<Num2, Den2>,
            iris::units::quotient_quantity<std::common_type_t<Num1, Num2>, std::common_type_t<Den1, Den2>>
        >
struct std::common_type<
    iris::units::quotient_quantity<Num1, Den1>,
    iris::units::quotient_quantity<Num2, Den2>
>
{
    using type = iris::units::quotient_quantity<
        std::common_type_t<Num1, Num2>,
        std::common_type_t<Den1, Den2>
    >;
};

#endif
