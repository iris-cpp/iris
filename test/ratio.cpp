// SPDX-License-Identifier: MIT

#include "iris_test.hpp"

#include <iris/ratio.hpp>

#include <concepts>
#include <limits>

#include <cstdint>

namespace {

constexpr std::intmax_t int_max = std::numeric_limits<std::intmax_t>::max();

template<class A, class B>
concept has_common_ratio = requires { typename iris::common_ratio_t<A, B>; };

} // anonymous

TEST_CASE("positive_ratio", "[ratio]")
{
    STATIC_CHECK(iris::positive_ratio<std::ratio<1>>);
    STATIC_CHECK(iris::positive_ratio<std::kilo>);
    STATIC_CHECK(iris::positive_ratio<std::milli>);
    STATIC_CHECK(iris::positive_ratio<std::ratio<2, 4>>);
    STATIC_CHECK(iris::positive_ratio<std::ratio<-1, -2>>);

    STATIC_CHECK(!iris::positive_ratio<std::ratio<0>>);
    STATIC_CHECK(!iris::positive_ratio<std::ratio<-1, 2>>);
    STATIC_CHECK(!iris::positive_ratio<std::ratio<1, -2>>);

    STATIC_CHECK(!iris::positive_ratio<int>);
}

TEST_CASE("ratio_divisible_by", "[ratio]")
{
    STATIC_CHECK(iris::ratio_divisible_by<std::ratio<1>, std::ratio<1>>);
    STATIC_CHECK(iris::ratio_divisible_by<std::kilo, std::ratio<1>>);
    STATIC_CHECK(iris::ratio_divisible_by<std::ratio<1>, std::kilo>);
    STATIC_CHECK(iris::ratio_divisible_by<std::ratio<1, 2>, std::ratio<1, 3>>);

    STATIC_CHECK(iris::ratio_divisible_by<std::ratio<73>, std::ratio<1, int_max / 73>>);
    STATIC_CHECK(!iris::ratio_divisible_by<std::ratio<74>, std::ratio<1, int_max / 73>>);
    STATIC_CHECK(!iris::ratio_divisible_by<std::exa, std::atto>);

    STATIC_CHECK(iris::ratio_divisible_by<std::ratio<1, int_max / 73>, std::ratio<73>>);
    STATIC_CHECK(!iris::ratio_divisible_by<std::ratio<1, int_max / 73>, std::ratio<74>>);
    STATIC_CHECK(!iris::ratio_divisible_by<std::atto, std::exa>);

    STATIC_CHECK(iris::ratio_divisible_by<std::ratio<int_max, 2>, std::ratio<int_max, 3>>);
    STATIC_CHECK(iris::ratio_divisible_by<std::ratio<2, int_max>, std::ratio<3, int_max>>);

    STATIC_CHECK(!iris::ratio_divisible_by<std::ratio<0>, std::ratio<1>>);
    STATIC_CHECK(!iris::ratio_divisible_by<std::ratio<1>, std::ratio<0>>);
    STATIC_CHECK(!iris::ratio_divisible_by<std::ratio<-1>, std::ratio<1>>);
    STATIC_CHECK(!iris::ratio_divisible_by<int, std::ratio<1>>);
}

TEST_CASE("ratio_multiple_of", "[ratio]")
{
    STATIC_CHECK(iris::ratio_multiple_of<std::ratio<1>, std::ratio<1>>);
    STATIC_CHECK(iris::ratio_multiple_of<std::kilo, std::ratio<1>>);
    STATIC_CHECK(iris::ratio_multiple_of<std::ratio<1>, std::milli>);
    STATIC_CHECK(iris::ratio_multiple_of<std::ratio<3, 4>, std::ratio<1, 4>>);
    STATIC_CHECK(iris::ratio_multiple_of<std::ratio<3, 2>, std::ratio<3, 8>>);
    STATIC_CHECK(iris::ratio_multiple_of<std::ratio<2, 4>, std::ratio<1, 2>>);
    STATIC_CHECK(iris::ratio_multiple_of<std::ratio<1, 2>, std::ratio<2, 4>>);

    STATIC_CHECK(!iris::ratio_multiple_of<std::ratio<1>, std::kilo>);
    STATIC_CHECK(!iris::ratio_multiple_of<std::milli, std::ratio<1>>);
    STATIC_CHECK(!iris::ratio_multiple_of<std::ratio<1, 2>, std::ratio<1, 3>>);
    STATIC_CHECK(!iris::ratio_multiple_of<std::ratio<3>, std::ratio<2>>);

    STATIC_CHECK(iris::ratio_multiple_of<std::ratio<73>, std::ratio<1, int_max / 73>>);
    STATIC_CHECK(!iris::ratio_multiple_of<std::ratio<74>, std::ratio<1, int_max / 73>>);

    STATIC_CHECK(!iris::ratio_multiple_of<std::ratio<0>, std::ratio<1>>);
    STATIC_CHECK(!iris::ratio_multiple_of<std::ratio<-2>, std::ratio<1>>);
}

