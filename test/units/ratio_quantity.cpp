// SPDX-License-Identifier: MIT

#include "quantity_test.hpp"

#include <iris/units/format_traits.hpp>
#include <iris/units/length.hpp>
#include <iris/units/min_pref_max.hpp>
#include <iris/units/quantity.hpp>
#include <iris/units/ratio_quantity.hpp>

#include <chrono>
#include <concepts>
#include <format>
#include <functional>
#include <limits>
#include <ratio>
#include <type_traits>

#include <cstdint>

using iris::units::kilometer;
using iris::units::meter;
using iris::units::quantity_cast;
using iris::units::ratio_quantity;
using iris::units::ratio_quantity_class;
using iris::units::ratio_quantity_family;

template<class ToValueT, class ToRatioT, class Q>
concept has_quantity_cast_both = requires(Q const& q) { iris::units::quantity_cast<ToValueT, ToRatioT>(q); };

template<unsigned long long Value>
concept valid_meter_literal = requires {
    typename std::bool_constant<(iris::units::operator""_m(Value).value >= 0)>;
};

// ---------------------------------------------------

template<class T, class RatioT>
struct Mass final : ratio_quantity<T, RatioT>
{
    using ratio_quantity<T, RatioT>::ratio_quantity;
};
IRIS_UNITS_RATIO_QUANTITY(, Mass);

template<std::floating_point T, class RatioT>
struct Angle final : ratio_quantity<T, RatioT>
{
    using ratio_quantity<T, RatioT>::ratio_quantity;
};
IRIS_UNITS_RATIO_QUANTITY(, Angle);

template<std::floating_point T, class RatioT, class CharT>
struct iris::units::unit_format_traits<Angle<T, RatioT>, CharT>
{
    static constexpr CharT base_symbol[] = {'r', 'a', 'd', '\0'};
};

template<class T>
using mile = meter<T, std::ratio<1'609'344, 1'000>>;

// ---------------------------------------------------

TEST_CASE("type traits", "[units][ratio_quantity]")
{
    STATIC_CHECK(ratio_quantity_class<meter<int>>);
    STATIC_CHECK(ratio_quantity_class<kilometer<double> const&>);
    STATIC_CHECK(!ratio_quantity_class<ratio_quantity<int>>);
    STATIC_CHECK(!ratio_quantity_class<Count<int>>);
    STATIC_CHECK(!ratio_quantity_class<int>);
    STATIC_CHECK(!ratio_quantity_class<std::chrono::seconds>);
    STATIC_CHECK(!iris::units::quantity_class<meter<int>>);

    STATIC_CHECK(ratio_quantity_family<meter<int>, kilometer<double>, mile<float>>);
    STATIC_CHECK(!ratio_quantity_family<meter<int>, Mass<int, std::ratio<1>>>);
    STATIC_CHECK(!ratio_quantity_family<meter<int>, Count<int>>);

    STATIC_CHECK(!std::is_constructible_v<ratio_quantity<int>>);

    STATIC_CHECK(std::same_as<kilometer<int>::value_type, int>);
    STATIC_CHECK(std::same_as<kilometer<int>::ratio_type, std::kilo>);

    STATIC_CHECK(sizeof(kilometer<double>) == sizeof(double));
    STATIC_CHECK(std::is_trivially_copyable_v<kilometer<double>>);
    STATIC_CHECK(std::is_standard_layout_v<kilometer<double>>);
    STATIC_CHECK(std::is_nothrow_default_constructible_v<kilometer<double>>);
    STATIC_CHECK(std::regular<kilometer<double>>);
    STATIC_CHECK(std::totally_ordered<kilometer<double>>);
    STATIC_CHECK(std::totally_ordered_with<kilometer<int>, meter<double>>);
    STATIC_CHECK(iris::units::nothrow_ordered_linear<kilometer<double>>);
}

TEST_CASE("common_type", "[units][ratio_quantity]")
{
    STATIC_CHECK(!has_common_type<meter<int>, Mass<int, std::ratio<1>>>);
    STATIC_CHECK(!has_common_type<meter<int>, Count<int>>);
    STATIC_CHECK(!has_common_type<meter<int>, int>);
    STATIC_CHECK(!has_common_type<meter<int>, ratio_quantity<int>>);
    STATIC_CHECK(!has_common_type<ratio_quantity<int>, meter<int>>);

    using max_den = std::ratio<1, std::numeric_limits<std::intmax_t>::max()>;
    STATIC_CHECK(!has_common_type<meter<int, max_den>, meter<int, std::ratio<1, 2>>>);
}

