// SPDX-License-Identifier: MIT

#include "quantity_test.hpp"

#include <iris/units/length.hpp>
#include <iris/units/quantity.hpp>
#include <iris/units/ratio_quantity.hpp>

#include <compare>
#include <concepts>
#include <functional>
#include <limits>
#include <ratio>
#include <type_traits>

#include <cstddef> // IWYU pragma: keep
#include <cstdint>

using iris::units::quantity_cast;

using iris::units::nanometer;
using iris::units::millimeter;
using iris::units::meter;
using iris::units::kilometer;

using namespace iris::units::meter_literals;

template<class T>
using mile = meter<T, std::ratio<1'609'344, 1'000>>;

template<class T>
struct Tick final : iris::units::quantity<T>
{
    using iris::units::quantity<T>::quantity;
};
IRIS_UNITS_QUANTITY(, Tick);

template<class T, class RatioT>
    requires (sizeof(T) <= 4)
struct Altitude final : iris::units::ratio_quantity<T, RatioT>
{
    using iris::units::ratio_quantity<T, RatioT>::ratio_quantity;
};
IRIS_UNITS_RATIO_QUANTITY(, Altitude);

template<class T>
using limits = std::numeric_limits<T>;

template<class From, class To>
concept explicitly_convertible_to = std::constructible_from<To, From>;

template<class From, class To>
concept brace_convertible_to = requires(From from) { To{from}; };

template<auto From, class To>
concept constant_brace_convertible_to = requires { typename std::bool_constant<(static_cast<void>(To{From}), true)>; };

template<auto From, class To>
concept constant_convertible_to = requires { typename std::bool_constant<(static_cast<void>(static_cast<To>(From)), true)>; };

template<class To, auto From>
concept constant_castable = requires { typename std::bool_constant<(static_cast<void>(quantity_cast<To>(From)), true)>; };

template<auto Q>
concept constant_negatable = requires { typename std::bool_constant<(static_cast<void>(-Q), true)>; };

template<class Q>
consteval Q incremented(Q q) { return ++q; }

template<class Q>
consteval Q decremented(Q q) { return --q; }

template<auto Q>
concept constant_incrementable = requires { typename std::bool_constant<(static_cast<void>(incremented(Q)), true)>; };

template<auto Q>
concept constant_decrementable = requires { typename std::bool_constant<(static_cast<void>(decremented(Q)), true)>; };

template<auto A, auto B>
concept constant_addable = requires { typename std::bool_constant<(static_cast<void>(A + B), true)>; };

template<auto A, auto B>
concept constant_subtractable = requires { typename std::bool_constant<(static_cast<void>(A - B), true)>; };

template<auto A, auto B>
concept constant_multipliable = requires { typename std::bool_constant<(static_cast<void>(A * B), true)>; };

template<auto A, auto B>
concept constant_divisible = requires { typename std::bool_constant<(static_cast<void>(A / B), true)>; };

template<auto A, auto B>
concept constant_has_modulo = requires { typename std::bool_constant<(static_cast<void>(A % B), true)>; };

template<auto Q>
concept constant_has_abs = requires { typename std::bool_constant<(static_cast<void>(abs(Q)), true)>; };

template<auto A, auto B, class Comp>
concept constant_has_min = requires { typename std::bool_constant<(static_cast<void>(iris::units::min(A, B, Comp{})), true)>; };

// ---------------------------------------------------

TEST_CASE("construction from a number", "[units][conversion_rules]")
{
    STATIC_CHECK(!std::convertible_to<int, meter<int>>);
    STATIC_CHECK(explicitly_convertible_to<int, meter<int>>);
    STATIC_CHECK(explicitly_convertible_to<int, meter<double>>);
    STATIC_CHECK(!explicitly_convertible_to<double, meter<int>>);

    STATIC_CHECK(explicitly_convertible_to<std::size_t, meter<int>>);
    STATIC_CHECK(!brace_convertible_to<std::size_t, meter<int>>);
    STATIC_CHECK(constant_brace_convertible_to<7, meter<unsigned>>);
    STATIC_CHECK(!constant_brace_convertible_to<-1, meter<unsigned>>);
}

