// SPDX-License-Identifier: MIT

#include "iris_test.hpp"

#include <iris/chrono.hpp>

#include <chrono>
#include <concepts>
#include <ratio>

namespace {

template<class To, class D>
concept has_duration_cast = requires(D const& d) { iris::duration_cast<To>(d); };

template<class ToRepT, class ToRatioT, class D>
concept has_duration_cast_both = requires(D const& d) { iris::duration_cast<ToRepT, ToRatioT>(d); };

} // anonymous

TEST_CASE("duration_cast", "[chrono]")
{
    using namespace std::chrono_literals;
    using milliseconds = std::chrono::duration<int, std::milli>;
    using seconds = std::chrono::duration<int>;

    {
        constexpr auto d = iris::duration_cast<seconds>(milliseconds{1999});
        STATIC_CHECK(std::same_as<decltype(d), seconds const>);
        STATIC_CHECK(d.count() == 1);
    }
    {
        constexpr auto d = iris::duration_cast<double, std::ratio<1>>(milliseconds{1500});
        STATIC_CHECK(std::same_as<decltype(d), std::chrono::duration<double> const>);
        STATIC_CHECK(d.count() == 1.5);
    }
    {
        constexpr auto d = iris::duration_cast<int>(std::chrono::duration<double, std::milli>{-1.5});
        STATIC_CHECK(std::same_as<decltype(d), milliseconds const>);
        STATIC_CHECK(d.count() == -1);
    }
    {
        using iris::duration_cast;
        STATIC_CHECK(duration_cast<std::chrono::seconds>(1500ms) == 1s);
        STATIC_CHECK(duration_cast<int, std::ratio<60>>(150s).count() == 2);
        STATIC_CHECK(duration_cast<int>(3s) == seconds{3});
    }

    STATIC_CHECK(!has_duration_cast<bool, seconds>);
    STATIC_CHECK(!has_duration_cast<int, int>);
    STATIC_CHECK(!has_duration_cast_both<int, std::ratio<0>, seconds>);
    STATIC_CHECK(!has_duration_cast_both<int, std::ratio<-1>, seconds>);
    STATIC_CHECK(!has_duration_cast_both<std::milli, int, seconds>);
}
