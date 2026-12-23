// SPDX-License-Identifier: MIT

#include "iris_rvariant_test.hpp"

#include <iris/rvariant.hpp>
#include <iris/type_list.hpp>

#include <concepts>
#include <string_view>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

#include <cstddef>

namespace unit_test {

namespace {

template<std::size_t I>
struct Index
{
    constexpr ~Index() noexcept  // NOLINT(modernize-use-equals-default)
    {
        // non-trivial
    }

    static constexpr std::size_t index = I;
    int value = I * 2;
};

template<std::size_t I>
struct TrivialIndex
{
    static constexpr std::size_t index = I;
};

template<template<std::size_t> class Alternative, class Seq>
struct many_V_impl;

template<template<std::size_t> class Alternative, std::size_t... Is>
struct many_V_impl<Alternative, std::index_sequence<Is...>>
{
    using type = iris::rvariant<Alternative<Is>...>;
};

template<std::size_t Size>
using many_V_t = many_V_impl<Index, std::make_index_sequence<Size>>::type;

template<std::size_t Size>
using never_valueless_V_t = many_V_impl<TrivialIndex, std::make_index_sequence<Size>>::type;

} // anonymous

TEST_CASE("get: many alternatives")
{
    {
        using V = many_V_t<1>;
        constexpr V v(std::in_place_index<0>);
        STATIC_CHECK(iris::get<0>(v).value == 0 * 2);
    }

    {
        using V = many_V_t<33>;
        STATIC_CHECK(iris::get< 0>(V(std::in_place_index< 0>)).value ==  0 * 2);
        STATIC_CHECK(iris::get< 1>(V(std::in_place_index< 1>)).value ==  1 * 2);
        STATIC_CHECK(iris::get< 2>(V(std::in_place_index< 2>)).value ==  2 * 2);
        STATIC_CHECK(iris::get< 3>(V(std::in_place_index< 3>)).value ==  3 * 2);
        STATIC_CHECK(iris::get< 4>(V(std::in_place_index< 4>)).value ==  4 * 2);
        STATIC_CHECK(iris::get< 5>(V(std::in_place_index< 5>)).value ==  5 * 2);
        STATIC_CHECK(iris::get< 6>(V(std::in_place_index< 6>)).value ==  6 * 2);
        STATIC_CHECK(iris::get< 7>(V(std::in_place_index< 7>)).value ==  7 * 2);
        STATIC_CHECK(iris::get< 8>(V(std::in_place_index< 8>)).value ==  8 * 2);
        STATIC_CHECK(iris::get< 9>(V(std::in_place_index< 9>)).value ==  9 * 2);

        STATIC_CHECK(iris::get<10>(V(std::in_place_index<10>)).value == 10 * 2);
        STATIC_CHECK(iris::get<11>(V(std::in_place_index<11>)).value == 11 * 2);
        STATIC_CHECK(iris::get<12>(V(std::in_place_index<12>)).value == 12 * 2);
        STATIC_CHECK(iris::get<13>(V(std::in_place_index<13>)).value == 13 * 2);
        STATIC_CHECK(iris::get<14>(V(std::in_place_index<14>)).value == 14 * 2);
        STATIC_CHECK(iris::get<15>(V(std::in_place_index<15>)).value == 15 * 2);
        STATIC_CHECK(iris::get<16>(V(std::in_place_index<16>)).value == 16 * 2);
        STATIC_CHECK(iris::get<17>(V(std::in_place_index<17>)).value == 17 * 2);
        STATIC_CHECK(iris::get<18>(V(std::in_place_index<18>)).value == 18 * 2);
        STATIC_CHECK(iris::get<19>(V(std::in_place_index<19>)).value == 19 * 2);

        STATIC_CHECK(iris::get<20>(V(std::in_place_index<20>)).value == 20 * 2);
        STATIC_CHECK(iris::get<21>(V(std::in_place_index<21>)).value == 21 * 2);
        STATIC_CHECK(iris::get<22>(V(std::in_place_index<22>)).value == 22 * 2);
        STATIC_CHECK(iris::get<23>(V(std::in_place_index<23>)).value == 23 * 2);
        STATIC_CHECK(iris::get<24>(V(std::in_place_index<24>)).value == 24 * 2);
        STATIC_CHECK(iris::get<25>(V(std::in_place_index<25>)).value == 25 * 2);
        STATIC_CHECK(iris::get<26>(V(std::in_place_index<26>)).value == 26 * 2);
        STATIC_CHECK(iris::get<27>(V(std::in_place_index<27>)).value == 27 * 2);
        STATIC_CHECK(iris::get<28>(V(std::in_place_index<28>)).value == 28 * 2);
        STATIC_CHECK(iris::get<29>(V(std::in_place_index<29>)).value == 29 * 2);

        STATIC_CHECK(iris::get<30>(V(std::in_place_index<30>)).value == 30 * 2);
        STATIC_CHECK(iris::get<31>(V(std::in_place_index<31>)).value == 31 * 2);
        STATIC_CHECK(iris::get<32>(V(std::in_place_index<32>)).value == 32 * 2);
    }
    {
        using V = many_V_t<66>;

        STATIC_CHECK(iris::get<62>(V(std::in_place_index<62>)).value == 62 * 2);
        STATIC_CHECK(iris::get<63>(V(std::in_place_index<63>)).value == 63 * 2);
        STATIC_CHECK(iris::get<64>(V(std::in_place_index<64>)).value == 64 * 2);
        STATIC_CHECK(iris::get<65>(V(std::in_place_index<65>)).value == 65 * 2);
    }
}

// Required for suppressing std::move(const&)
// NOLINTBEGIN(performance-move-const-arg)
TEST_CASE("get")
{
    STATIC_CHECK(std::is_same_v<decltype(iris::get<0>(std::declval<iris::rvariant<int>&>())), int&>);
    STATIC_CHECK(std::is_same_v<decltype(iris::get<0>(std::declval<iris::rvariant<int> const&>())), int const&>);
    STATIC_CHECK(std::is_same_v<decltype(iris::get<0>(std::declval<iris::rvariant<int>>())), int&&>);
    STATIC_CHECK(std::is_same_v<decltype(iris::get<0>(std::declval<iris::rvariant<int> const>())), int const&&>);

    {
        iris::rvariant<int, float> var = 42;
        REQUIRE(iris::get<0>(std::as_const(var)) == 42);
        REQUIRE(iris::get<0>(var) == 42);
        REQUIRE(iris::get<0>(std::move(std::as_const(var))) == 42);
        REQUIRE(iris::get<0>(std::move(var)) == 42);
        REQUIRE_THROWS(iris::get<1>(var));
    }
    {
        iris::rvariant<int, float> var = 42;
        REQUIRE(iris::get<int>(std::as_const(var)) == 42);
        REQUIRE(iris::get<int>(var) == 42);
        REQUIRE(iris::get<int>(std::move(std::as_const(var))) == 42);
        REQUIRE(iris::get<int>(std::move(var)) == 42);
        REQUIRE_THROWS(iris::get<float>(var));
    }
    {
        iris::rvariant<int, MC_Thrower> valueless = make_valueless<int>();
        REQUIRE_THROWS(iris::get<int>(valueless));
        REQUIRE_THROWS(iris::get<MC_Thrower>(valueless));
    }
}

TEST_CASE("get", "[wrapper]")
{
    {
        iris::rvariant<iris::recursive_wrapper<int>, float> var = 42;
        REQUIRE(iris::get<0>(std::as_const(var)) == 42);
        REQUIRE(iris::get<0>(var) == 42);
        REQUIRE(iris::get<0>(std::move(std::as_const(var))) == 42);
        REQUIRE(iris::get<0>(std::move(var)) == 42);
    }
    {
        iris::rvariant<iris::recursive_wrapper<int>, float> var = 42;
        REQUIRE(iris::get<int>(std::as_const(var)) == 42);
        REQUIRE(iris::get<int>(var) == 42);
        REQUIRE(iris::get<int>(std::move(std::as_const(var))) == 42);
        REQUIRE(iris::get<int>(std::move(var)) == 42);
    }
}

TEST_CASE("unsafe_get")
{
    STATIC_CHECK(std::is_same_v<decltype(iris::unsafe_get<0>(std::declval<iris::rvariant<int>&>())), int&>);
    STATIC_CHECK(std::is_same_v<decltype(iris::unsafe_get<0>(std::declval<iris::rvariant<int> const&>())), int const&>);
    STATIC_CHECK(std::is_same_v<decltype(iris::unsafe_get<0>(std::declval<iris::rvariant<int>>())), int&&>);
    STATIC_CHECK(std::is_same_v<decltype(iris::unsafe_get<0>(std::declval<iris::rvariant<int> const>())), int const&&>);

    {
        iris::rvariant<int, float> var = 42;
        REQUIRE(iris::unsafe_get<0>(std::as_const(var)) == 42);
        REQUIRE(iris::unsafe_get<0>(var) == 42);
        REQUIRE(iris::unsafe_get<0>(std::move(std::as_const(var))) == 42);
        REQUIRE(iris::unsafe_get<0>(std::move(var)) == 42);
    }
    {
        iris::rvariant<int, float> var = 42;
        REQUIRE(iris::unsafe_get<int>(std::as_const(var)) == 42);
        REQUIRE(iris::unsafe_get<int>(var) == 42);
        REQUIRE(iris::unsafe_get<int>(std::move(std::as_const(var))) == 42);
        REQUIRE(iris::unsafe_get<int>(std::move(var)) == 42);
    }
}

TEST_CASE("unsafe_get", "[wrapper]")
{
    {
        iris::rvariant<iris::recursive_wrapper<int>, float> var = 42;
        REQUIRE(iris::unsafe_get<0>(std::as_const(var)) == 42);
        REQUIRE(iris::unsafe_get<0>(var) == 42);
        REQUIRE(iris::unsafe_get<0>(std::move(std::as_const(var))) == 42);
        REQUIRE(iris::unsafe_get<0>(std::move(var)) == 42);
    }
    {
        iris::rvariant<iris::recursive_wrapper<int>, float> var = 42;
        REQUIRE(iris::unsafe_get<int>(std::as_const(var)) == 42);
        REQUIRE(iris::unsafe_get<int>(var) == 42);
        REQUIRE(iris::unsafe_get<int>(std::move(std::as_const(var))) == 42);
        REQUIRE(iris::unsafe_get<int>(std::move(var)) == 42);
    }
}
// NOLINTEND(performance-move-const-arg)

TEST_CASE("get_if")
{
    {
        iris::rvariant<int, float> var = 42;
        REQUIRE(*iris::get_if<0>(&var) == 42);
        REQUIRE(*iris::get_if<0>(&std::as_const(var)) == 42);
        REQUIRE(iris::get_if<1>(&var) == nullptr);
        REQUIRE(iris::get_if<1>(&std::as_const(var)) == nullptr);
    }
    {
        iris::rvariant<int, float> var = 42;
        REQUIRE(*iris::get_if<int>(&var) == 42);
        REQUIRE(*iris::get_if<int>(&std::as_const(var)) == 42);
        REQUIRE(iris::get_if<float>(&var) == nullptr);
        REQUIRE(iris::get_if<float>(&std::as_const(var)) == nullptr);
    }
    {
        iris::rvariant<int, MC_Thrower> valueless = make_valueless<int>();
        REQUIRE(iris::get_if<0>(&valueless) == nullptr);
        REQUIRE(iris::get_if<1>(&valueless) == nullptr);
        REQUIRE(iris::get_if<int>(&valueless) == nullptr);
        REQUIRE(iris::get_if<MC_Thrower>(&valueless) == nullptr);
    }
}

TEST_CASE("get_if", "[wrapper]")
{
    {
        iris::rvariant<iris::recursive_wrapper<int>, float> var = 42;
        REQUIRE(*iris::get_if<0>(&var) == 42);
        REQUIRE(*iris::get_if<0>(&std::as_const(var)) == 42);
    }
    {
        iris::rvariant<iris::recursive_wrapper<int>, float> var = 42;
        REQUIRE(*iris::get_if<int>(&var) == 42);
        REQUIRE(*iris::get_if<int>(&std::as_const(var)) == 42);
    }
}

namespace {

template<class T>
struct strong
{
    T value;
};

namespace not_a_variant_ADL {

template<class... Ts>
struct DerivedVariant : iris::rvariant<Ts...>
{
    using DerivedVariant::rvariant::rvariant;
};

template<class... Ts>
struct not_a_variant {};

template<class R, class Foo, class... Bar>
    requires (!std::disjunction_v<iris::is_ttp_specialization_of<std::remove_cvref_t<Bar>, DerivedVariant>...>)
constexpr R visit(Foo&&, Bar&&...)
{
    return R{"not_a_variant"};
}

template<class Foo, class... Bar>
    requires (!std::disjunction_v<iris::is_ttp_specialization_of<std::remove_cvref_t<Bar>, DerivedVariant>...>)
constexpr decltype(auto) visit(Foo&&, Bar&&...)
{
    return std::string_view{"not_a_variant"};
}

} // not_a_variant_ADL

namespace SFINAE_context {

using ::iris::visit;
using not_a_variant_ADL::visit;

template<class Visitor, class Variant, class Enabled = void>
struct overload_resolvable : std::false_type {};

template<class Visitor, class Variant>
struct overload_resolvable<
    Visitor,
    Variant,
    std::void_t<decltype(
        visit<std::string_view>(std::declval<Visitor>(), std::declval<Variant>()
    ))>
> : std::true_type {};

} // SFINAE_context_ns

template<class Visitor, class... Variants>
concept visit_accepts = requires { iris::visit(std::declval<Visitor>(), std::declval<Variants>()...); };

} // anonymous

TEST_CASE("visit (Constraints)")
{
    [[maybe_unused]] constexpr auto vis = iris::overloaded{
        [](int const&) -> std::string_view { return "variant"; },
        [](float const&) -> std::string_view { return "variant"; },
    };
    using Visitor = decltype(vis);

    [[maybe_unused]] constexpr auto different_R_vis = iris::overloaded{
        [](int const&) -> std::string_view { return "variant"; },
        [](float const&) -> char const* /* different type */ { return "variant"; },
    };

    STATIC_REQUIRE(std::is_invocable_v<Visitor, int>);
    STATIC_REQUIRE(std::is_invocable_v<Visitor, float>);
    STATIC_REQUIRE(!std::is_invocable_v<Visitor, double>); // ambiguous

    {
        // Asserts the "Constraints:" is implemented correctly
        // https://eel.is/c++draft/variant.visit#2
        STATIC_REQUIRE(requires {
            requires std::same_as<std::true_type, SFINAE_context::overload_resolvable<Visitor, not_a_variant_ADL::not_a_variant<int, float>>::type>;
        });

        using std::visit;
        STATIC_CHECK(visit<std::string_view>(vis, not_a_variant_ADL::not_a_variant<int, float>{}) == "not_a_variant");
        STATIC_CHECK(visit<std::string_view>(vis, std::variant<int, float>{}) == "variant");
    }
    {
        // Asserts the "Constraints:" is implemented correctly
        // https://eel.is/c++draft/variant.visit#2
        STATIC_REQUIRE(requires {
            requires std::same_as<std::true_type, SFINAE_context::overload_resolvable<Visitor, not_a_variant_ADL::not_a_variant<int, float>>::type>;
        });

        using ::iris::visit;
        STATIC_CHECK(visit<std::string_view>(vis, not_a_variant_ADL::not_a_variant<int, float>{}) == "not_a_variant");
        STATIC_CHECK(visit<std::string_view>(vis, iris::rvariant<int, float>{}) == "variant");
        STATIC_CHECK(visit(vis, not_a_variant_ADL::not_a_variant<int, float>{}) == "not_a_variant");
        STATIC_CHECK(visit(vis, iris::rvariant<int, float>{}) == "variant");
        STATIC_CHECK(iris::rvariant<int, float>{}.visit<std::string_view>(vis) == "variant");
        STATIC_CHECK(iris::rvariant<int, float>{}.visit(vis) == "variant");

        // Asserts as-variant is working
        STATIC_CHECK(visit<std::string_view>(vis, not_a_variant_ADL::DerivedVariant<int, float>{42}) == "variant");
        STATIC_CHECK(visit(vis, not_a_variant_ADL::DerivedVariant<int, float>{42}) == "variant");
        STATIC_CHECK(not_a_variant_ADL::DerivedVariant<int, float>{42}.visit<std::string_view>(vis) == "variant");
        STATIC_CHECK(not_a_variant_ADL::DerivedVariant<int, float>{42}.visit(vis) == "variant");
    }
    {
        // Not permitted (hard error); std::string_view -> std::string is not implicitly convertible
        //STATIC_CHECK(std::visit<std::string>(different_R_vis, std::variant<int>{}) == "variant");
        //STATIC_CHECK(iris::visit<std::string>(different_R_vis, iris::rvariant<int>{}) == "variant");
    }
    {
        // Implicit cast from different types shall be permitted as per INVOKE<R>(...)
        STATIC_CHECK(std::visit<std::string_view>(different_R_vis, std::variant<int, float>{}) == "variant");
        STATIC_CHECK(iris::visit<std::string_view>(different_R_vis, iris::rvariant<int, float>{}) == "variant");
    }
    {
        // Case for T0 leading to ill-formed invocation.
        // In such case, a naive call to `std::invoke_result_t` will result in
        // a hard error. We try to avoid that situation, correctly engaging
        // `static_assert` error instead of numerous hard errors.

        // ill-formed (not even a `static_assert` error on MSVC)
        //std::visit<std::string_view>(vis, std::variant<double>{});

        // expected static_assert error
        //iris::visit<std::string_view>(vis, iris::rvariant<double>{});
    }

    // Make sure "no matching overload" is SFINAE-friendly.
    STATIC_CHECK(visit_accepts<Visitor, iris::rvariant<int>>);
    STATIC_CHECK(!visit_accepts<Visitor, iris::rvariant<double>>);
}

TEST_CASE("visit")
{
    using SI = strong<int>;
    using SD = strong<double>;
    using SC = strong<char>;
    using SW = strong<wchar_t>;

    {
        constexpr auto vis = iris::overloaded{
            [](SI const&) { return 0; },
            [](SD const&) { return 1; },
        };
        STATIC_CHECK(std::visit<int>(vis, std::variant<SI, SD>{SI{}}) == 0);
        STATIC_CHECK(std::visit<int>(vis, std::variant<SI, SD>{SD{}}) == 1);

        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<SI, SD>{SI{}}) == 0);
        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<SI, SD>{SD{}}) == 1);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<SI, SD>{SI{}}) == 0);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<SI, SD>{SD{}}) == 1);

        STATIC_CHECK(iris::rvariant<SI, SD>{SI{}}.visit<int>(vis) == 0);
        STATIC_CHECK(iris::rvariant<SI, SD>{SD{}}.visit<int>(vis) == 1);
        STATIC_CHECK(iris::rvariant<SI, SD>{SI{}}.visit(vis) == 0);
        STATIC_CHECK(iris::rvariant<SI, SD>{SD{}}.visit(vis) == 1);
    }
    {
        constexpr auto vis = iris::overloaded{
            [](SI const&, SC const&) { return 0; },
            [](SI const&, SW const&) { return 1; },
            [](SD const&, SC const&) { return 2; },
            [](SD const&, SW const&) { return 3; },
        };
        STATIC_CHECK(std::visit<int>(vis, std::variant<SI, SD>{SI{}}, std::variant<SC, SW>{SC{}}) == 0);
        STATIC_CHECK(std::visit<int>(vis, std::variant<SI, SD>{SI{}}, std::variant<SC, SW>{SW{}}) == 1);
        STATIC_CHECK(std::visit<int>(vis, std::variant<SI, SD>{SD{}}, std::variant<SC, SW>{SC{}}) == 2);
        STATIC_CHECK(std::visit<int>(vis, std::variant<SI, SD>{SD{}}, std::variant<SC, SW>{SW{}}) == 3);

        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<SI, SD>{SI{}}, iris::rvariant<SC, SW>{SC{}}) == 0);
        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<SI, SD>{SI{}}, iris::rvariant<SC, SW>{SW{}}) == 1);
        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<SI, SD>{SD{}}, iris::rvariant<SC, SW>{SC{}}) == 2);
        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<SI, SD>{SD{}}, iris::rvariant<SC, SW>{SW{}}) == 3);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<SI, SD>{SI{}}, iris::rvariant<SC, SW>{SC{}}) == 0);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<SI, SD>{SI{}}, iris::rvariant<SC, SW>{SW{}}) == 1);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<SI, SD>{SD{}}, iris::rvariant<SC, SW>{SC{}}) == 2);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<SI, SD>{SD{}}, iris::rvariant<SC, SW>{SW{}}) == 3);
    }

    {
        iris::rvariant<int, MC_Thrower> valueless = make_valueless<int>();
        auto const vis = [](auto&&) {};
        CHECK_THROWS(iris::visit<void>(vis, valueless));
        CHECK_THROWS(iris::visit(vis, valueless));
        CHECK_THROWS(valueless.visit<void>(vis));
        CHECK_THROWS(valueless.visit(vis));
    }
    {
        iris::rvariant<int> never_valueless;
        iris::rvariant<int, MC_Thrower> valueless = make_valueless<int>();
        auto const vis = [](auto&&, auto&&, auto&&) {};
        CHECK_THROWS(iris::visit<void>(vis, never_valueless, valueless, never_valueless));
        CHECK_THROWS(iris::visit(vis, never_valueless, valueless, never_valueless));
        CHECK_THROWS(iris::visit<void>(vis, valueless, never_valueless, valueless));
        CHECK_THROWS(iris::visit(vis, valueless, never_valueless, valueless));
    }
}