TEST_CASE("implicit conversion: value type", "[units][conversion_rules]")
{
    STATIC_CHECK(std::convertible_to<Tick<int>, Tick<long long>>);
    STATIC_CHECK(std::convertible_to<Tick<long long>, Tick<int>>);
    STATIC_CHECK(std::convertible_to<Tick<unsigned long long>, Tick<unsigned>>);

    STATIC_CHECK(std::convertible_to<Tick<int>, Tick<float>>);
    STATIC_CHECK(std::convertible_to<Tick<unsigned>, Tick<double>>);
    STATIC_CHECK(std::convertible_to<Tick<double>, Tick<float>>);

    STATIC_CHECK(!explicitly_convertible_to<Tick<double>, Tick<int>>);

    {
        constexpr Tick<double> t = Tick<int>{3};
        STATIC_CHECK(t.value == 3.0);
    }
    {
        constexpr meter<int> m = 10_m;
        STATIC_CHECK(m.value == 10);
    }
    {
        constexpr meter<float> m = 1.5_m;
        STATIC_CHECK(m.value == 1.5f);
    }
}

TEST_CASE("implicit conversion: signedness", "[units][conversion_rules]")
{
    STATIC_CHECK(!explicitly_convertible_to<Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!explicitly_convertible_to<Tick<unsigned>, Tick<int>>);
    STATIC_CHECK(!explicitly_convertible_to<Tick<unsigned>, Tick<long long>>);
    STATIC_CHECK(!explicitly_convertible_to<kilometer<unsigned>, meter<long long>>);
    STATIC_CHECK(!explicitly_convertible_to<decltype(5_m), meter<unsigned>>);
}

