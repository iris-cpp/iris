#ifndef IRIS_ZZ_UNITS_TRAITS_HPP
#define IRIS_ZZ_UNITS_TRAITS_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

// Don't include <iris/units/concepts.hpp>; dependency ordering is important

#include <iris/type_traits.hpp>
#include <iris/type_list.hpp>

#include <type_traits>
#include <concepts>
#include <ratio>

namespace iris::units {

template<class... Ts>
concept mixed_signedness =
    (std::signed_integral<Ts> || ...) &&
    (std::unsigned_integral<Ts> || ...);

template<class... Ts>
concept compatible_value_type =
    requires {
        typename symmetric_common_type_t<Ts...>;
    };

template<class Derived>
struct unit_traits
{};

template<class Derived>
inline constexpr bool enable_unit = false;

#define IRIS_UNITS_ENABLE(ns, class_name) \
    template<class... Params> \
    inline constexpr bool ::iris::units::enable_unit<ns::class_name<Params...>> = true;

namespace detail {

template<class Derived>
using value_type_t = unit_traits<std::remove_cvref_t<Derived>>::value_type;

template<class Derived, class U>
using base_rebind_t = unit_traits<std::remove_cvref_t<Derived>>::template base_rebind<U>;

template<class Derived, class U>
using rebind_t = unit_traits<std::remove_cvref_t<Derived>>::template rebind<U>;

template<class Derived>
concept unit_class_impl =
    enable_unit<Derived> &&
    requires {
        typename value_type_t<Derived>;
        typename base_rebind_t<Derived, value_type_t<Derived>>;
        typename rebind_t<Derived, value_type_t<Derived>>;
    } &&
    std::same_as<
        Derived,
        rebind_t<Derived, value_type_t<Derived>>
    > &&
    std::derived_from<
        Derived,
        base_rebind_t<Derived, value_type_t<Derived>>
    > &&
    // Exclude the case when `Derived` is not actually a derived class, i.e. it is the base class
    !std::same_as<
        Derived,
        base_rebind_t<Derived, value_type_t<Derived>>
    >;

template<class Derived, template<class...> class UnitTT>
concept unit_class_of_impl =
    unit_class_impl<Derived> &&
    std::same_as<
        base_rebind_t<Derived, value_type_t<Derived>>,
        UnitTT<value_type_t<Derived>>
    >;

template<class DerivedA, class DerivedB>
concept same_unit_class_impl =
    unit_class_impl<DerivedA> &&
    unit_class_impl<DerivedB> &&
    std::same_as<
        rebind_t<DerivedA, value_type_t<DerivedB>>,
        DerivedB
    > &&
    std::same_as<
        rebind_t<DerivedB, value_type_t<DerivedA>>,
        DerivedA
    >;

template<class Q>
struct unit_ratio
{
    using type = std::ratio<1>;
};
template<class Q>
using unit_ratio_t = unit_ratio<Q>::type;

template<class Q>
    requires requires { typename unit_traits<std::remove_cvref_t<Q>>::ratio_type; }
struct unit_ratio<Q>
{
    using type = unit_traits<std::remove_cvref_t<Q>>::ratio_type;
};

template<class T, class U>
struct sign_preserving_common_type : std::common_type<T, U> {};
template<class T, class U>
using sign_preserving_common_type_t = sign_preserving_common_type<T, U>::type;

// `std::common_type_t` of small unsigned integers is `int` due to the integral promotion
template<std::unsigned_integral T, std::unsigned_integral U>
struct sign_preserving_common_type<T, U> : std::make_unsigned<std::common_type_t<T, U>> {};

template<class From, class To>
concept implicitly_convertible_value =
    std::floating_point<To> ||
    (std::integral<From> && std::integral<To> && !mixed_signedness<From, To>);

} // detail

// `Derived = DerivedTT<T, ...>` is a unit class, i.e., a class
// derived from some arbitrary base unit class `BaseTT<T>`.
template<class Derived>
concept unit_class = detail::unit_class_impl<std::remove_cvref_t<Derived>>;

// `Derived = DerivedTT<T, ...>` is a unit class derived from `UnitTT<T>`.
template<class Derived, template<class...> class UnitTT>
concept unit_class_of = detail::unit_class_of_impl<std::remove_cvref_t<Derived>, UnitTT>;

// `DerivedA` and `DerivedB` are specializations of the same unit class template
// (`DerivedTT<T, ...>` and `DerivedTT<U, ...>`), and their value types `T` and `U`
// are compatible.
template<class DerivedA, class DerivedB>
concept unit_family_with =
    detail::same_unit_class_impl<std::remove_cvref_t<DerivedA>, std::remove_cvref_t<DerivedB>> &&
    compatible_value_type<detail::value_type_t<DerivedA>, detail::value_type_t<DerivedB>>;

// All of `Units...` are specializations of the same unit class template, and
// their value types are pairwise compatible with that of the first type in `Units...`.
template<class... Units>
concept unit_family =
    sizeof...(Units) > 0 &&
    (unit_class<Units> && ...) &&
    (unit_family_with<IRIS_PACK_INDEXING(0, Units...), Units> && ...);

// `unit_family<Units...>` whose base unit class is `UnitTT`.
template<template<class...> class UnitTT, class... Units>
concept unit_family_of =
    unit_family<Units...> &&
    unit_class_of<IRIS_PACK_INDEXING(0, Units...), UnitTT>;

} // iris::units

