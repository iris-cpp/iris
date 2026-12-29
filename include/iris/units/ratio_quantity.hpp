#ifndef IRIS_ZZ_UNITS_RATIO_QUANTITY_HPP
#define IRIS_ZZ_UNITS_RATIO_QUANTITY_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/units/detail/quantity_base.hpp> // IWYU pragma: export
#include <iris/units/traits.hpp>

#include <iris/pp/namespace.hpp>

#include <iris/ratio.hpp> // IWYU pragma: export
#include <iris/type_traits.hpp>
#include <iris/type_list.hpp>

#include <concepts>
#include <type_traits>

namespace iris::units {

template<class T, class RatioT = std::ratio<1>>
class ratio_quantity;

template<template<class...> class DerivedTT, numeric_arithmetic T, class RatioT, class... Rest>
    requires
        enable_unit<DerivedTT<T, RatioT, Rest...>> &&
        requires { sizeof(DerivedTT<T, RatioT, Rest...>); } &&
        std::derived_from<DerivedTT<T, RatioT, Rest...>, ratio_quantity<T, RatioT>> &&
        (!std::same_as<DerivedTT<T, RatioT, Rest...>, ratio_quantity<T, RatioT>>)
struct unit_traits<DerivedTT<T, RatioT, Rest...>>
{
    using value_type = T;
    using ratio_type = RatioT;

    template<class U>
    using base_rebind = ratio_quantity<U, RatioT>;

    template<class U>
    using rebind = DerivedTT<U, RatioT, Rest...>;

    template<class U, class OtherRatioT>
    using rebind_ratio = DerivedTT<U, OtherRatioT, Rest...>;
};

namespace detail {

template<class Derived>
using ratio_type_t = unit_traits<std::remove_cvref_t<Derived>>::ratio_type;

template<class Derived, class U, class RatioT>
using rebind_ratio_t = unit_traits<std::remove_cvref_t<Derived>>::template rebind_ratio<U, RatioT>;

} // detail

template<class Q>
concept ratio_quantity_class =
    unit_class<Q> &&
    requires {
        typename detail::ratio_type_t<Q>;
    } &&
    std::same_as<
        detail::base_rebind_t<Q, detail::value_type_t<Q>>,
        ratio_quantity<detail::value_type_t<Q>, detail::ratio_type_t<Q>>
    >;

template<class A, class B>
concept ratio_quantity_family_with =
    ratio_quantity_class<A> &&
    ratio_quantity_class<B> &&
    std::same_as<
        detail::rebind_ratio_t<A, detail::value_type_t<B>, detail::ratio_type_t<B>>,
        std::remove_cvref_t<B>
    > &&
    std::same_as<
        detail::rebind_ratio_t<B, detail::value_type_t<A>, detail::ratio_type_t<A>>,
        std::remove_cvref_t<A>
    > &&
    compatible_value_type<detail::value_type_t<A>, detail::value_type_t<B>>;

template<class... Qs>
concept ratio_quantity_family =
    sizeof...(Qs) > 0 &&
    (ratio_quantity_class<Qs> && ...) &&
    (ratio_quantity_family_with<IRIS_PACK_INDEXING(0, Qs...), Qs> && ...);

namespace detail {

template<class From, class To>
concept non_truncating_conversion =
    non_truncating_ratio_conversion<value_type_t<From>, ratio_type_t<From>, value_type_t<To>, ratio_type_t<To>>;

} // detail

} // iris::units

template<
    template<class...> class DerivedTT,
    class T, class RatioT, class U, class RatioU, class... Rest
>
    requires
        iris::units::ratio_quantity_family<DerivedTT<T, RatioT, Rest...>, DerivedTT<U, RatioU, Rest...>> &&
        (!std::same_as<RatioT, RatioU>) &&
        iris::ratio_divisible_by<RatioT, RatioU> &&
        requires { typename iris::common_ratio_t<RatioT, RatioU>; }
struct std::common_type<DerivedTT<T, RatioT, Rest...>, DerivedTT<U, RatioU, Rest...>>
{
    using type = DerivedTT<
        std::common_type_t<T, U>,
        iris::common_ratio_t<RatioT, RatioU>,
        Rest...
    >;
};