TEST_CASE("implicit conversion: ratio", "[units][conversion_rules]")
{
    STATIC_CHECK(std::convertible_to<kilometer<int>, meter<int>>);
    STATIC_CHECK(!explicitly_convertible_to<meter<int>, kilometer<int>>);
    STATIC_CHECK(!explicitly_convertible_to<mile<int>, meter<int>>);

    STATIC_CHECK(std::convertible_to<meter<int>, kilometer<double>>);
    STATIC_CHECK(std::convertible_to<mile<int>, meter<double>>);
    STATIC_CHECK(!explicitly_convertible_to<kilometer<double>, meter<int>>);

    {
        constexpr meter<int> m = 3_km;
        STATIC_CHECK(m.value == 3'000);
    }
    {
        constexpr kilometer<double> km = 1'500_m;
        STATIC_CHECK(km.value == 1.5);
    }
}

TEST_CASE("implicit conversion: factor out of range of the value type", "[units][conversion_rules]")
{
    STATIC_CHECK(std::convertible_to<meter<int, std::ratio<2'147'483'647>>, meter<int>>);
    STATIC_CHECK(!explicitly_convertible_to<meter<int, std::ratio<2'147'483'648>>, meter<int>>);
    STATIC_CHECK(std::convertible_to<meter<int, std::ratio<2'147'483'648>>, meter<long long>>);
    STATIC_CHECK(std::convertible_to<meter<int, std::ratio<2'147'483'648>>, meter<double>>);

    STATIC_CHECK(std::convertible_to<meter<int>, nanometer<int>>);
    STATIC_CHECK(!explicitly_convertible_to<kilometer<int>, nanometer<int>>);
    STATIC_CHECK(!explicitly_convertible_to<kilometer<long long>, nanometer<int>>);
    STATIC_CHECK(!explicitly_convertible_to<kilometer<short>, millimeter<short>>);
}

TEST_CASE("implicit conversion: value out of range", "[units][conversion_rules]")
{
    STATIC_CHECK(constant_convertible_to<Tick<long long>{2'147'483'647}, Tick<int>>);
    STATIC_CHECK(!constant_convertible_to<Tick<long long>{2'147'483'648}, Tick<int>>);
    STATIC_CHECK(!constant_convertible_to<Tick<unsigned long long>{4'294'967'296}, Tick<unsigned>>);

    STATIC_CHECK(constant_convertible_to<2_m, nanometer<int>>);
    STATIC_CHECK(!constant_convertible_to<3_m, nanometer<int>>);
    STATIC_CHECK(!constant_convertible_to<-3_m, nanometer<int>>);
    STATIC_CHECK(!constant_convertible_to<9'223'373_km, nanometer<long long>>);
}

TEST_CASE("quantity_cast: truncation", "[units][conversion_rules]")
{
    STATIC_CHECK(quantity_cast<int>(Tick<double>{2.75}) == Tick<int>{2});
    STATIC_CHECK(quantity_cast<int>(Tick<double>{-2.75}) == Tick<int>{-2});
    STATIC_CHECK(quantity_cast<kilometer<int>>(1'999_m) == kilometer<int>{1});
    STATIC_CHECK(quantity_cast<kilometer<int>>(-1'999_m) == kilometer<int>{-1});
    STATIC_CHECK(quantity_cast<kilometer<int>>(nanometer<int>{2'000'000'000}) == kilometer<int>{0});
    STATIC_CHECK(quantity_cast<int, std::kilo>(-1'999.0_m) == kilometer<int>{-1});
    STATIC_CHECK(quantity_cast<double, std::kilo>(1'500_m) == 1.5_km);
}

TEST_CASE("quantity_cast: signedness", "[units][conversion_rules]")
{
    STATIC_CHECK(quantity_cast<unsigned>(Tick<int>{3}) == Tick<unsigned>{3});
    STATIC_CHECK(quantity_cast<meter<unsigned>>(kilometer<int>{3}) == meter<unsigned>{3'000});

    STATIC_CHECK(quantity_cast<kilometer<unsigned>>(-1_m) == kilometer<unsigned>{0});
    STATIC_CHECK(quantity_cast<kilometer<unsigned long long>>(-1_m) == kilometer<unsigned long long>{0});
}

TEST_CASE("quantity_cast: out of range", "[units][conversion_rules]")
{
    STATIC_CHECK(!has_quantity_cast<nanometer<int>, kilometer<int>>);
    STATIC_CHECK(quantity_cast<nanometer<int>>(kilometer<double>{1.0 / 1'024}) == nanometer<int>{976'562'500});

    STATIC_CHECK(constant_castable<unsigned, Tick<int>{1}>);
    STATIC_CHECK(!constant_castable<unsigned, Tick<int>{-1}>);
    STATIC_CHECK(constant_castable<int, Tick<unsigned>{2'147'483'647}>);
    STATIC_CHECK(!constant_castable<int, Tick<unsigned>{2'147'483'648}>);
    STATIC_CHECK(constant_castable<int, Tick<double>{2'147'483'647.5}>);
    STATIC_CHECK(!constant_castable<int, Tick<double>{2'147'483'648.0}>);
    STATIC_CHECK(!constant_castable<int, limits<Tick<double>>::quiet_NaN()>);
    STATIC_CHECK(constant_castable<nanometer<int>, 2_m>);
    STATIC_CHECK(!constant_castable<nanometer<int>, 3_m>);
    STATIC_CHECK(!constant_castable<kilometer<unsigned>, -1'000_m>);
}

TEST_CASE("quantity_cast: from float", "[units][conversion_rules]")
{
    STATIC_CHECK(quantity_cast<nanometer<long long>>(kilometer<float>{1.0f}) == 1'000'000'000'000_nm);

    STATIC_CHECK(constant_castable<meter<int>, meter<float, std::ratio<2'147'483'647>>{1.0f}>);
    STATIC_CHECK(!constant_castable<meter<int>, meter<float, std::ratio<2'147'483'649>>{-1.0f}>);
}

// ---------------------------------------------------

TEST_CASE("common type: same ratio", "[units][conversion_rules]")
{
    STATIC_CHECK(std::same_as<std::common_type_t<Tick<short>, Tick<short>>, Tick<short>>);
    STATIC_CHECK(std::same_as<std::common_type_t<Tick<int>, Tick<long long>>, Tick<long long>>);
    STATIC_CHECK(std::same_as<std::common_type_t<Tick<int>, Tick<float>>, Tick<float>>);
    STATIC_CHECK(std::same_as<std::common_type_t<Tick<float>, Tick<double>>, Tick<double>>);

    STATIC_CHECK(std::same_as<std::common_type_t<Tick<signed char>, Tick<short>>, Tick<int>>);
    STATIC_CHECK(std::same_as<std::common_type_t<Tick<unsigned char>, Tick<unsigned short>>, Tick<unsigned>>);

    STATIC_CHECK(std::same_as<std::common_type_t<meter<int>, meter<int, std::ratio<2, 2>>>, meter<int>>);

    STATIC_CHECK(std::common_with<Tick<int>, Tick<long long>>);
    STATIC_CHECK(std::common_with<Tick<unsigned char>, Tick<unsigned short>>);
}

TEST_CASE("common type: different ratios", "[units][conversion_rules]")
{
    STATIC_CHECK(std::same_as<std::common_type_t<kilometer<int>, millimeter<int>>, millimeter<long long>>);
    STATIC_CHECK(std::same_as<std::common_type_t<kilometer<short>, meter<short>>, meter<long long>>);
    STATIC_CHECK(std::same_as<std::common_type_t<kilometer<unsigned>, meter<unsigned>>, meter<unsigned long long>>);

    STATIC_CHECK(std::same_as<std::common_type_t<kilometer<int>, meter<float>>, meter<float>>);
    STATIC_CHECK(std::same_as<std::common_type_t<kilometer<double>, meter<int>>, meter<double>>);

    STATIC_CHECK(std::same_as<
        std::common_type_t<kilometer<int>, mile<int>>,
        meter<long long, std::ratio<8, 125>>
    >);

    STATIC_CHECK(std::same_as<std::common_type_t<kilometer<std::int64_t>, meter<int>>, meter<std::int64_t>>);
    STATIC_CHECK(std::same_as<std::common_type_t<kilometer<std::uint64_t>, meter<unsigned>>, meter<std::uint64_t>>);
}

TEST_CASE("common type: widened type not supported by the unit", "[units][conversion_rules]")
{
    using A = Altitude<int, std::ratio<1>>;
    using B = Altitude<int, std::kilo>;
    STATIC_CHECK(std::convertible_to<B, A>);
    STATIC_CHECK(!has_common_type<A, B>);
    STATIC_CHECK(!has_plus<A, B>);
    STATIC_CHECK(!has_less<A, B>);
}

TEST_CASE("common type: mixed signedness", "[units][conversion_rules]")
{
    STATIC_CHECK(!has_common_type<Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!has_common_type<Tick<unsigned>, Tick<long long>>);
    STATIC_CHECK(!has_common_type<kilometer<int>, meter<unsigned>>);
    STATIC_CHECK(std::same_as<std::common_type_t<Tick<unsigned>, Tick<double>>, Tick<double>>);

    STATIC_CHECK(!has_equal<Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!has_less<Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!has_plus<Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!has_minus<Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!has_divide<Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!has_modulo<Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!has_plus_assign<Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!has_min<Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!has_max<Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!has_midpoint<Tick<int>, Tick<unsigned>>);

    STATIC_CHECK(!has_clamp<Tick<int>, Tick<int>, Tick<unsigned>>);
    STATIC_CHECK(!has_clamp<Tick<int>, Tick<unsigned>, Tick<unsigned>>);
}

TEST_CASE("factor not representable by std::ratio", "[units][conversion_rules]")
{
    STATIC_CHECK(!explicitly_convertible_to<meter<double, std::exa>, meter<double, std::atto>>);
    STATIC_CHECK(!has_quantity_cast<meter<double, std::atto>, meter<double, std::exa>>);
    STATIC_CHECK(!has_common_type<meter<double, std::exa>, meter<double, std::atto>>);
    STATIC_CHECK(!has_common_type<meter<int, std::exa>, meter<int, std::atto>>);
    STATIC_CHECK(!has_equal<meter<double, std::exa>, meter<double, std::atto>>);
}

// ---------------------------------------------------

TEST_CASE("comparison", "[units][conversion_rules]")
{
    STATIC_CHECK(1_km == 1'000_m);
    STATIC_CHECK(1_km != 1'001_m);
    STATIC_CHECK(999_m < 1_km);
    STATIC_CHECK(1.5_km > 1'499_m);
    STATIC_CHECK(8_km < mile<int>{5});

    STATIC_CHECK(std::same_as<decltype(Tick<int>{} <=> Tick<long long>{}), std::strong_ordering>);
    STATIC_CHECK(std::same_as<decltype(kilometer<int>{} <=> meter<int>{}), std::strong_ordering>);
    STATIC_CHECK(std::same_as<decltype(kilometer<int>{} <=> meter<double>{}), std::partial_ordering>);
}

TEST_CASE("comparison: exact for any integer", "[units][conversion_rules]")
{
    STATIC_CHECK(meter<int>{3} > nanometer<int>{0});
    STATIC_CHECK(meter<int>{-3} < nanometer<int>{0});

    STATIC_CHECK(9'223'372_km < limits<nanometer<long long>>::max());
    STATIC_CHECK(9'223'373_km > limits<nanometer<long long>>::max());
    STATIC_CHECK(-9'223'372_km > limits<nanometer<long long>>::min());
    STATIC_CHECK(-9'223'373_km < limits<nanometer<long long>>::min());
    STATIC_CHECK(limits<kilometer<long long>>::max() > limits<nanometer<long long>>::max());
    STATIC_CHECK(limits<kilometer<long long>>::min() < limits<nanometer<long long>>::min());

    STATIC_CHECK(kilometer<unsigned long long>{18'446'744} < limits<nanometer<unsigned long long>>::max());
    STATIC_CHECK(kilometer<unsigned long long>{18'446'745} > limits<nanometer<unsigned long long>>::max());

    STATIC_CHECK(mile<long long>{5'000'000'000'000'000'000} == kilometer<long long>{8'046'720'000'000'000'000});
    STATIC_CHECK(mile<long long>{5'000'000'000'000'000'000} != kilometer<long long>{8'046'719'999'999'999'999});
    STATIC_CHECK(mile<long long>{5'000'000'000'000'000'000} > kilometer<long long>{8'046'719'999'999'999'999});
}

TEST_CASE("unary minus", "[units][conversion_rules]")
{
    STATIC_CHECK(-Tick<int>{3} == Tick<int>{-3});
    STATIC_CHECK(!has_unary_minus<Tick<unsigned>>);
    STATIC_CHECK(!has_unary_minus<Tick<unsigned short>>);
}

TEST_CASE("addition / subtraction", "[units][conversion_rules]")
{
    STATIC_CHECK(std::same_as<decltype(meter<int>{} + meter<int>{}), meter<int>>);
    STATIC_CHECK(std::same_as<decltype(kilometer<int>{} + millimeter<int>{}), millimeter<long long>>);
    STATIC_CHECK(std::same_as<decltype(meter<int>{} - kilometer<double>{}), meter<double>>);

    STATIC_CHECK(1_km + 1_m == 1'001_m);
    STATIC_CHECK(1_m - 1.5_km == -1'499.0_m);
    STATIC_CHECK(kilometer<int>{1} + mile<int>{1} == meter<int, std::ratio<8, 125>>{40'771});
    STATIC_CHECK(Tick<unsigned char>{200} + Tick<unsigned short>{100} == Tick<unsigned>{300});
}

TEST_CASE("addition / subtraction: exact if the result is representable", "[units][conversion_rules]")
{
    STATIC_CHECK((kilometer<int>{2'200} + millimeter<int>{1}).value == 2'200'000'001);
    STATIC_CHECK((meter<int>{3} - nanometer<int>{1}).value == 2'999'999'999);

    STATIC_CHECK((10'000'000_km - 9'000'000'000'000'000'000_nm).value == 1'000'000'000'000'000'000);
    STATIC_CHECK((9'000'000'000'000'000'000_nm - 10'000'000_km).value == -1'000'000'000'000'000'000);
    STATIC_CHECK((-10'000'000_km + 9'000'000'000'000'000'000_nm).value == -1'000'000'000'000'000'000);
}

TEST_CASE("division / modulo", "[units][conversion_rules]")
{
    STATIC_CHECK(std::same_as<decltype(meter<int>{} / meter<int>{1}), int>);
    STATIC_CHECK(std::same_as<decltype(meter<int>{} / millimeter<int>{1}), long long>);
    STATIC_CHECK(std::same_as<decltype(meter<int>{} / millimeter<double>{1.0}), double>);

    STATIC_CHECK(std::same_as<decltype(Tick<int>{} % Tick<long long>{1}), Tick<long long>>);
    STATIC_CHECK(std::same_as<decltype(meter<int>{} % millimeter<int>{1}), millimeter<long long>>);
    STATIC_CHECK(std::same_as<decltype(meter<int>{} % millimeter<double>{}), millimeter<double>>);

    STATIC_CHECK(1_km / 300_m == 3);
    STATIC_CHECK(1_km % 300_m == 100_m);
    STATIC_CHECK(-1_km % 300_m == -100_m);
    STATIC_CHECK(1.5_km / 500_m == 3.0);
    CHECK(1.5_km % 400_m == 300_m);
    CHECK(-1.5_km % 400_m == -300_m);
}

TEST_CASE("division / modulo: exact if the result is representable", "[units][conversion_rules]")
{
    STATIC_CHECK(meter<int>{3} / nanometer<int>{1'000'000'000} == 3);

    STATIC_CHECK(10'000'000_km / 2_nm == 5'000'000'000'000'000'000);
    STATIC_CHECK(-10'000'000_km / 2_nm == -5'000'000'000'000'000'000);
    STATIC_CHECK(1_nm / 10'000'000_km == 0);
    STATIC_CHECK(mile<long long>{5'000'000'000'000'000'000} / 1_km == 8'046'720'000'000'000'000);

    STATIC_CHECK(10'000'000_km % 7_nm == 3_nm);
    STATIC_CHECK(-10'000'000_km % 7_nm == -3_nm);
    STATIC_CHECK(5_nm % 10'000'000_km == 5_nm);

    STATIC_CHECK(kilometer<long long>{8'046'720'000'000'000'001} / mile<long long>{5'000'000'000'000'000'000} == 1);
    STATIC_CHECK(kilometer<long long>{8'046'720'000'000'000'001} % mile<long long>{5'000'000'000'000'000'000} == 1_km);
    STATIC_CHECK(kilometer<long long>{-8'046'720'000'000'000'001} % mile<long long>{5'000'000'000'000'000'000} == -1_km);

    STATIC_CHECK(limits<Tick<int>>::min() % Tick<int>{-1} == Tick<int>{0});
    STATIC_CHECK(limits<Tick<int>>::min() % -1 == Tick<int>{0});
}

TEST_CASE("min / max / clamp", "[units][conversion_rules]")
{
    STATIC_CHECK(std::same_as<decltype(iris::units::min(Tick<int>{}, Tick<double>{})), Tick<double>>);
    STATIC_CHECK(std::same_as<decltype(iris::units::max(kilometer<int>{}, meter<int>{})), meter<long long>>);
    STATIC_CHECK(std::same_as<
        decltype(iris::units::clamp(kilometer<int>{}, millimeter<int>{}, meter<int>{})),
        millimeter<long long>
    >);
    STATIC_CHECK(std::same_as<
        decltype(iris::units::clamp(kilometer<int>{}, millimeter<int>{}, meter<double>{})),
        millimeter<double>
    >);

    STATIC_CHECK(std::same_as<decltype(iris::units::clamp(Tick<double>{}, Tick<int>{}, Tick<unsigned>{})), Tick<double>>);
    STATIC_CHECK(std::same_as<decltype(iris::units::clamp(Tick<int>{}, Tick<double>{}, Tick<unsigned>{})), Tick<double>>);
    STATIC_CHECK(std::same_as<decltype(iris::units::clamp(Tick<int>{}, Tick<unsigned>{}, Tick<double>{})), Tick<double>>);

    STATIC_CHECK(iris::units::min(1_km, 999_m) == 999_m);
    STATIC_CHECK(iris::units::max(1_km, 999_m) == 1_km);
    STATIC_CHECK(iris::units::clamp(Tick<int>{-1}, Tick<unsigned>{0}, Tick<double>{1.5}) == Tick<double>{0.0});
    STATIC_CHECK(iris::units::clamp(2_km, 0_mm, 1.5_m) == 1.5_m);

    // 16'777'217 is not representable in `float`
    STATIC_CHECK(
        iris::units::clamp(Tick<float>{16'777'216.0f}, Tick<int>{16'777'217}, Tick<double>{16'777'218.0}) ==
        Tick<double>{16'777'217.0}
    );
}

TEST_CASE("min / max / clamp: exact if the selected value is representable", "[units][conversion_rules]")
{
    STATIC_CHECK(iris::units::min(10'000'000_km, 1_nm) == 1_nm);
    STATIC_CHECK(iris::units::max(1_nm, -10'000'000_km) == 1_nm);
    STATIC_CHECK(iris::units::clamp(1_nm, -10'000'000_km, 10'000'000_km) == 1_nm);

    STATIC_CHECK(iris::units::min(1_km, 1_nm, std::less<>{}) == 1_nm);
    STATIC_CHECK(constant_has_min<1_km, 1_nm, std::less<>>);
    STATIC_CHECK(!constant_has_min<10'000'000_km, 1_nm, std::less<>>);
}

TEST_CASE("midpoint", "[units][conversion_rules]")
{
    STATIC_CHECK(std::same_as<decltype(iris::units::midpoint(kilometer<int>{}, meter<int>{})), meter<long long>>);
    STATIC_CHECK(iris::units::midpoint(1_km, 0_m) == 500_m);
    STATIC_CHECK(iris::units::midpoint(1_nm, 0_km) == 1_nm);
    STATIC_CHECK(iris::units::midpoint(0_km, 1_nm) == 0_nm);

    STATIC_CHECK(iris::units::midpoint(10'000'000_km, 0_nm) == 5'000'000'000'000'000'000_nm);
    STATIC_CHECK(iris::units::midpoint(10'000'000_km, -10'000'000_km) == 0_km);
}

// ---------------------------------------------------

TEST_CASE("multiplication / division by a number", "[units][conversion_rules]")
{
    STATIC_CHECK(std::same_as<decltype(Tick<short>{} * short{2}), Tick<short>>);
    STATIC_CHECK(std::same_as<decltype(Tick<unsigned char>{} * static_cast<unsigned short>(2)), Tick<unsigned>>);
    STATIC_CHECK(std::same_as<decltype(Tick<int>{} * 2LL), Tick<long long>>);
    STATIC_CHECK(std::same_as<decltype(Tick<int>{} % 2LL), Tick<long long>>);
    STATIC_CHECK(std::same_as<decltype(2.5f * kilometer<int>{}), kilometer<float>>);
    STATIC_CHECK(std::same_as<decltype(kilometer<float>{} / 2.0), kilometer<double>>);

    STATIC_CHECK(kilometer<int>{3} * 2.5 == 7.5_km);
    STATIC_CHECK(kilometer<int>{7} / 2 == 3_km);
    STATIC_CHECK(kilometer<int>{7} % 4 == 3_km);
    CHECK(kilometer<int>{7} % 2.5 == 2_km);
    CHECK(7.5_km % 2 == 1.5_km);
}

TEST_CASE("multiplication / division by a number: signedness", "[units][conversion_rules]")
{
    STATIC_CHECK(!has_multiply<meter<int>, unsigned>);
    STATIC_CHECK(!has_multiply<unsigned, meter<int>>);
    STATIC_CHECK(!has_divide<meter<int>, std::size_t>);
    STATIC_CHECK(!has_modulo<meter<int>, unsigned>);
    STATIC_CHECK(!has_divide<meter<long long>, unsigned>);

    STATIC_CHECK(!has_multiply<meter<unsigned>, int>);
    STATIC_CHECK(!has_multiply<int, meter<unsigned>>);
    STATIC_CHECK(!has_divide<meter<unsigned>, int>);
    STATIC_CHECK(!has_modulo<meter<unsigned>, int>);
    STATIC_CHECK(!has_multiply<meter<unsigned>, long long>);

    STATIC_CHECK(meter<unsigned>{7} * 2u == meter<unsigned>{14});
    STATIC_CHECK(meter<unsigned>{7} * -0.5 == -3.5_m);
}

TEST_CASE("arithmetic: result out of range", "[units][conversion_rules]")
{
    STATIC_CHECK(constant_negatable<limits<Tick<int>>::max()>);
    STATIC_CHECK(!constant_negatable<limits<Tick<int>>::min()>);
    STATIC_CHECK(constant_incrementable<limits<Tick<int>>::min()>);
    STATIC_CHECK(!constant_incrementable<limits<Tick<int>>::max()>);
    STATIC_CHECK(constant_decrementable<Tick<unsigned>{1}>);
    STATIC_CHECK(!constant_decrementable<Tick<unsigned>{0}>);
    STATIC_CHECK(constant_has_abs<Tick<int>{-1}>);
    STATIC_CHECK(!constant_has_abs<limits<Tick<int>>::min()>);

    STATIC_CHECK(constant_addable<Tick<int>{2'000'000'000}, Tick<int>{147'483'647}>);
    STATIC_CHECK(!constant_addable<Tick<int>{2'000'000'000}, Tick<int>{147'483'648}>);
    STATIC_CHECK(!constant_addable<Tick<short>{30'000}, Tick<short>{30'000}>);
    STATIC_CHECK(!constant_addable<limits<Tick<unsigned>>::max(), Tick<unsigned>{1}>);
    STATIC_CHECK(!constant_addable<9'223'372_km, limits<nanometer<long long>>::max()>);

    STATIC_CHECK(constant_subtractable<Tick<unsigned>{5}, Tick<unsigned>{3}>);
    STATIC_CHECK(!constant_subtractable<Tick<unsigned>{3}, Tick<unsigned>{5}>);
    STATIC_CHECK(!constant_subtractable<kilometer<unsigned>{1}, meter<unsigned>{1'001}>);

    STATIC_CHECK(constant_multipliable<Tick<int>{1'000'000'000}, 2>);
    STATIC_CHECK(!constant_multipliable<Tick<int>{2'000'000'000}, 2>);
    STATIC_CHECK(!constant_multipliable<2, Tick<int>{2'000'000'000}>);
    STATIC_CHECK(!constant_multipliable<Tick<unsigned>{4'000'000'000}, 2u>);

    STATIC_CHECK(!constant_multipliable<limits<Tick<long long>>::max(), 2LL>);
    STATIC_CHECK(constant_multipliable<Tick<unsigned long long>{1ull << 62}, 2ull>);
    STATIC_CHECK(!constant_multipliable<Tick<unsigned long long>{1ull << 63}, 2ull>);
    STATIC_CHECK(!constant_multipliable<limits<Tick<unsigned long long>>::max(), limits<unsigned long long>::max()>);

    STATIC_CHECK(constant_divisible<limits<Tick<int>>::max(), -1>);
    STATIC_CHECK(!constant_divisible<limits<Tick<int>>::min(), -1>);
    STATIC_CHECK(!constant_divisible<limits<Tick<int>>::min(), Tick<int>{-1}>);
    STATIC_CHECK(!constant_divisible<10'000'000_km, 1_nm>);
}

TEST_CASE("division / modulo by zero", "[units][conversion_rules]")
{
    STATIC_CHECK(!constant_divisible<Tick<int>{1}, 0>);
    STATIC_CHECK(!constant_divisible<Tick<unsigned>{1}, Tick<unsigned>{0}>);
    STATIC_CHECK(!constant_divisible<1_km, 0_nm>);

    STATIC_CHECK(constant_has_modulo<Tick<int>{1}, 1>);
    STATIC_CHECK(!constant_has_modulo<Tick<int>{1}, 0>);
    STATIC_CHECK(!constant_has_modulo<1_km, 0_nm>);
}

TEST_CASE("compound assignment", "[units][conversion_rules]")
{
    STATIC_CHECK(has_plus_assign<meter<int>, meter<long long>>);
    STATIC_CHECK(has_plus_assign<meter<float>, meter<double>>);
    STATIC_CHECK(!has_plus_assign<meter<int>, meter<double>>);
    STATIC_CHECK(!has_minus_assign<meter<int>, meter<double>>);

    STATIC_CHECK(has_plus_assign<meter<int>, kilometer<int>>);
    STATIC_CHECK(!has_plus_assign<kilometer<int>, meter<int>>);
    STATIC_CHECK(has_plus_assign<kilometer<double>, meter<int>>);

    STATIC_CHECK(has_modulo_assign<meter<int>, kilometer<int>>);
    STATIC_CHECK(!has_modulo_assign<kilometer<int>, meter<int>>);
    STATIC_CHECK(has_modulo_assign<kilometer<double>, meter<int>>);

    STATIC_CHECK(has_multiply_assign<meter<int>, long long>);
    STATIC_CHECK(has_multiply_assign<meter<float>, double>);
    STATIC_CHECK(!has_multiply_assign<meter<int>, double>);
    STATIC_CHECK(!has_divide_assign<meter<int>, double>);
    STATIC_CHECK(!has_modulo_assign<meter<int>, double>);
    STATIC_CHECK(!has_divide_assign<meter<int>, unsigned>);
    STATIC_CHECK(!has_multiply_assign<meter<unsigned>, int>);

    {
        meter<int> m{1};
        meter<int>& ref = (m += 2_km);
        CHECK(&ref == &m);
        CHECK(m == 2'001_m);
    }
    {
        meter<int> m{1};
        m -= 2_km;
        CHECK(m == -1'999_m);
    }
    {
        meter<int> m{2'500};
        m %= 1_km;
        CHECK(m == 500_m);
    }
    {
        meter<int> m{7};
        m *= 2LL;
        CHECK(m == 14_m);
    }
    {
        meter<float> m{3.0f};
        m *= 0.5;
        CHECK(m == 1.5_m);
    }
}

TEST_CASE("compound assignment: right operand out of range of the left", "[units][conversion_rules]")
{
    STATIC_CHECK(has_plus_assign<nanometer<int>, kilometer<int>>);

    {
        nanometer<int> nm{-2'000'000'000};
        nm += meter<int>{4};
        CHECK(nm.value == 2'000'000'000);
    }
    {
        nanometer<int> nm{2'000'000'000};
        nm -= meter<int>{4};
        CHECK(nm.value == -2'000'000'000);
    }
    {
        nanometer<int> nm{5};
        nm %= kilometer<int>{1};
        CHECK(nm.value == 5);
    }
    {
        Tick<int> t{7};
        t /= 4'294'967'296LL;
        CHECK(t.value == 0);
    }
    {
        Tick<int> t{7};
        t %= 4'294'967'296LL;
        CHECK(t.value == 7);
    }
}

// ---------------------------------------------------

#ifdef NDEBUG
TEST_CASE("out of range at runtime: integers wrap around", "[units][conversion_rules]")
{
    CHECK(quantity_cast<nanometer<int>>(3_m).value == -1'294'967'296);
    CHECK((Tick<int>{2'000'000'000} + Tick<int>{2'000'000'000}).value == -294'967'296);
    CHECK((Tick<unsigned>{3} - Tick<unsigned>{5}).value == 4'294'967'294);
    CHECK((9'223'372_km + limits<nanometer<long long>>::max()).value == -36'854'775'809);
    CHECK((limits<Tick<int>>::min() / -1).value == limits<int>::min());
}

TEST_CASE("out of range at runtime: floating point numbers saturate", "[units][conversion_rules]")
{
    CHECK(quantity_cast<int>(Tick<double>{3e9}).value == limits<int>::max());
    CHECK(quantity_cast<int>(Tick<double>{-3e9}).value == limits<int>::min());
    CHECK(quantity_cast<int>(limits<Tick<double>>::infinity()).value == limits<int>::max());
    CHECK(quantity_cast<int>(limits<Tick<double>>::quiet_NaN()).value == 0);

    CHECK(quantity_cast<unsigned>(Tick<double>{-1.0}).value == 0);
    CHECK(quantity_cast<long long>(Tick<float>{1e19f}).value == limits<long long>::max());
    CHECK(quantity_cast<nanometer<int>>(3.0_m).value == limits<int>::max());
}
#endif
