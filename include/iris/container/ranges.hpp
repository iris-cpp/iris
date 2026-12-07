#ifndef IRIS_ZZ_CONTAINER_RANGES_HPP
#define IRIS_ZZ_CONTAINER_RANGES_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/ranges.hpp>

#include <iterator>
#include <ranges>
#include <concepts>
#include <type_traits>
#include <utility>

namespace iris::container {

template<class It, class ElemT>
concept compatible_iterator =
    // The standard only requires "not participating unless `It` qualifies as an input
    // iterator" and leaves the extent unspecified; implementations check as little as
    // `iterator_traits<It>::iterator_category`. The iterators that satisfy Cpp17InputIterator
    // but not `std::input_iterator` are legacy defects (e.g. `difference_type = void`),
    // which we do not support, so `std::input_iterator` is used here.
    std::input_iterator<It> &&
    // This is NOT `std::convertible_to`; see: https://stackoverflow.com/questions/79940611/stdfrom-range-does-not-work-with-explicit-conversions?noredirect=1
    std::constructible_from<ElemT, std::iter_reference_t<It>>;

// Note: `compatible_range` does NOT subsume `compatible_iterator` by design.
// Historically in the C++ standard, `container(std::from_range_t, R)` and `container(it, se)`
// meant two distinct semantics. For details, see the comment on `compatible_iterator`.
//
// Also note that in the standard, the element requirement of `container(it, se)` is a
// precondition (Cpp17EmplaceConstructible; violation is a hard error inside the constructor),
// whereas `compatible_iterator` makes it a constraint. This keeps
// `std::constructible_from<Container, It, Se>` honest, which generic code such as
// `std::ranges::to` relies on when choosing a construction strategy.
template<class R, class ElemT>
concept compatible_range =
    std::ranges::input_range<R> &&
    std::convertible_to<std::ranges::range_reference_t<R>, ElemT>;

template<class C>
concept mapping_container =
    ranges::mapping_range<C> &&
    std::default_initializable<std::remove_cvref_t<C>> &&
    requires(
        std::remove_cvref_t<C>& c,
        typename std::remove_cvref_t<C>::key_type k,
        typename std::remove_cvref_t<C>::mapped_type v
    ) {
        c.emplace(std::move(k), std::move(v));
    };

template<class C>
concept unique_mapping_container =
    mapping_container<C> &&
    requires(
        std::remove_cvref_t<C>& c,
        typename std::remove_cvref_t<C>::key_type k,
        typename std::remove_cvref_t<C>::mapped_type v
    ) {
        { c.try_emplace(std::move(k), std::move(v)).second } -> std::convertible_to<bool>;
        { c.insert_or_assign(std::move(k), std::move(v)).second } -> std::convertible_to<bool>;
    };

} // iris::container

#endif