// Equivalent to the "visit" test case, except that `SI` is wrapped
TEST_CASE("visit", "[wrapper]")
{
    using SI = strong<int>;
    using SD = strong<double>;
    using SC = strong<char>;
    using SW = strong<wchar_t>;

    {
        constexpr auto vis = iris::overloaded{
            [](SI /* unwrapped */ const&) { return 0; },
            [](SD const&) { return 1; },
        };
        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SI{}}) == 0);
        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SD{}}) == 1);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SI{}}) == 0);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SD{}}) == 1);

        STATIC_CHECK(iris::rvariant<iris::recursive_wrapper<SI>, SD>{SI{}}.visit<int>(vis) == 0);
        STATIC_CHECK(iris::rvariant<iris::recursive_wrapper<SI>, SD>{SD{}}.visit<int>(vis) == 1);
        STATIC_CHECK(iris::rvariant<iris::recursive_wrapper<SI>, SD>{SI{}}.visit(vis) == 0);
        STATIC_CHECK(iris::rvariant<iris::recursive_wrapper<SI>, SD>{SD{}}.visit(vis) == 1);
    }
    {
        constexpr auto vis = iris::overloaded{
            [](SI /* unwrapped */ const&, SC const&) { return 0; },
            [](SI /* unwrapped */ const&, SW const&) { return 1; },
            [](SD const&, SC const&) { return 2; },
            [](SD const&, SW const&) { return 3; },
        };
        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SI{}}, iris::rvariant<SC, SW>{SC{}}) == 0);
        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SI{}}, iris::rvariant<SC, SW>{SW{}}) == 1);
        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SD{}}, iris::rvariant<SC, SW>{SC{}}) == 2);
        STATIC_CHECK(iris::visit<int>(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SD{}}, iris::rvariant<SC, SW>{SW{}}) == 3);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SI{}}, iris::rvariant<SC, SW>{SC{}}) == 0);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SI{}}, iris::rvariant<SC, SW>{SW{}}) == 1);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SD{}}, iris::rvariant<SC, SW>{SC{}}) == 2);
        STATIC_CHECK(iris::visit(vis, iris::rvariant<iris::recursive_wrapper<SI>, SD>{SD{}}, iris::rvariant<SC, SW>{SW{}}) == 3);
    }
}