// ---------------------------------------------------

TEST_CASE("construction", "[units][ratio_quantity]")
{
    STATIC_CHECK(std::same_as<decltype(Mass{1.5}), Mass<double, std::ratio<1>>>);
    STATIC_CHECK(std::same_as<decltype(Mass{1}), Mass<int, std::ratio<1>>>);
    STATIC_CHECK(std::same_as<decltype(Mass{Mass<int, std::kilo>{1}}), Mass<int, std::kilo>>);
    STATIC_CHECK(std::same_as<decltype(Angle{Angle<float, std::kilo>{1.0f}}), Angle<float, std::kilo>>);

    STATIC_CHECK(kilometer<int>{}.value == 0);
    STATIC_CHECK(kilometer<int>{3}.value == 3);

    STATIC_CHECK(std::is_constructible_v<meter<int>, long long>);
    STATIC_CHECK(std::is_constructible_v<meter<float>, double>);
    STATIC_CHECK(!std::is_constructible_v<meter<int>, float>);

    STATIC_CHECK(!std::is_constructible_v<meter<int>, Mass<int, std::ratio<1>>>);
    STATIC_CHECK(!std::is_constructible_v<meter<int>, Count<int>>);
}

TEST_CASE("quantity_cast", "[units][ratio_quantity]")
{
    STATIC_CHECK(std::same_as<decltype(quantity_cast<kilometer<int>>(meter<double>{})), kilometer<int>>);
    STATIC_CHECK(std::same_as<decltype(quantity_cast<int, std::kilo>(meter<double>{})), kilometer<int>>);
    STATIC_CHECK(std::same_as<decltype(quantity_cast<int>(kilometer<double>{})), kilometer<int>>);

    STATIC_CHECK(quantity_cast<meter<int>>(mile<int>{1000}).value == 1'609'344);
    STATIC_CHECK(quantity_cast<int, std::kilo>(mile<int>{10}).value == 16);
    STATIC_CHECK(
        quantity_cast<std::int64_t, std::kilo>(mile<std::int64_t>{1'000'000'000'000'000}).value ==
        1'609'344'000'000'000
    );
    STATIC_CHECK(std::same_as<decltype(quantity_cast<int, std::kilo>(Mass{1})), Mass<int, std::kilo>>);

    STATIC_CHECK(has_quantity_cast<float, Angle<double, std::ratio<1>>>);
    STATIC_CHECK(!has_quantity_cast<int, Angle<double, std::ratio<1>>>);
    STATIC_CHECK(!has_quantity_cast_both<int, std::kilo, Angle<double, std::ratio<1>>>);

    STATIC_CHECK(!has_quantity_cast<Mass<int, std::ratio<1>>, meter<int>>);
    STATIC_CHECK(!has_quantity_cast<Count<int>, meter<int>>);
    STATIC_CHECK(!has_quantity_cast<meter<int>, Count<int>>);
    STATIC_CHECK(!has_quantity_cast_both<int, std::kilo, Count<int>>);
    STATIC_CHECK(!has_quantity_cast<meter<int> const&, meter<int>>);
    STATIC_CHECK(!has_quantity_cast<bool, meter<int>>);
    STATIC_CHECK(!has_quantity_cast_both<int, std::ratio<0>, meter<int>>);
    STATIC_CHECK(!has_quantity_cast_both<int, std::ratio<-1>, meter<int>>);
    STATIC_CHECK(!has_quantity_cast_both<std::kilo, int, meter<int>>);
    STATIC_CHECK(!has_quantity_cast<meter<double, std::exa>, meter<double, std::atto>>);
    STATIC_CHECK(!has_quantity_cast_both<double, std::atto, meter<double, std::exa>>);
}

// ---------------------------------------------------

TEST_CASE("comparison", "[units][ratio_quantity]")
{
    STATIC_CHECK(kilometer<int>{1} == kilometer<int>{1});
    STATIC_CHECK(kilometer<int>{1} < kilometer<int>{2});

    STATIC_CHECK(!has_equal<meter<int>, Mass<int, std::ratio<1>>>);
    STATIC_CHECK(!has_equal<meter<int>, int>);
}

TEST_CASE("addition / subtraction", "[units][ratio_quantity]")
{
    STATIC_CHECK(kilometer<int>{1} + kilometer<int>{2} == kilometer<int>{3});
    STATIC_CHECK(kilometer<int>{1} - kilometer<int>{2} == kilometer<int>{-1});

    STATIC_CHECK(!has_plus<meter<int>, Mass<int, std::ratio<1>>>);
    STATIC_CHECK(!has_plus<meter<int>, int>);
    STATIC_CHECK(!has_plus<meter<double, std::atto>, meter<double, std::exa>>);
}

TEST_CASE("multiplication / division / modulo", "[units][ratio_quantity]")
{
    STATIC_CHECK((kilometer<int>{3} * 2).value == 6);
    STATIC_CHECK((2 * kilometer<int>{3}).value == 6);

    STATIC_CHECK(!has_multiply<kilometer<int>, meter<int>>);
    STATIC_CHECK(!has_multiply<kilometer<int>, Mass<int, std::ratio<1>>>);
    STATIC_CHECK(!has_divide<int, meter<int>>);
}

TEST_CASE("unary", "[units][ratio_quantity]")
{
    STATIC_CHECK(std::same_as<decltype(-kilometer<int>{}), kilometer<int>>);
    STATIC_CHECK((+kilometer<int>{3}).value == 3);
    STATIC_CHECK((-kilometer<int>{3}).value == -3);
    {
        kilometer<int> km{3};
        ++km;
        CHECK(km.value == 4);
    }
    {
        kilometer<int> km{3};
        --km;
        CHECK(km.value == 2);
    }
}

// ---------------------------------------------------

TEST_CASE("math functions", "[units][ratio_quantity]")
{
    CHECK(floor(kilometer<double>{-1.5}) == kilometer<double>{-2.0});
    CHECK(ceil(kilometer<double>{-1.5}) == kilometer<double>{-1.0});
    CHECK(round(kilometer<double>{-1.5}) == kilometer<double>{-2.0});
    CHECK(trunc(kilometer<double>{-1.5}) == kilometer<double>{-1.0});
    CHECK(abs(kilometer<double>{-1.5}) == kilometer<double>{1.5});

    CHECK(isnan(std::numeric_limits<kilometer<double>>::quiet_NaN()));
    CHECK(!isnan(kilometer<double>{1.5}));
    CHECK(!isnan(kilometer<int>{1}));
}

TEST_CASE("min / max / clamp / lerp", "[units][ratio_quantity]")
{
    STATIC_CHECK(iris::units::max(kilometer<int>{1}, meter<int>{999}, std::greater<>{}).value == 999);
    STATIC_CHECK(!has_min<meter<int>, Mass<int, std::ratio<1>>>);

    {
        using gigameter = meter<double, std::giga>;
        using micrometer = meter<double, std::micro>;
        using fine_meter = meter<double, std::ratio<1, 1'000'001>>;
        STATIC_CHECK(has_clamp<gigameter, micrometer, micrometer>);
        STATIC_CHECK(has_clamp<gigameter, fine_meter, fine_meter>);
        STATIC_CHECK(!has_clamp<gigameter, micrometer, fine_meter>);
        STATIC_CHECK(!has_clamp_comp<gigameter, micrometer, fine_meter, std::less<>>);
    }

    STATIC_CHECK(iris::units::lerp(kilometer<double>{1.0}, meter<int>{0}, 0.25).value == 750.0);
}

TEST_CASE("numeric_limits / hash", "[units][ratio_quantity]")
{
    using limits = std::numeric_limits<kilometer<int>>;
    STATIC_CHECK(limits::is_specialized);
    STATIC_CHECK(std::same_as<decltype(limits::max()), kilometer<int>>);
    STATIC_CHECK(limits::max().value == std::numeric_limits<int>::max());

    CHECK(std::hash<kilometer<double>>{}(kilometer<double>{3.14}) == std::hash<double>{}(3.14));
}

TEST_CASE("min_pref_max", "[units][ratio_quantity]")
{
    {
        MinPrefMax range{meter<double>{1.0}, meter<double>{2.0}, kilometer<double>{1.0}};
        STATIC_CHECK(std::same_as<decltype(range), MinPrefMax<meter<double>>>);
        CHECK(range.max().value == 1000.0);

        range.set_min(meter<double>{3.0});
        CHECK(range.pref().value == 3.0);
    }
}

TEST_CASE("unit symbol", "[units][ratio_quantity]")
{
    using iris::units::has_unit_symbol;
    using iris::units::unit_symbol_v;

    STATIC_CHECK(has_unit_symbol<Angle<double, std::ratio<1>>>);
    STATIC_CHECK(has_unit_symbol<Angle<double, std::ratio<1>> const&, wchar_t>);
    STATIC_CHECK(!has_unit_symbol<Mass<double, std::kilo>>);
    STATIC_CHECK(!has_unit_symbol<int>);

    STATIC_CHECK(unit_symbol_v<Angle<double, std::ratio<1>>> == "rad");
    STATIC_CHECK(unit_symbol_v<Angle<double, std::milli>> == "mrad");
    STATIC_CHECK(unit_symbol_v<Angle<double, std::milli> const&> == "mrad");
    STATIC_CHECK(unit_symbol_v<Angle<double, std::ratio<10, 10'000>>> == "mrad");
    STATIC_CHECK(unit_symbol_v<Angle<double, std::ratio<60>>> == "[60]rad");
    STATIC_CHECK(unit_symbol_v<Angle<double, std::ratio<2, 3>>, wchar_t> == L"[2/3]rad");
    STATIC_CHECK(unit_symbol_v<Angle<double, std::ratio<INTMAX_MAX>>> == "[9223372036854775807]rad");
}

TEST_CASE("format", "[units][ratio_quantity]")
{
    CHECK(std::format("{:.2f}", Mass<double, std::kilo>{1.5}) == "1.50");
    CHECK(std::format(L"{}", Mass<int, std::kilo>{3}) == L"3");
    CHECK(std::format("{:.2f}", Angle<double, std::milli>{1.5}) == "1.50mrad");
    CHECK(std::format(L"{}", Angle<double, std::ratio<1>>{1.5}) == L"1.5rad");
}

// ---------------------------------------------------

TEST_CASE("literals", "[units][length]")
{
    using namespace iris::units::meter_literals;

    STATIC_CHECK(std::same_as<decltype(1_nm), iris::units::nanometer<long long>>);
    STATIC_CHECK(std::same_as<decltype(1_um), iris::units::micrometer<long long>>);
    STATIC_CHECK(std::same_as<decltype(1_mm), iris::units::millimeter<long long>>);
    STATIC_CHECK(std::same_as<decltype(1_cm), iris::units::centimeter<long long>>);
    STATIC_CHECK(std::same_as<decltype(1_m), meter<long long>>);
    STATIC_CHECK(std::same_as<decltype(1_km), kilometer<long long>>);

    STATIC_CHECK(std::same_as<decltype(1.5_nm), iris::units::nanometer<double>>);
    STATIC_CHECK(std::same_as<decltype(1.5_um), iris::units::micrometer<double>>);
    STATIC_CHECK(std::same_as<decltype(1.5_mm), iris::units::millimeter<double>>);
    STATIC_CHECK(std::same_as<decltype(1.5_cm), iris::units::centimeter<double>>);
    STATIC_CHECK(std::same_as<decltype(1.5_m), meter<double>>);
    STATIC_CHECK(std::same_as<decltype(1.5_km), kilometer<double>>);

    STATIC_CHECK(1_um == 1000_nm);
    STATIC_CHECK(1_mm == 1000_um);
    STATIC_CHECK(1_cm == 10_mm);
    STATIC_CHECK(1_m == 100_cm);
    STATIC_CHECK(1_km == 1000_m);
    STATIC_CHECK(1.5_km == 1500_m);
    STATIC_CHECK(1_m - 2_m < 0_m);

    {
        constexpr iris::units::centimeter<int> cm = 10_cm;
        STATIC_CHECK(cm.value == 10);
    }
    {
        constexpr iris::units::centimeter<float> cm = 1.5_cm;
        STATIC_CHECK(cm.value == 1.5f);
    }

    STATIC_CHECK(valid_meter_literal<9'223'372'036'854'775'807ULL>);
    STATIC_CHECK(!valid_meter_literal<9'223'372'036'854'775'808ULL>);
}

TEST_CASE("unit symbol", "[units][length]")
{
    using iris::units::unit_symbol_v;

    STATIC_CHECK(unit_symbol_v<iris::units::nanometer<int>> == "nm");
    STATIC_CHECK(unit_symbol_v<iris::units::micrometer<int>> == "um");
    STATIC_CHECK(unit_symbol_v<iris::units::millimeter<int>> == "mm");
    STATIC_CHECK(unit_symbol_v<iris::units::centimeter<int>> == "cm");
    STATIC_CHECK(unit_symbol_v<meter<int>> == "m");
    STATIC_CHECK(unit_symbol_v<kilometer<int>> == "km");

    STATIC_CHECK(unit_symbol_v<meter<int, std::atto>> == "am");
    STATIC_CHECK(unit_symbol_v<meter<int, std::femto>> == "fm");
    STATIC_CHECK(unit_symbol_v<meter<int, std::pico>> == "pm");
    STATIC_CHECK(unit_symbol_v<meter<int, std::deci>> == "dm");
    STATIC_CHECK(unit_symbol_v<meter<int, std::deca>> == "dam");
    STATIC_CHECK(unit_symbol_v<meter<int, std::hecto>> == "hm");
    STATIC_CHECK(unit_symbol_v<meter<int, std::mega>> == "Mm");
    STATIC_CHECK(unit_symbol_v<meter<int, std::giga>> == "Gm");
    STATIC_CHECK(unit_symbol_v<meter<int, std::tera>> == "Tm");
    STATIC_CHECK(unit_symbol_v<meter<int, std::peta>> == "Pm");
    STATIC_CHECK(unit_symbol_v<meter<int, std::exa>> == "Em");
    STATIC_CHECK(unit_symbol_v<meter<int, std::deca>, wchar_t> == L"dam");
}

TEST_CASE("format", "[units][length]")
{
    using namespace iris::units::meter_literals;

    STATIC_CHECK(std::formattable<meter<double>, char>);
    STATIC_CHECK(std::formattable<meter<double>, wchar_t>);

    CHECK(std::format("{}", 5_nm) == "5nm");
    CHECK(std::format("{}", 5_um) == "5um");
    CHECK(std::format("{}", 5_mm) == "5mm");
    CHECK(std::format("{}", 5_cm) == "5cm");
    CHECK(std::format("{}", 5_m) == "5m");
    CHECK(std::format("{}", -5_km) == "-5km");
    CHECK(std::format("{}", meter<int, std::ratio<10, 10'000>>{5}) == "5mm");

    CHECK(std::format("{:.2f}", 1.5_km) == "1.50km");
    CHECK(std::format(L"{:.1f}", 1.5_cm) == L"1.5cm");

    CHECK(std::format("{:6}|", 5_m) == "    5m|");
    CHECK(std::format("{:>6}|", 5_m) == "    5m|");
    CHECK(std::format("{:<6}|", 5_m) == "5m    |");
    CHECK(std::format("{:^6}|", 5_m) == "  5m  |");
    CHECK(std::format("{:*<6}|", 5_km) == "5km***|");
    CHECK(std::format("{:<<6}|", 5_km) == "5km<<<|");
    CHECK(std::format("{:1}|", 5_km) == "5km|");
    CHECK(std::format(L"{:*^7}|", 5_km) == L"**5km**|");

    CHECK(std::format("{:06}|", 5_m) == "00005m|");
    CHECK(std::format("{:+06}|", 5_m) == "+0005m|");
    CHECK(std::format("{:<06}|", 5_m) == "5m    |");
    CHECK(std::format("{:+8.2f}|", 1.5_km) == " +1.50km|");
    CHECK(std::format("{:#x}", 255_m) == "0xffm");

    CHECK(std::format("{:{}}|", 5_m, 6) == "    5m|");
    CHECK(std::format("{:<{}.{}f}|", 1.5_km, 8, 2) == "1.50km  |");
    CHECK(std::format("{0:{2}.{1}f}|", 1.5_km, 2, 8) == "  1.50km|");
    {
        constexpr auto km = 1.5_km;
        constexpr int negative = -1;
        CHECK_THROWS_AS(std::vformat("{:.2x}", std::make_format_args(km)), std::format_error);
        CHECK_THROWS_AS(std::vformat("{:.}", std::make_format_args(km)), std::format_error);
        CHECK_THROWS_AS(std::vformat("{:{}}", std::make_format_args(km, negative)), std::format_error);
    }

    CHECK(std::format("{}", meter<int, std::ratio<60>>{2}) == "2[60]m");
    CHECK(std::format("{}", meter<int, std::ratio<2, 3>>{2}) == "2[2/3]m");
    CHECK(std::format("{}", mile<int>{2}) == "2[201168/125]m");
    CHECK(std::format(L"{}", meter<int, std::ratio<2, 3>>{2}) == L"2[2/3]m");

    CHECK(std::format("{}", MinPrefMax{1.0_m, 2.0_m, 3.0_m}) == "1m/2m/3m");
}
