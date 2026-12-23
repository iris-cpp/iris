#ifndef IRIS_ZZ_ENUM_OSTREAM_HPP
#define IRIS_ZZ_ENUM_OSTREAM_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/enum/enum.hpp>

#include <concepts>
#include <ostream> // IWYU pragma: keep
#include <string>
#include <utility>

namespace iris {

inline namespace enum_operators {

template<Enum T>
std::ostream& operator<<(std::ostream& os, T const& val)
{
    using std::to_string;

    if constexpr (requires {
        { os << to_string(val) } -> std::convertible_to<std::ostream&>;
    }) {
        return os << to_string(val);
    } else {
        return os << std::to_underlying(val);
    }
}

} // enum_operators

} // iris

#endif