struct Node
{
    int value;
};
using Wrapped = iris::recursive_wrapper<Node>;
using RecursiveVariant = iris::rvariant<Wrapped, int>;
using MaybeValuelessVariant = iris::rvariant<int, std::string>;

struct NothrowVisitor
{
    int operator()(Node const&) const noexcept { return 0; }
    int operator()(int const&) const noexcept { return 1; }
};

struct ThrowingVisitor
{
    int operator()(Node const&) const { return 0; }
    int operator()(int const&) const noexcept { return 1; }
};

struct UnwrapSensitiveVisitor
{
    template<class T>
    int operator()(T const&) const noexcept(std::is_same_v<T, Node> || std::is_same_v<T, int>) { return 0; }
};

struct ValueCategorySensitiveVisitor
{
    int operator()(int&) const noexcept { return 0; }
    int operator()(int const&) const { return 1; }
    int operator()(int&&) const noexcept { return 2; }
    int operator()(int const&&) const { return 3; }
};

struct BinaryNothrowVisitor
{
    template<class T, class U>
    int operator()(T const&, U const&) const noexcept { return 0; }
};

struct NonMovable
{
    explicit NonMovable(int value) noexcept : value(value) {}
    NonMovable(NonMovable const&) = delete;
    NonMovable(NonMovable&&) = delete;

