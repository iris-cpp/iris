// SPDX-License-Identifier: MIT

#include "quantity_test.hpp"

#include <iris/units/cross_family.hpp>
#include <iris/units/length.hpp>
#include <iris/units/min_pref_max.hpp>

#include <concepts>
#include <format>
#include <functional>
#include <limits>
#include <ratio>
#include <type_traits>

using iris::units::centimeter;
using iris::units::kilometer;
using iris::units::meter;
using iris::units::quantity_cast;
using iris::units::quotient_quantity;
using iris::units::quotient_quantity_class;

template<std::floating_point T>
struct Pixel final : iris::units::quantity<T>
{
    using iris::units::quantity<T>::quantity;
};
IRIS_UNITS_QUANTITY(, Pixel);

template<std::floating_point T, class CharT>
struct iris::units::unit_format_traits<Pixel<T>, CharT>
{
    static constexpr CharT base_symbol[] = {'p', 'x', '\0'};
};

template<std::floating_point T>
struct Em final : iris::units::quantity<T>
{
    using iris::units::quantity<T>::quantity;
};
IRIS_UNITS_QUANTITY(, Em);

template<std::floating_point T, class CharT>
struct iris::units::unit_format_traits<Em<T>, CharT>
{
    static constexpr CharT base_symbol[] = {'e', 'm', '\0'};
};

template<class T, class RatioT = std::ratio<1>>
struct Second final : iris::units::ratio_quantity<T, RatioT>
{
    using iris::units::ratio_quantity<T, RatioT>::ratio_quantity;
};
IRIS_UNITS_RATIO_QUANTITY(, Second);

template<class T>
using Hour = Second<T, std::ratio<3600>>;

template<iris::units::ordered_linear T>
struct MinPrefMax final : iris::units::min_pref_max<T>
{
    using iris::units::min_pref_max<T>::min_pref_max;
};
IRIS_UNITS_MIN_PREF_MAX(, MinPrefMax);

using PxPerEm = quotient_quantity<Pixel<double>, Em<double>>;
using PxPerM = quotient_quantity<Pixel<double>, meter<double>>;
using PxPerCm = quotient_quantity<Pixel<double>, centimeter<double>>;
using MPerS = quotient_quantity<meter<double>, Second<double>>;
using KmPerH = quotient_quantity<kilometer<double>, Hour<double>>;

template<class Num, class Den>
concept has_quotient_type = requires { typename quotient_quantity<Num, Den>; };

template<class To, class Q>
concept has_quantity_cast = requires(Q const& q) { iris::units::quantity_cast<To>(q); };

// ---------------------------------------------------

TEST_CASE("type traits", "[units][cross_family]")
{
    STATIC_CHECK(quotient_quantity_class<PxPerM>);
    STATIC_CHECK(quotient_quantity_class<PxPerM const&>);
    STATIC_CHECK(!quotient_quantity_class<Pixel<double>>);
    STATIC_CHECK(!quotient_quantity_class<double>);

    STATIC_CHECK(iris::units::unit_class<PxPerM>);
    STATIC_CHECK(iris::units::rank_one_free_module<PxPerM>);
    STATIC_CHECK(iris::units::ordered_linear<PxPerM>);
    STATIC_CHECK(std::is_trivially_copyable_v<PxPerM>);
    STATIC_CHECK(sizeof(PxPerM) == sizeof(double));

    STATIC_CHECK(has_quotient_type<Pixel<double>, meter<double>>);
    STATIC_CHECK(!has_quotient_type<Pixel<double>, meter<float>>);
    STATIC_CHECK(!has_quotient_type<meter<int>, Second<int>>);
    STATIC_CHECK(!has_quotient_type<meter<double>, kilometer<double>>);
    STATIC_CHECK(!has_quotient_type<Pixel<double> const, meter<double>>);
    STATIC_CHECK(!has_quotient_type<Pixel<double>, double>);
    STATIC_CHECK(!has_quotient_type<MPerS, Second<double>>);
    STATIC_CHECK(!has_quotient_type<Pixel<double>, PxPerM>);
}

