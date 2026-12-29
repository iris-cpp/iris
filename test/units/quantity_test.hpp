#ifndef IRIS_ZZ_TEST_UNITS_QUANTITY_TEST_HPP
#define IRIS_ZZ_TEST_UNITS_QUANTITY_TEST_HPP

// SPDX-License-Identifier: MIT

#include "iris_test.hpp"

#include <iris/units/concepts.hpp>
#include <iris/units/min_pref_max.hpp>
#include <iris/units/quantity.hpp>
#include <iris/requirements.hpp>

#include <concepts>
#include <type_traits>

template<class A>
concept has_unary_plus = requires(A a) { +a; };

template<class A>
concept has_unary_minus = requires(A a) { -a; };

template<class A, class B>
concept has_plus = requires(A a, B b) { a + b; };

template<class A, class B>
concept has_minus = requires(A a, B b) { a - b; };

template<class A, class B>
concept has_multiply = requires(A a, B b) { a * b; };

template<class A, class B>
concept has_divide = requires(A a, B b) { a / b; };

template<class A, class B>
concept has_modulo = requires(A a, B b) { a % b; };

template<class A, class B>
concept has_plus_assign = requires(A& a, B b) { a += b; };

template<class A, class B>
concept has_minus_assign = requires(A& a, B b) { a -= b; };

template<class A, class B>
concept has_multiply_assign = requires(A& a, B b) { a *= b; };

template<class A, class B>
concept has_divide_assign = requires(A& a, B b) { a /= b; };

template<class A, class B>
concept has_modulo_assign = requires(A& a, B b) { a %= b; };

template<class A, class B>
concept has_equal = requires(A const& a, B const& b) { { a == b } -> iris::req::boolean_testable; };

template<class A, class B>
concept has_less = requires(A const& a, B const& b) { { a < b } -> iris::req::boolean_testable; };

template<class A>
concept has_increment = requires(A& a) { ++a; a++; --a; a--; };

template<class A, class B>
concept has_common_type = requires { typename std::common_type<A, B>::type; };

template<class A, class B>
concept has_min = requires(A const& a, B const& b) { iris::units::min(a, b); };

template<class A, class B>
concept has_max = requires(A const& a, B const& b) { iris::units::max(a, b); };

template<class Q, class Lo, class Hi>
concept has_clamp = requires(Q const& q, Lo const& lo, Hi const& hi) { iris::units::clamp(q, lo, hi); };

template<class A, class B, class C, class Comp>
concept has_clamp_comp = requires(A const& a, B const& b, C const& c, Comp comp) { iris::units::clamp(a, b, c, comp); };

template<class A, class B>
concept has_midpoint = requires(A a, B b) { iris::units::midpoint(a, b); };

template<class A, class B, class T>
concept has_lerp = requires(A a, B b, T t) { iris::units::lerp(a, b, t); };

template<class To, class Q>
concept has_quantity_cast = requires(Q const& q) { iris::units::quantity_cast<To>(q); };

template<std::integral T>
struct Count final : iris::units::quantity<T>
{
    using iris::units::quantity<T>::quantity;
};
IRIS_UNITS_QUANTITY(, Count);

template<iris::units::ordered_linear T>
struct MinPrefMax final : iris::units::min_pref_max<T>
{
    using iris::units::min_pref_max<T>::min_pref_max;
};
IRIS_UNITS_MIN_PREF_MAX(, MinPrefMax);

#endif