    int value;
};

struct NonMovableVisitor
{
    template<class T>
    NonMovable operator()(T const&) const noexcept { return NonMovable{42}; }
};

struct ByValueVisitor
{
    template<class T>
    int operator()(T const&) const noexcept { return 42; }
};

struct ByReferenceVisitor
{
    template<class T>
    int const& operator()(T const&) const noexcept
    {
        static constexpr int value = 42;
        return value;
    }
};

struct ThrowingEq
{
    friend bool operator==(ThrowingEq const&, ThrowingEq const&) { return true; }
    friend std::strong_ordering operator<=>(ThrowingEq const&, ThrowingEq const&) { return std::strong_ordering::equal; }
};

TEST_CASE("visit (noexcept)")
{
    STATIC_CHECK(noexcept(iris::visit(NothrowVisitor{}, std::declval<RecursiveVariant&>())));
    STATIC_CHECK(noexcept(iris::visit(NothrowVisitor{}, std::declval<RecursiveVariant const&>())));
    STATIC_CHECK(noexcept(iris::visit(NothrowVisitor{}, std::declval<RecursiveVariant>())));
    STATIC_CHECK(noexcept(iris::visit(NothrowVisitor{}, std::declval<RecursiveVariant const>())));
    STATIC_CHECK(noexcept(iris::visit(UnwrapSensitiveVisitor{}, std::declval<RecursiveVariant&>())));
    STATIC_CHECK(noexcept(iris::visit(UnwrapSensitiveVisitor{}, std::declval<RecursiveVariant>())));
    STATIC_CHECK(!noexcept(iris::visit(ThrowingVisitor{}, std::declval<RecursiveVariant&>())));

    STATIC_CHECK(noexcept(iris::visit(ValueCategorySensitiveVisitor{}, std::declval<iris::rvariant<int>&>())));
    STATIC_CHECK(!noexcept(iris::visit(ValueCategorySensitiveVisitor{}, std::declval<iris::rvariant<int> const&>())));
    STATIC_CHECK(noexcept(iris::visit(ValueCategorySensitiveVisitor{}, std::declval<iris::rvariant<int>>())));
    STATIC_CHECK(!noexcept(iris::visit(ValueCategorySensitiveVisitor{}, std::declval<iris::rvariant<int> const>())));

    STATIC_CHECK(noexcept(iris::visit<int>(NothrowVisitor{}, std::declval<RecursiveVariant&>())));
    STATIC_CHECK(noexcept(iris::visit<void>(NothrowVisitor{}, std::declval<RecursiveVariant&>())));
    STATIC_CHECK(!noexcept(iris::visit<int>(ThrowingVisitor{}, std::declval<RecursiveVariant&>())));

    STATIC_CHECK(noexcept(std::declval<RecursiveVariant&>().visit(NothrowVisitor{})));
    STATIC_CHECK(!noexcept(std::declval<RecursiveVariant&>().visit(ThrowingVisitor{})));

    STATIC_CHECK(noexcept(iris::visit(BinaryNothrowVisitor{}, std::declval<RecursiveVariant&>(), std::declval<RecursiveVariant>())));

    STATIC_CHECK(!noexcept(iris::visit(ByValueVisitor{}, std::declval<MaybeValuelessVariant&>())));
}