// Specializations of the same unit class template share a common type whose value
// type is the common type of theirs
template<
    template<class...> class DerivedTT,
    class T, class U, class... Rest
>
    requires
        iris::units::unit_family_with<DerivedTT<T, Rest...>, DerivedTT<U, Rest...>> &&
        (!iris::units::mixed_signedness<T, U>)
struct std::common_type<DerivedTT<T, Rest...>, DerivedTT<U, Rest...>>
{
    using type = DerivedTT<iris::units::detail::sign_preserving_common_type_t<T, U>, Rest...>;
};

// A base unit and a derived unit have no common type
template<template<class...> class DerivedTT, class T, class... Rest>
    requires iris::units::unit_class<DerivedTT<T, Rest...>>
struct std::common_type<
    DerivedTT<T, Rest...>,
    iris::units::detail::base_rebind_t<
        DerivedTT<T, Rest...>,
        iris::units::detail::value_type_t<DerivedTT<T, Rest...>>
    >
>
{
    // No `::type`
};

// A base unit and a derived unit have no common type
template<template<class...> class DerivedTT, class T, class... Rest>
    requires iris::units::unit_class<DerivedTT<T, Rest...>>
struct std::common_type<
    iris::units::detail::base_rebind_t<
        DerivedTT<T, Rest...>,
        iris::units::detail::value_type_t<DerivedTT<T, Rest...>>
    >,
    DerivedTT<T, Rest...>
>
{
    // No `::type`
};

// -------------------------------------------------------------------------

namespace iris::units {

template<class First, class... Rest>
    requires unit_family<First, Rest...>
using common_unit_t = std::common_type_t<First, Rest...>;

template<class First, class... Rest>
using common_value_type_t = detail::value_type_t<common_unit_t<First, Rest...>>;

} // iris::units

// -------------------------------------------------------------------------

namespace iris::units::detail {

// Tag for constructors whose invariants are guaranteed by the caller; the runtime
// check is replaced by `assert`
struct invariants_always_satisfied_t { constexpr explicit invariants_always_satisfied_t() = default; };
inline constexpr invariants_always_satisfied_t invariants_always_satisfied{};

} // iris::units::detail

// -------------------------------------------------------------------------

namespace iris::units {

// `Q` is a free module of rank one over its value type, whose basis is the unit `Q{1}`
template<class Q>
concept rank_one_free_module =
    unit_class<Q> &&
    numeric_arithmetic<detail::value_type_t<Q>> &&
    std::constructible_from<Q, detail::value_type_t<Q>> &&
    requires(Q const& q) {
        static_cast<detail::value_type_t<Q>>(q);
    };

} // iris::units

#endif
