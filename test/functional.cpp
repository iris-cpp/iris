// SPDX-License-Identifier: MIT

#include "iris_test.hpp"

#include <iris/functional.hpp>

#include <concepts>
#include <utility>

namespace {

struct Target
{
    int data = 1;
    [[nodiscard]] constexpr int plus(int x) const noexcept { return data + x; }
    [[nodiscard]] constexpr int throwing_plus(int x) const { return data + x; }
};

struct RefQualifiedCallable
{
    constexpr int operator()() & { return 1; }
    constexpr int operator()() const& { return 2; }
    constexpr int operator()() && { return 3; }
};

struct IllFormedBodyCallable
{
    template<class T>
    int operator()(T) const { return T::not_a_member; }
};

struct NoDtor
{
    ~NoDtor() = delete;
};

struct NothrowConv
{
    constexpr NothrowConv(int) noexcept {}
};

struct ThrowingConv
{
    constexpr ThrowingConv(int) {}
};

struct ExplicitConv
{
    constexpr explicit ExplicitConv(int) {}
};

template<class F, class... Args>
concept invoke_accepts = requires { iris::invoke(std::declval<F>(), std::declval<Args>()...); };

template<class R, class F, class... Args>
concept invoke_r_accepts = requires { iris::invoke<R>(std::declval<F>(), std::declval<Args>()...); };

} // anonymous

TEST_CASE("invoke")
{
    {
        constexpr auto twice = [](int x) noexcept { return x * 2; };
        constexpr auto throwing_twice = [](int x) { return x * 2; };
        using Twice = decltype(twice);

        STATIC_CHECK(iris::invoke(twice, 3) == 6);
        STATIC_CHECK(noexcept(iris::invoke(twice, 3)));
        STATIC_CHECK(!noexcept(iris::invoke(throwing_twice, 3)));
        STATIC_CHECK(invoke_accepts<Twice, int>);
        STATIC_CHECK(!invoke_accepts<Twice, int*>);
        STATIC_CHECK(!invoke_accepts<Twice>);
    }
    {
        constexpr auto forward = [](auto&& x) noexcept -> decltype(auto) { return static_cast<decltype(x)>(x); };
        STATIC_CHECK(std::same_as<decltype(iris::invoke(forward, std::declval<int&>())), int&>);
        STATIC_CHECK(std::same_as<decltype(iris::invoke(forward, std::declval<int const&>())), int const&>);
        STATIC_CHECK(std::same_as<decltype(iris::invoke(forward, std::declval<int>())), int&&>);
    }
    STATIC_CHECK(std::same_as<decltype(iris::invoke(IllFormedBodyCallable{}, 0)), int>);
    {
        RefQualifiedCallable f;
        CHECK(iris::invoke(f) == 1);
        CHECK(iris::invoke(std::as_const(f)) == 2);
        CHECK(iris::invoke(RefQualifiedCallable{}) == 3);
    }
}

TEST_CASE("invoke (pointer to member)")
{
    {
        constexpr Target target;
        STATIC_CHECK(iris::invoke(&Target::data, target) == 1);
        STATIC_CHECK(iris::invoke(&Target::data, &target) == 1);
        STATIC_CHECK(iris::invoke(&Target::plus, target, 2) == 3);

        STATIC_CHECK(noexcept(iris::invoke(&Target::plus, target, 2)));
        STATIC_CHECK(!noexcept(iris::invoke(&Target::throwing_plus, target, 2)));
    }

    STATIC_CHECK(std::same_as<decltype(iris::invoke(&Target::data, std::declval<Target&>())), int&>);
    STATIC_CHECK(std::same_as<decltype(iris::invoke(&Target::data, std::declval<Target>())), int&&>);
    STATIC_CHECK(!invoke_accepts<int Target::*, int>);
    STATIC_CHECK(!invoke_accepts<int (Target::*)(int) const, Target const&>);
}

TEST_CASE("invoke<R>")
{
    {
        constexpr auto twice = [](int x) noexcept { return x * 2; };
        using Twice = decltype(twice);

        STATIC_CHECK(iris::invoke<long>(twice, 3) == 6L);
        STATIC_CHECK(std::same_as<decltype(iris::invoke<long>(twice, 3)), long>);
        STATIC_CHECK(std::same_as<decltype(iris::invoke<void>(twice, 3)), void>);
        iris::invoke<void>(twice, 3);

        STATIC_CHECK(noexcept(iris::invoke<NothrowConv>(twice, 3)));
        STATIC_CHECK(!noexcept(iris::invoke<ThrowingConv>(twice, 3)));

        STATIC_CHECK(invoke_r_accepts<void, Twice, int>);
        STATIC_CHECK(!invoke_r_accepts<ExplicitConv, Twice, int>);
        STATIC_CHECK(!invoke_r_accepts<int const&, Twice, int>);
    }
    {
        constexpr Target target;
        STATIC_CHECK(iris::invoke<long>(&Target::plus, target, 2) == 3L);
        STATIC_CHECK(std::same_as<decltype(iris::invoke<void>(&Target::plus, target, 2)), void>);
        iris::invoke<void>(&Target::plus, target, 2);

        STATIC_CHECK(noexcept(iris::invoke<NothrowConv>(&Target::plus, target, 2)));
        STATIC_CHECK(!noexcept(iris::invoke<ThrowingConv>(&Target::plus, target, 2)));
    }

    STATIC_CHECK(!invoke_r_accepts<int*, int Target::*, Target&>);
    STATIC_CHECK(!invoke_r_accepts<void, NoDtor(*)()>);
}
