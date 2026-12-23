#ifndef IRIS_ZZ_ALLOY_OSTREAM_HPP
#define IRIS_ZZ_ALLOY_OSTREAM_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/io_fwd.hpp>

#include <iris/alloy/tuple.hpp>

#include <ostream>
#include <type_traits>
#include <utility>

#include <cstddef> // IWYU pragma: keep

namespace iris::alloy {

namespace detail {

template<class IndexSeq>
struct tuple_ostream_impl;

template<std::size_t... Is>
struct tuple_ostream_impl<std::index_sequence<Is...>>
{
    template<class... Ts>
    static constexpr std::ostream& apply(std::ostream& os, tuple<Ts...> const& t)
    {
        os << '(';
        [[maybe_unused]] bool first = true;
        ((std::exchange(first, false) ? os << alloy::get<Is>(t) : os << ", " << alloy::get<Is>(t)), ...);
        os << ')';
        return os;
    }
};

} // detail

template<class... Ts>
    requires std::conjunction_v<req::ADL_ostreamable<Ts>...>
std::ostream& operator<<(std::ostream& os, tuple<Ts...> const& t)
{
    return detail::tuple_ostream_impl<std::make_index_sequence<sizeof...(Ts)>>::apply(os, t);
}

} // iris::alloy

#endif