TEST_CASE("non_truncating_ratio_conversion", "[ratio]")
{
    using one = std::ratio<1>;

    STATIC_CHECK(iris::non_truncating_ratio_conversion<int, one, int, one>);
    STATIC_CHECK(iris::non_truncating_ratio_conversion<int, std::kilo, int, one>);
    STATIC_CHECK(!iris::non_truncating_ratio_conversion<int, one, int, std::kilo>);
    STATIC_CHECK(!iris::non_truncating_ratio_conversion<int, std::ratio<3>, int, std::ratio<2>>);
    STATIC_CHECK(iris::non_truncating_ratio_conversion<long long, std::kilo, short, one>);

    STATIC_CHECK(iris::non_truncating_ratio_conversion<int, one, double, std::kilo>);
    STATIC_CHECK(iris::non_truncating_ratio_conversion<double, one, double, std::kilo>);
    STATIC_CHECK(iris::non_truncating_ratio_conversion<double, one, float, std::kilo>);

    STATIC_CHECK(!iris::non_truncating_ratio_conversion<double, one, int, one>);
    STATIC_CHECK(!iris::non_truncating_ratio_conversion<double, std::kilo, int, one>);

    STATIC_CHECK(!iris::non_truncating_ratio_conversion<int, std::exa, int, std::atto>);
    STATIC_CHECK(!iris::non_truncating_ratio_conversion<double, std::exa, double, std::atto>);
    STATIC_CHECK(!iris::non_truncating_ratio_conversion<double, std::atto, double, std::exa>);

    STATIC_CHECK(!iris::non_truncating_ratio_conversion<double, std::ratio<0>, double, one>);
    STATIC_CHECK(!iris::non_truncating_ratio_conversion<double, one, double, std::ratio<-1>>);

    STATIC_CHECK(!iris::non_truncating_ratio_conversion<void, std::kilo, double, one>);
    STATIC_CHECK(!iris::non_truncating_ratio_conversion<int, std::kilo, void, one>);
}

TEST_CASE("common_ratio", "[ratio]")
{
    STATIC_CHECK(std::same_as<iris::common_ratio_t<std::kilo, std::kilo>, std::kilo>);
    STATIC_CHECK(std::same_as<iris::common_ratio_t<std::kilo, std::ratio<1>>, std::ratio<1>>);
    STATIC_CHECK(std::same_as<iris::common_ratio_t<std::milli, std::centi>, std::milli>);
    STATIC_CHECK(std::same_as<iris::common_ratio_t<std::centi, std::milli>, std::milli>);
    STATIC_CHECK(std::same_as<iris::common_ratio_t<std::atto, std::exa>, std::atto>);

    STATIC_CHECK(std::same_as<iris::common_ratio_t<std::ratio<1, 2>, std::ratio<1, 3>>, std::ratio<1, 6>>);
    STATIC_CHECK(std::same_as<iris::common_ratio_t<std::ratio<4>, std::ratio<6>>, std::ratio<2>>);
    STATIC_CHECK(std::same_as<iris::common_ratio_t<std::ratio<4, 9>, std::ratio<2, 3>>, std::ratio<2, 9>>);
    STATIC_CHECK(std::same_as<iris::common_ratio_t<std::ratio<1609344, 1000>, std::kilo>, std::ratio<8, 125>>);

    STATIC_CHECK(std::same_as<iris::common_ratio_t<std::ratio<2, 4>, std::ratio<2, 4>>, std::ratio<1, 2>>);
    STATIC_CHECK(std::same_as<iris::common_ratio_t<std::ratio<2, 4>, std::ratio<3, 6>>, std::ratio<1, 2>>);
}

TEST_CASE("common_ratio (overflow)", "[ratio]")
{
    STATIC_CHECK(std::same_as<
        iris::common_ratio_t<std::ratio<1, int_max>, std::ratio<1, int_max>>,
        std::ratio<1, int_max>
    >);
    STATIC_CHECK(std::same_as<
        iris::common_ratio_t<std::ratio<1, 73>, std::ratio<1, int_max / 73>>,
        std::ratio<1, int_max>
    >);
    STATIC_CHECK(!has_common_ratio<std::ratio<1, 74>, std::ratio<1, int_max / 73>>);
    STATIC_CHECK(!has_common_ratio<std::ratio<1, int_max / 73>, std::ratio<1, 74>>);
}

TEST_CASE("common_ratio (not a positive ratio)", "[ratio]")
{
    STATIC_CHECK(!has_common_ratio<std::ratio<0>, std::ratio<1>>);
    STATIC_CHECK(!has_common_ratio<std::ratio<1>, std::ratio<-1>>);
    STATIC_CHECK(!has_common_ratio<int, std::ratio<1>>);
}