TEST_CASE("visit: return type conversion")
{
    RecursiveVariant const v{Node{1}};

    STATIC_CHECK(std::is_void_v<decltype(iris::visit<void>(ByValueVisitor{}, v))>);
    STATIC_CHECK(std::is_void_v<decltype(iris::visit<void const>(ByValueVisitor{}, v))>);
    iris::visit<void>(ByValueVisitor{}, v);
    v.visit<void>(ByValueVisitor{});

    NonMovable const by_visit = iris::visit(NonMovableVisitor{}, v);
    CHECK(by_visit.value == 42);
    NonMovable const by_visit_r = iris::visit<NonMovable>(NonMovableVisitor{}, v);
    CHECK(by_visit_r.value == 42);

    CHECK(iris::visit<long>(ByValueVisitor{}, v) == 42L);
    CHECK(iris::visit<int const&>(ByReferenceVisitor{}, v) == 42);
}

TEST_CASE("visit: pointer to member")
{
    struct A
    {
        int value = 1;
        int get() const noexcept { return value * 10; }
    };
    using V = iris::rvariant<A>;

    STATIC_CHECK(std::is_same_v<decltype(iris::visit(&A::value, std::declval<V&>())), int&>);
    STATIC_CHECK(std::is_same_v<decltype(iris::visit(&A::value, std::declval<V>())), int&&>);
    STATIC_CHECK(noexcept(iris::visit(&A::get, std::declval<V&>())));

    {
        V const v{A{}};
        CHECK(iris::visit(&A::value, v) == 1);
        CHECK(iris::visit(&A::get, v) == 10);
        CHECK(iris::visit<long>(&A::get, v) == 10L);
        CHECK(v.visit(&A::value) == 1);
        iris::visit<void>(&A::get, v);
    }
    {
        V v{A{}};
        iris::visit(&A::value, v) = 2;
        CHECK(iris::get<0>(v).value == 2);
    }
}