namespace iris::units {

// Base class for defining a strongly-typed "quantity" class which has a ratio to
// the base unit, e.g., `meter<T, std::kilo>` for kilometers.
//
// The derived class must be a class template whose first and second parameters are
// the representation type (`T`) and the ratio (`RatioT`), and must derive publicly
// from `ratio_quantity<T, RatioT>`.
//
// Marking the derived class `final` is strongly advised, since deriving from
// a derived quantity usually has no meaning in this model.
//
// Derived classes should provide the following definitions:
//
// 1. `using iris::units::ratio_quantity<T, RatioT>::ratio_quantity;`
// 2. `IRIS_UNITS_RATIO_QUANTITY(ns, class_name);`
template<class T, class RatioT>
class ratio_quantity
    // Workaround for MSVC's incorrect resolution of inherited deduction guides
    : public std::type_identity_t<detail::quantity_base<T>>
{
    static_assert(std::ratio_greater_v<RatioT, std::ratio<0>>);

public:
    using ratio_type = RatioT;

    constexpr ratio_quantity() noexcept = default;

protected:
    // Using `ratio_quantity<T, RatioT>` without deriving is prohibited as a "quantity"
    // without target domain is meaningless
    constexpr ~ratio_quantity() noexcept = default;

public:
    // We need to resurrect defaulted special members since we declare destructor
    constexpr ratio_quantity(ratio_quantity const&) noexcept = default;
    constexpr ratio_quantity(ratio_quantity&&) noexcept = default;
    constexpr ratio_quantity& operator=(ratio_quantity const&) noexcept = default;
    constexpr ratio_quantity& operator=(ratio_quantity&&) noexcept = default;

    // ----------------------------------------------------

    using detail::quantity_base<T>::quantity_base;

    template<class Self, class Target>
        requires
            (!std::same_as<Self, Target>) &&
            ratio_quantity_family<Self, Target> &&
            detail::non_truncating_conversion<Self, Target>
    [[nodiscard]] constexpr
    operator Target(this Self const& self) noexcept;
};

template<class To, ratio_quantity_class Q>
    requires
        std::same_as<std::remove_cvref_t<To>, To> &&
        ratio_quantity_family<To, Q> &&
        ratio_divisible_by<detail::ratio_type_t<Q>, detail::ratio_type_t<To>>
[[nodiscard]] constexpr To
quantity_cast(Q const& q) noexcept
{
    using factor = std::ratio_divide<detail::ratio_type_t<Q>, detail::ratio_type_t<To>>;
    return To{iris::multiply_by_ratio<detail::value_type_t<To>, factor>(q.value)};
}

template<numeric_arithmetic ToValueT, positive_ratio ToRatioT, ratio_quantity_class Q>
    requires ratio_divisible_by<detail::ratio_type_t<Q>, ToRatioT>
[[nodiscard]] constexpr detail::rebind_ratio_t<Q, ToValueT, ToRatioT>
quantity_cast(Q const& q) noexcept
{
    using factor = std::ratio_divide<detail::ratio_type_t<Q>, ToRatioT>;
    return detail::rebind_ratio_t<Q, ToValueT, ToRatioT>{iris::multiply_by_ratio<ToValueT, factor>(q.value)};
}

template<numeric_arithmetic ToValueT, ratio_quantity_class Q>
[[nodiscard]] constexpr detail::rebind_t<Q, ToValueT>
quantity_cast(Q const& q) noexcept
{
    return detail::rebind_t<Q, ToValueT>{static_cast<ToValueT>(q.value)};
}

template<class T, class RatioT>
template<class Self, class Target>
    requires
        (!std::same_as<Self, Target>) &&
        ratio_quantity_family<Self, Target> &&
        detail::non_truncating_conversion<Self, Target>
constexpr ratio_quantity<T, RatioT>::operator Target(this Self const& self) noexcept
{
    return units::quantity_cast<Target>(self);
}

// Enables a ratio_quantity family, and declares its deduction guide so that
// `DerivedClass{value}` deduces `DerivedClass<decltype(value), std::ratio<1>>`.
#define IRIS_UNITS_RATIO_QUANTITY(ns, class_name, ...) \
    IRIS_PP_NAMESPACE_BEGIN(ns) \
    template<::iris::numeric_arithmetic T> \
    class_name(T) -> class_name<T, ::std::ratio<1> __VA_OPT__(,) __VA_ARGS__>; \
    IRIS_PP_NAMESPACE_END(ns) \
    IRIS_UNITS_ENABLE(ns, class_name)

} // iris::units

#endif