TEST_CASE("multiply_by_ratio (integral)", "[ratio]")
{
    STATIC_CHECK(std::same_as<decltype(iris::multiply_by_ratio<short, std::kilo>(1LL)), short>);

    STATIC_CHECK(iris::multiply_by_ratio<int, std::ratio<1>>(7) == 7);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::ratio<3, 3>>(7) == 7);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::kilo>(7) == 7000);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::kilo>(-7) == -7000);

    STATIC_CHECK(iris::multiply_by_ratio<int, std::milli>(1999) == 1);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::milli>(-1999) == -1);

    STATIC_CHECK(iris::multiply_by_ratio<int, std::ratio<2, 3>>(0) == 0);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::ratio<2, 3>>(1) == 0);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::ratio<2, 3>>(2) == 1);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::ratio<2, 3>>(3) == 2);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::ratio<2, 3>>(-2) == -1);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::ratio<5, 3>>(4) == 6);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::ratio<5, 3>>(-4) == -6);
    STATIC_CHECK(iris::multiply_by_ratio<unsigned, std::ratio<5, 3>>(4U) == 6U);
    STATIC_CHECK(iris::multiply_by_ratio<std::uint64_t, std::milli>(-1) == 0);
    STATIC_CHECK(iris::multiply_by_ratio<std::uint64_t, std::ratio<2, 3>>(-1) == 0);
}

TEST_CASE("multiply_by_ratio (large values)", "[ratio]")
{
    STATIC_CHECK(iris::multiply_by_ratio<long long, std::kilo>(2'000'000'000) == 2'000'000'000'000);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::milli>(2'000'000'000'000) == 2'000'000'000);

    // 1 day of a 3579545 Hz counter in nanoseconds
    using counter_to_ns = std::ratio<1'000'000'000, 3'579'545>;
    STATIC_CHECK(iris::multiply_by_ratio<std::int64_t, counter_to_ns>(std::int64_t{309'272'688'000}) == 86'400'000'000'000);
    STATIC_CHECK(iris::multiply_by_ratio<std::int64_t, counter_to_ns>(std::int64_t{-309'272'688'000}) == -86'400'000'000'000);

    STATIC_CHECK(iris::multiply_by_ratio<std::intmax_t, std::ratio<2, 3>>(int_max) == 6'148'914'691'236'517'204);
    STATIC_CHECK(
        iris::multiply_by_ratio<std::uint64_t, std::ratio<2, 3>>(std::numeric_limits<std::uint64_t>::max()) ==
        12'297'829'382'473'034'410U
    );
}

TEST_CASE("multiply_by_ratio (large ratios)", "[ratio]")
{
    using near_one = std::ratio<4'000'000'007, 4'000'000'009>;
    STATIC_CHECK(iris::multiply_by_ratio<std::int64_t, near_one>(0) == 0);
    STATIC_CHECK(iris::multiply_by_ratio<std::int64_t, near_one>(1) == 0);
    STATIC_CHECK(iris::multiply_by_ratio<std::int64_t, near_one>(4'000'000'008) == 4'000'000'006);
    STATIC_CHECK(iris::multiply_by_ratio<std::int64_t, near_one>(-4'000'000'008) == -4'000'000'006);
    STATIC_CHECK(iris::multiply_by_ratio<std::int64_t, near_one>(16'000'000'035) == 16'000'000'027);
    STATIC_CHECK(iris::multiply_by_ratio<std::int64_t, near_one>(-16'000'000'035) == -16'000'000'027);
    STATIC_CHECK(iris::multiply_by_ratio<std::intmax_t, near_one>(int_max) == 9'223'372'032'243'089'798);
    STATIC_CHECK(
        iris::multiply_by_ratio<std::uint64_t, near_one>(std::numeric_limits<std::uint64_t>::max()) ==
        18'446'744'064'486'179'598U
    );

    using largest = std::ratio<int_max - 1, int_max>;
    STATIC_CHECK(iris::multiply_by_ratio<std::intmax_t, largest>(int_max - 1) == int_max - 2);
    STATIC_CHECK(iris::multiply_by_ratio<std::intmax_t, largest>(int_max) == int_max - 1);
    STATIC_CHECK(iris::multiply_by_ratio<std::intmax_t, largest>(-int_max) == -(int_max - 1));
}

TEST_CASE("multiply_by_ratio (floating point)", "[ratio]")
{
    STATIC_CHECK(iris::multiply_by_ratio<double, std::ratio<1>>(1.5) == 1.5);
    STATIC_CHECK(iris::multiply_by_ratio<double, std::kilo>(1.5) == 1500.0);
    STATIC_CHECK(iris::multiply_by_ratio<double, std::milli>(1500.0) == 1.5);
    STATIC_CHECK(iris::multiply_by_ratio<double, std::ratio<3, 4>>(2.0) == 1.5);
    STATIC_CHECK(iris::multiply_by_ratio<float, std::ratio<3, 4>>(2.0f) == 1.5f);

    STATIC_CHECK(iris::multiply_by_ratio<double, std::ratio<3, 4>>(1) == 0.75);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::ratio<3, 4>>(3.0) == 2);
    STATIC_CHECK(iris::multiply_by_ratio<int, std::ratio<3, 4>>(-3.0) == -2);
}