namespace {

struct IndexVisitor
{
    template<class... Ts>
    static constexpr std::size_t operator()(Ts const&...) noexcept
    {
        std::size_t result = 0;
        ((result = result * 1000 + Ts::index), ...);
        return result;
    }
};

template<class V, std::size_t I, class W, std::size_t... Js>
constexpr bool is_row_dispatched_correctly(std::index_sequence<Js...>)
{
    return (
        (iris::visit(IndexVisitor{}, V(std::in_place_index<I>), W(std::in_place_index<Js>)) == I * 1000 + Js &&
        iris::visit<unsigned long long>(IndexVisitor{}, V(std::in_place_index<I>), W(std::in_place_index<Js>)) == I * 1000 + Js) && ...
    );
}

template<class V, class W>
constexpr bool is_dispatched_correctly = []<std::size_t... Is>(std::index_sequence<Is...>) {
    return (is_row_dispatched_correctly<V, Is, W>(std::make_index_sequence<iris::variant_size_v<W>>{}) && ...);
}(std::make_index_sequence<iris::variant_size_v<V>>{});

template<class V0, class V1, class V2>
constexpr bool is_ternary_dispatched_correctly = []<std::size_t... Is>(std::index_sequence<Is...>) {
    constexpr std::size_t N1 = iris::variant_size_v<V1>;
    constexpr std::size_t N2 = iris::variant_size_v<V2>;
    return (
        (iris::visit(
            IndexVisitor{},
            V0(std::in_place_index<Is / (N1 * N2)>),
            V1(std::in_place_index<Is / N2 % N1>),
            V2(std::in_place_index<Is % N2>)
        ) == (Is / (N1 * N2) * 1000 + Is / N2 % N1) * 1000 + Is % N2) && ...
    );
}(std::make_index_sequence<iris::variant_size_v<V0> * iris::variant_size_v<V1> * iris::variant_size_v<V2>>{});

} // anonymous