TEST_CASE("A / B", "[units][cross_family]")
{
    {
        constexpr auto q = Pixel{4600.0} / meter{1};
        STATIC_CHECK(std::same_as<decltype(q), PxPerM const>);
        STATIC_CHECK(q.value == 4600.0);
    }
    {
        constexpr auto q = kilometer<int>{36} / Hour<float>{2.0f};
        STATIC_CHECK(std::same_as<decltype(q), quotient_quantity<kilometer<float>, Hour<float>> const>);
        STATIC_CHECK(q.value == 18.0f);
    }

    STATIC_CHECK(!has_divide<meter<int>, Second<int>>);
    STATIC_CHECK(!has_divide<Count<int>, meter<double>>);
    STATIC_CHECK(!has_divide<Pixel<double>, MinPrefMax<double>>);
    STATIC_CHECK(std::same_as<decltype(meter<int>{} / kilometer<int>{}), int>);
}

TEST_CASE("application", "[units][cross_family]")
{
    constexpr auto px_per_m = Pixel{4600.0} / meter{1.0};
    constexpr auto px_per_em = Pixel{16.0f} / Em{1.0f};

    STATIC_CHECK(std::same_as<decltype(px_per_m * centimeter<int>{}), Pixel<double>>);
    STATIC_CHECK(std::same_as<decltype(centimeter<int>{} * px_per_m), Pixel<double>>);
    STATIC_CHECK((px_per_m * centimeter<int>{150}).value == 6900.0);
    STATIC_CHECK((centimeter<int>{-50} * px_per_m).value == -2300.0);

    STATIC_CHECK(std::same_as<decltype(px_per_em * Em<float>{}), Pixel<float>>);
    STATIC_CHECK(std::same_as<decltype(px_per_em * Em<double>{}), Pixel<double>>);
    STATIC_CHECK((Em{0.5} * px_per_em).value == 8.0);

    STATIC_CHECK(std::same_as<decltype(Pixel<double>{} / px_per_em), Em<double>>);
    STATIC_CHECK((Pixel{8.0} / px_per_em).value == 0.5);
    STATIC_CHECK((Pixel{2300.0} / px_per_m).value == 0.5);

    STATIC_CHECK(std::same_as<decltype(meter<int>{} / KmPerH{}), Hour<double>>);
    STATIC_CHECK((meter<int>{18'000} / KmPerH{36.0}).value == 0.5);
    STATIC_CHECK((KmPerH{36.0} * Second<int>{1800}).value == 18.0);

    STATIC_CHECK(!has_multiply<Pixel<double>, PxPerEm>);
    STATIC_CHECK(!has_multiply<PxPerEm, Pixel<double>>);
    STATIC_CHECK(!has_multiply<PxPerEm, meter<double>>);
    STATIC_CHECK(!has_divide<Em<double>, PxPerEm>);
    STATIC_CHECK(!has_divide<PxPerEm, Em<double>>);
    STATIC_CHECK(!has_divide<PxPerEm, meter<double>>);
    STATIC_CHECK(!has_multiply<PxPerEm, MinPrefMax<Em<double>>>);
}

TEST_CASE("inverse", "[units][cross_family]")
{
    constexpr auto em_per_px = 1 / PxPerEm{16.0};
    STATIC_CHECK(std::same_as<decltype(em_per_px), quotient_quantity<Em<double>, Pixel<double>> const>);
    STATIC_CHECK(em_per_px.value == 0.0625);
    STATIC_CHECK((8.0f / PxPerEm{16.0}).value == 0.5);

    STATIC_CHECK(!has_divide<bool, PxPerEm>);
}

TEST_CASE("composition", "[units][cross_family]")
{
    constexpr PxPerM px_per_m{4600.0};
    constexpr PxPerEm px_per_em{16.0};
    constexpr auto em_per_px = 1 / px_per_em;
    using EmPerM = quotient_quantity<Em<double>, meter<double>>;

    STATIC_CHECK(std::same_as<decltype(em_per_px * px_per_m), EmPerM>);
    STATIC_CHECK(std::same_as<decltype(px_per_m * em_per_px), EmPerM>);
    STATIC_CHECK((em_per_px * px_per_m).value == 287.5);
    STATIC_CHECK((px_per_m * em_per_px).value == 287.5);
    STATIC_CHECK(std::same_as<decltype(PxPerCm{} * KmPerH{}), quotient_quantity<Pixel<double>, Hour<double>>>);
    STATIC_CHECK((PxPerCm{0.5} * KmPerH{2.0}).value == 100'000.0);

    // common numerator
    STATIC_CHECK(std::same_as<decltype(px_per_m / px_per_em), EmPerM>);
    STATIC_CHECK((px_per_m / px_per_em).value == 287.5);

    // common denominator
    {
        constexpr quotient_quantity<Em<double>, centimeter<double>> em_per_cm{2.0};
        STATIC_CHECK(std::same_as<decltype(px_per_m / em_per_cm), PxPerEm>);
        STATIC_CHECK((px_per_m / em_per_cm).value == 23.0);
    }

    // cancellation
    STATIC_CHECK(std::same_as<decltype(px_per_em * em_per_px), double>);
    STATIC_CHECK(px_per_em * em_per_px == 1.0);
    STATIC_CHECK(PxPerCm{46.0} * (meter{1.0} / Pixel{4600.0}) == 1.0);
    STATIC_CHECK(std::same_as<decltype(PxPerCm{} / px_per_m), double>);
    STATIC_CHECK(PxPerCm{92.0} / px_per_m == 2.0);

    // different value types
    {
        constexpr quotient_quantity<Pixel<float>, Em<float>> px_per_em_f{20.0f};
        STATIC_CHECK(std::same_as<decltype(px_per_m / px_per_em_f), EmPerM>);
        STATIC_CHECK((px_per_m / px_per_em_f).value == 230.0);
    }

    STATIC_CHECK(!has_multiply<PxPerM, PxPerEm>);
    STATIC_CHECK(!has_multiply<PxPerEm, MPerS>);
    STATIC_CHECK(!has_divide<PxPerEm, MPerS>);
    STATIC_CHECK(!has_divide<PxPerEm, quotient_quantity<Em<double>, Pixel<double>>>);
}

TEST_CASE("common type", "[units][cross_family]")
{
    using PxPerCm_f = quotient_quantity<Pixel<float>, centimeter<float>>;

    STATIC_CHECK(std::same_as<std::common_type_t<PxPerM, PxPerM>, PxPerM>);
    STATIC_CHECK(std::same_as<std::common_type_t<PxPerCm_f, PxPerCm>, PxPerCm>);
    STATIC_CHECK(std::same_as<std::common_type_t<PxPerCm, PxPerM>, PxPerCm>);
    STATIC_CHECK(std::same_as<std::common_type_t<PxPerM, PxPerCm>, PxPerCm>);
    STATIC_CHECK(std::same_as<std::common_type_t<KmPerH, MPerS>, MPerS>);
    STATIC_CHECK(std::same_as<iris::units::common_unit_t<PxPerCm_f, PxPerCm>, PxPerCm>);

    STATIC_CHECK(!has_common_type<PxPerM, PxPerEm>);
    STATIC_CHECK(!has_common_type<PxPerM, MPerS>);
    STATIC_CHECK(!has_common_type<PxPerM, Pixel<double>>);
    STATIC_CHECK(!has_common_type<PxPerM, double>);
}

TEST_CASE("conversion", "[units][cross_family]")
{
    {
        constexpr PxPerCm q = PxPerM{4600.0};
        STATIC_CHECK(q.value == 46.0);
    }
    {
        constexpr MPerS q = KmPerH{36.0};
        STATIC_CHECK(q.value == 10.0);
    }
    {
        constexpr quotient_quantity<Pixel<float>, meter<float>> q = PxPerM{4600.0};
        STATIC_CHECK(q.value == 4600.0f);
    }

    STATIC_CHECK(quantity_cast<MPerS>(KmPerH{36.0}).value == 10.0);
    STATIC_CHECK(std::same_as<
        decltype(quantity_cast<float>(PxPerCm{})),
        quotient_quantity<Pixel<float>, centimeter<float>>
    >);

    STATIC_CHECK(!std::is_convertible_v<double, PxPerM>);
    STATIC_CHECK(!std::is_convertible_v<PxPerM, double>);
    STATIC_CHECK(!std::is_constructible_v<PxPerM, PxPerEm>);
    STATIC_CHECK(!std::is_constructible_v<PxPerEm, quotient_quantity<Em<double>, Pixel<double>>>);

    STATIC_CHECK(!has_quantity_cast<PxPerEm, PxPerM>);
    STATIC_CHECK(!has_quantity_cast<Pixel<double>, PxPerM>);
    STATIC_CHECK(!has_quantity_cast<int, PxPerM>);

    using AmPerS = quotient_quantity<meter<double, std::atto>, Second<double>>;
    using EmPerS = quotient_quantity<meter<double, std::exa>, Second<double>>;
    STATIC_CHECK(!std::is_convertible_v<AmPerS, EmPerS>);
    STATIC_CHECK(!has_equal<AmPerS, EmPerS>);
}

TEST_CASE("quantity operations", "[units][cross_family]")
{
    STATIC_CHECK(PxPerCm{46.0} == PxPerM{4600.0});
    STATIC_CHECK(KmPerH{36.0} > MPerS{9.0});
    STATIC_CHECK(KmPerH{36.0} < MPerS{11.0});

    STATIC_CHECK(std::same_as<decltype(PxPerCm{} + PxPerM{}), PxPerCm>);
    STATIC_CHECK((PxPerCm{1.0} + PxPerM{100.0}).value == 2.0);
    STATIC_CHECK((MPerS{12.0} - KmPerH{36.0}).value == 2.0);
    STATIC_CHECK((-PxPerM{2.0}).value == -2.0);

    STATIC_CHECK(std::same_as<decltype(2 * PxPerM{}), PxPerM>);
    STATIC_CHECK((2 * PxPerM{3.0}).value == 6.0);
    STATIC_CHECK((PxPerM{3.0} / 2).value == 1.5);

    STATIC_CHECK(iris::units::max(KmPerH{36.0}, MPerS{9.0}).value == 10.0);
    STATIC_CHECK(iris::units::clamp(MPerS{20.0}, MPerS{0.0}, KmPerH{36.0}).value == 10.0);
    CHECK(iris::units::abs(PxPerM{-2.0}).value == 2.0);
    CHECK(iris::units::lerp(PxPerM{0.0}, PxPerM{4.0}, 0.25).value == 1.0);

    {
        MPerS v{1.0};
        MPerS& ref = (v += KmPerH{36.0});
        CHECK(&ref == &v);
        CHECK(v.value == 11.0);
        v *= 2;
        CHECK(v.value == 22.0);
    }

    CHECK(std::hash<PxPerM>{}(PxPerM{3.14}) == std::hash<double>{}(3.14));

    STATIC_CHECK(!has_plus<PxPerM, PxPerEm>);
    STATIC_CHECK(!has_plus<PxPerM, Pixel<double>>);
    STATIC_CHECK(!has_plus<PxPerM, double>);
    STATIC_CHECK(!has_equal<PxPerM, PxPerEm>);
    STATIC_CHECK(!has_less<PxPerM, double>);
    STATIC_CHECK(!has_modulo<PxPerM, PxPerM>);
}

TEST_CASE("numeric_limits", "[units][cross_family]")
{
    using limits = std::numeric_limits<PxPerM>;

    STATIC_CHECK(limits::is_specialized);
    STATIC_CHECK(std::same_as<decltype(limits::max()), PxPerM>);
    STATIC_CHECK(limits::max().value == std::numeric_limits<double>::max());
    STATIC_CHECK(limits::lowest().value == std::numeric_limits<double>::lowest());
    STATIC_CHECK(std::numeric_limits<PxPerM const>::max() == limits::max());
}

TEST_CASE("format", "[units][cross_family]")
{
    using iris::units::has_unit_symbol;
    using iris::units::unit_symbol_v;

    STATIC_CHECK(unit_symbol_v<PxPerM> == "px/m");
    STATIC_CHECK(unit_symbol_v<PxPerCm> == "px/cm");
    STATIC_CHECK(unit_symbol_v<PxPerCm, wchar_t> == L"px/cm");
    STATIC_CHECK(!has_unit_symbol<MPerS>);

    CHECK(std::format("{}", PxPerM{4600.0}) == "4600px/m");
    CHECK(std::format("{:.1f}", PxPerEm{16.0}) == "16.0px/em");
    CHECK(std::format("{}", MPerS{1.5}) == "1.5");
}
