#ifndef IRIS_ZZ_UNITS_LENGTH_HPP
#define IRIS_ZZ_UNITS_LENGTH_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/units/format_traits.hpp>
#include <iris/units/ratio_quantity.hpp>

#include <ratio> // IWYU pragma: export
#include <utility>

namespace iris::units {

template<class T, class RatioT = std::ratio<1>>
struct meter /* not final */ : ratio_quantity<T, RatioT>
{
    using ratio_quantity<T, RatioT>::ratio_quantity;
};

template<class T> using nanometer = meter<T, std::nano>;
template<class T> using micrometer = meter<T, std::micro>;
template<class T> using millimeter = meter<T, std::milli>;
template<class T> using centimeter = meter<T, std::centi>;
template<class T> using kilometer = meter<T, std::kilo>;

} // iris::units

IRIS_UNITS_RATIO_QUANTITY(iris::units, meter);

template<class T, class RatioT, class CharT>
struct iris::units::unit_format_traits<iris::units::meter<T, RatioT>, CharT>
{
    static constexpr CharT base_symbol = 'm';
};

namespace iris::units {

namespace detail {

[[nodiscard]] consteval long long checked_literal(unsigned long long value)
{
    return std::in_range<long long>(value) ? static_cast<long long>(value) : throw "integer literal is out of range";
}

} // detail

inline namespace meter_literals {

[[nodiscard]] consteval nanometer<double> operator""_nm(long double value) noexcept { return nanometer<double>(static_cast<double>(value)); }
[[nodiscard]] consteval nanometer<long long> operator""_nm(unsigned long long value) noexcept { return nanometer<long long>(detail::checked_literal(value)); }

[[nodiscard]] consteval micrometer<double> operator""_um(long double value) noexcept { return micrometer<double>(static_cast<double>(value)); }
[[nodiscard]] consteval micrometer<long long> operator""_um(unsigned long long value) noexcept { return micrometer<long long>(detail::checked_literal(value)); }

[[nodiscard]] consteval millimeter<double> operator""_mm(long double value) noexcept { return millimeter<double>(static_cast<double>(value)); }
[[nodiscard]] consteval millimeter<long long> operator""_mm(unsigned long long value) noexcept { return millimeter<long long>(detail::checked_literal(value)); }

[[nodiscard]] consteval centimeter<double> operator""_cm(long double value) noexcept { return centimeter<double>(static_cast<double>(value)); }
[[nodiscard]] consteval centimeter<long long> operator""_cm(unsigned long long value) noexcept { return centimeter<long long>(detail::checked_literal(value)); }

[[nodiscard]] consteval meter<double> operator""_m(long double value) noexcept { return meter<double>(static_cast<double>(value)); }
[[nodiscard]] consteval meter<long long> operator""_m(unsigned long long value) noexcept { return meter<long long>(detail::checked_literal(value)); }

[[nodiscard]] consteval kilometer<double> operator""_km(long double value) noexcept { return kilometer<double>(static_cast<double>(value)); }
[[nodiscard]] consteval kilometer<long long> operator""_km(unsigned long long value) noexcept { return kilometer<long long>(detail::checked_literal(value)); }

} // meter_literals

} // iris::units

#endif