TEST_CASE("visit: every combination, every strategy")
{
    CHECK(is_dispatched_correctly<many_V_t<1>, many_V_t<1>>);
    CHECK(is_dispatched_correctly<many_V_t<2>, many_V_t<4>>);
    CHECK(is_dispatched_correctly<many_V_t<4>, many_V_t<2>>);
    CHECK(is_dispatched_correctly<many_V_t<5>, many_V_t<7>>);
    CHECK(is_dispatched_correctly<many_V_t<9>, many_V_t<11>>);
    CHECK(is_dispatched_correctly<many_V_t<17>, many_V_t<16>>);

    CHECK(is_dispatched_correctly<never_valueless_V_t<2>, never_valueless_V_t<2>>);
    CHECK(is_dispatched_correctly<never_valueless_V_t<2>, many_V_t<3>>);
    CHECK(is_dispatched_correctly<many_V_t<2>, never_valueless_V_t<3>>);

    CHECK(is_ternary_dispatched_correctly<never_valueless_V_t<2>, never_valueless_V_t<3>, never_valueless_V_t<4>>);
    CHECK(is_ternary_dispatched_correctly<many_V_t<3>, never_valueless_V_t<2>, many_V_t<2>>);
}

TEST_CASE("visit: more than 256 combinations")
{
    {
        many_V_t<99> const v(std::in_place_index<98>);
        iris::rvariant<int, MC_Thrower> const w = 42;
        iris::rvariant<int, MC_Thrower> const valueless = make_valueless<int>();

        int count = 0;
        auto const vis = [&count](auto const&, auto const&) { return ++count; };
        iris::visit<void>(vis, v, w);
        CHECK(count == 1);
        CHECK_THROWS_AS(iris::visit<void>(vis, v, valueless), std::bad_variant_access);
        CHECK_THROWS_AS(iris::visit(vis, v, valueless), std::bad_variant_access);
        CHECK(count == 1);
    }
}

