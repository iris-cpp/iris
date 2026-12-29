#ifndef IRIS_ZZ_CHRONO_HPP
#define IRIS_ZZ_CHRONO_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/ratio.hpp>
#include <iris/type_traits.hpp>

#include <iris/bits/specialization_of.hpp>

#include <chrono> // IWYU pragma: export

namespace iris {

using std::chrono::duration_cast;

template<numeric_arithmetic ToRepT, positive_ratio ToRatioT, class D>
    requires is_ttp_specialization_of_v<D, std::chrono::duration>
[[nodiscard]] constexpr std::chrono::duration<ToRepT, ToRatioT>
duration_cast(D const& d) noexcept(numeric_arithmetic<typename D::rep>)
{
    return std::chrono::duration_cast<std::chrono::duration<ToRepT, ToRatioT>>(d);
}

template<numeric_arithmetic ToRepT, class D>
    requires is_ttp_specialization_of_v<D, std::chrono::duration>
[[nodiscard]] constexpr std::chrono::duration<ToRepT, typename D::period>
duration_cast(D const& d) noexcept(numeric_arithmetic<typename D::rep>)
{
    return std::chrono::duration_cast<std::chrono::duration<ToRepT, typename D::period>>(d);
}

} // iris

#endif
