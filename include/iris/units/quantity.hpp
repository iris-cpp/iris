#ifndef IRIS_ZZ_UNITS_QUANTITY_HPP
#define IRIS_ZZ_UNITS_QUANTITY_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/units/detail/quantity_base.hpp> // IWYU pragma: export
#include <iris/units/traits.hpp>

#include <iris/type_traits.hpp>

#include <concepts>

namespace iris::units {

template<class T>
class quantity;

template<template<class...> class DerivedTT, numeric_arithmetic T, class... Rest>
    requires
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

// Declares the deduction guide for a quantity family, so that `DerivedClass{value}`
// deduces `DerivedClass<decltype(value)>`.
// Not required on compilers that implement <http://wg21.link/P2582>.
#define IRIS_QUANTITY_DEDUCTION_GUIDE(class_name, ...) \
    template<::iris::numeric_arithmetic T> \
    class_name(T) -> class_name<T __VA_OPT__(,) __VA_ARGS__>

// Base class for defining a strongly-typed "quantity" class.
//
// The derived class must be a class template whose first parameter is the
// representation type (`T`), and must derive publicly from `quantity<T>`.
//
// Marking the derived class `final` is strongly advised, since deriving from
// a derived quantity has no meaning in this model.
//
// For practical ergonomics, the derived class should provide the following:
//
// 1. `using iris::units::quantity<T>::quantity;`
//    Required. Without it, the class has no usable constructor and the
//    operators fail to instantiate.
//
// 2. `IRIS_QUANTITY_DEDUCTION_GUIDE(class_name);`
//    Enables construction with the syntax `DerivedClass{value}`.
//    Not required on compilers that implement <http://wg21.link/P2582>.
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
        requires (!std::same_as<Self, Target>) && quantity_family<Self, Target>
    [[nodiscard]] constexpr
    explicit(!dominant_unit<Target, Self>)
    operator Target(this Self const& self) noexcept
    {
        return Target{static_cast<detail::value_type_t<Target>>(self.value)};
    }
};

} // iris::units

#endif