namespace {

template<class ExpectedT, class ExpectedU>
struct ExactArgsVisitor
{
    template<class T, class U>
    static constexpr bool operator()(T&&, U&&) noexcept
    {
        return std::is_same_v<T&&, ExpectedT> && std::is_same_v<U&&, ExpectedU>;
    }
};

struct RefQualifiedVisitor
{
    int operator()(int const&) & { return 1; }
    int operator()(int const&) const& { return 2; }
    int operator()(int const&) && { return 3; }
};

} // anonymous

// NOLINTBEGIN(performance-move-const-arg)
TEST_CASE("visit: value category")
{
    {
        using V = iris::rvariant<int, double>;
        V v{1};
        CHECK(iris::visit(ExactArgsVisitor<int&, int&>{}, v, v));
        CHECK(iris::visit(ExactArgsVisitor<int const&, int&>{}, std::as_const(v), v));
        CHECK(iris::visit(ExactArgsVisitor<int&&, int const&>{}, V{1}, std::as_const(v)));
        CHECK(iris::visit(ExactArgsVisitor<int const&&, int&&>{}, std::move(std::as_const(v)), V{1}));
    }
    {
        using V = not_a_variant_ADL::DerivedVariant<int, double>;
        V v{1};
        CHECK(iris::visit(ExactArgsVisitor<int&, int const&>{}, v, std::as_const(v)));
        CHECK(iris::visit(ExactArgsVisitor<int&&, int const&&>{}, V{1}, std::move(std::as_const(v))));
    }
    {
        iris::rvariant<int> const v{1};
        RefQualifiedVisitor vis;
        CHECK(iris::visit(vis, v) == 1);
        CHECK(iris::visit(std::as_const(vis), v) == 2);
        CHECK(iris::visit(RefQualifiedVisitor{}, v) == 3);
    }
}
// NOLINTEND(performance-move-const-arg)

TEST_CASE("relops noexcept")
{
    using Nothrow = iris::rvariant<int, double>;
    using Throwing = iris::rvariant<int, ThrowingEq>;

    STATIC_CHECK(noexcept(std::declval<Nothrow const&>() == std::declval<Nothrow const&>()));
    STATIC_CHECK(noexcept(std::declval<Nothrow const&>() != std::declval<Nothrow const&>()));
    STATIC_CHECK(noexcept(std::declval<Nothrow const&>() < std::declval<Nothrow const&>()));
    STATIC_CHECK(noexcept(std::declval<Nothrow const&>() <=> std::declval<Nothrow const&>()));

    STATIC_CHECK(!noexcept(std::declval<Throwing const&>() == std::declval<Throwing const&>()));
    STATIC_CHECK(!noexcept(std::declval<Throwing const&>() <=> std::declval<Throwing const&>()));

    CHECK(Nothrow{1} == Nothrow{1});
    CHECK(Nothrow{1} != Nothrow{2.0});
    CHECK(Nothrow{1} < Nothrow{2});
    CHECK(((Nothrow{1} <=> Nothrow{1}) == 0));
}

} // unit_test
