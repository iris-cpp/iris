#ifndef IRIS_ZZ_UNITS_QUANTITY_HPP
#define IRIS_ZZ_UNITS_QUANTITY_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/units/detail/quantity_base.hpp> // IWYU pragma: export
#include <iris/units/traits.hpp>

#include <iris/pp/namespace.hpp>

#include <iris/type_traits.hpp>

#include <concepts>

namespace iris::units {

template<class T>
class quantity;

template<template<class...> class DerivedTT, numeric_arithmetic T, class... Rest>
    requires
        enable_unit<DerivedTT<T, Rest...>> &&
        requires { sizeof(DerivedTT<T, Rest...>); } &&
        std::derived_from<DerivedTT<T, Rest...>, quantity<T>> &&
        (!std::same_as<DerivedTT<T, Rest...>, quantity<T>>)
struct unit_traits<DerivedTT<T, Rest...>>
{
    using value_type = T;

    template<class U>
    using base_rebind = quantity<U>;

    template<class U>
    using rebind = DerivedTT<U, Rest...>;
};

template<class Q>
concept quantity_class = unit_class_of<Q, quantity>;

template<class... Qs>
concept quantity_family = unit_family_of<quantity, Qs...>;

// -------------------------------------------------

template<class To, quantity_class Q>
    requires std::same_as<std::remove_cvref_t<To>, To> && quantity_family<To, Q>
[[nodiscard]] constexpr To quantity_cast(Q const& q) noexcept;

// Base class for defining a strongly-typed "quantity" class.
//
// The derived class must be a class template whose first parameter is the
// representation type (`T`), and must derive publicly from `quantity<T>`.
//
// Marking the derived class `final` is strongly advised, since deriving from
// a derived quantity usually has no meaning in this model.
//
// Derived classes should provide the following definitions:
//
// 1. `using iris::units::quantity<T>::quantity;`
// 2. `IRIS_UNITS_QUANTITY(ns, class_name);`
template<class T>
class quantity
    // Workaround for MSVC's incorrect resolution of inherited deduction guides
    : public std::type_identity_t<detail::quantity_base<T>>
{
public:
    constexpr quantity() noexcept = default;

protected:
    // Using `quantity<T>` without deriving is prohibited as a "quantity" without
    // target domain is meaningless
    constexpr ~quantity() noexcept = default;

public:
    // We need to resurrect defaulted special members since we declare destructor
    constexpr quantity(quantity const&) noexcept = default;
    constexpr quantity(quantity&&) noexcept = default;
    constexpr quantity& operator=(quantity const&) noexcept = default;
    constexpr quantity& operator=(quantity&&) noexcept = default;

    // ----------------------------------------------------

    using detail::quantity_base<T>::quantity_base;

    template<class Self, class Target>
        requires
            (!std::same_as<Self, Target>) &&
            quantity_family<Self, Target> &&
            (std::floating_point<detail::value_type_t<Target>> || std::integral<T>)
    [[nodiscard]] constexpr
    operator Target(this Self const& self) noexcept
    {
        return units::quantity_cast<Target>(self);
    }
};

template<class To, quantity_class Q>
    requires std::same_as<std::remove_cvref_t<To>, To> && quantity_family<To, Q>
[[nodiscard]] constexpr To
quantity_cast(Q const& q) noexcept
{
    return To{static_cast<detail::value_type_t<To>>(q.value)};
}

template<numeric_arithmetic ToValueT, quantity_class Q>
[[nodiscard]] constexpr detail::rebind_t<Q, ToValueT>
quantity_cast(Q const& q) noexcept
{
    return detail::rebind_t<Q, ToValueT>{static_cast<ToValueT>(q.value)};
}

// Declares the deduction guide for a quantity family, so that `DerivedClass{value}`
// deduces `DerivedClass<decltype(value)>`
#define IRIS_UNITS_QUANTITY(ns, class_name, ...) \
    IRIS_PP_NAMESPACE_BEGIN(ns) \
    template<::iris::numeric_arithmetic T> \
    class_name(T) -> class_name<T __VA_OPT__(,) __VA_ARGS__>; \
    IRIS_PP_NAMESPACE_END(ns) \
    IRIS_UNITS_ENABLE(ns, class_name)

} // iris::units

#endif
