#ifndef IRIS_ZZ_CONTAINER_TRAITS_HPP
#define IRIS_ZZ_CONTAINER_TRAITS_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <memory>
#include <ranges>
#include <concepts>
#include <type_traits>
#include <utility>

namespace iris::container {

namespace detail {

template<class T>
concept allocator_aware_impl = requires(T const& c) {
    typename T::allocator_type;
    { c.get_allocator() } -> std::same_as<typename T::allocator_type>;
};

} // detail

template<class T>
concept allocator_aware = detail::allocator_aware_impl<std::remove_cvref_t<T>>;

template<class T>
concept has_stateless_allocator = std::allocator_traits<typename std::remove_cvref_t<T>::allocator_type>::is_always_equal::value;

template<class ContainerT>
concept keeps_allocator_on_move_assignment =
    !allocator_aware<ContainerT> ||
    has_stateless_allocator<ContainerT> ||
    !std::allocator_traits<typename std::remove_cvref_t<ContainerT>::allocator_type>::propagate_on_container_move_assignment::value;

template<class A, class B>
concept has_same_allocator_type =
    allocator_aware<A> && allocator_aware<B> &&
    std::same_as<typename std::remove_cvref_t<A>::allocator_type, typename std::remove_cvref_t<B>::allocator_type>;

// Users may specialize this on the cv-unqualified non-reference type
template<class T>
struct is_unordered_container
    : std::bool_constant<
        std::ranges::range<T> &&
        requires {
            typename T::hasher;
            typename T::key_equal;
        }
    >
{};

template<class T>
    requires (!std::same_as<T, std::remove_cvref_t<T>>)
struct is_unordered_container<T> : is_unordered_container<std::remove_cvref_t<T>>
{};

template<class T>
concept unordered_container = is_unordered_container<T>::value;

namespace detail {

template<class T>
struct element_impl
{
    using type = T;
};

template<class K, class V>
struct element_impl<std::pair<K const, V>>
{
    using type = std::pair<K, V>;
};

} // detail

// The type of an element made before it is added to `ContainerT`: the value type, whose key is not const
template<class ContainerT>
using element_t = detail::element_impl<std::ranges::range_value_t<ContainerT>>::type;

template<class ContainerT, class SizeT>
concept has_reserve = requires(std::remove_cvref_t<ContainerT>& cont, SizeT const size) {
    cont.reserve(size);
};

template<class ContainerT>
concept has_shrink_to_fit = requires(std::remove_cvref_t<ContainerT>& cont) {
    cont.shrink_to_fit();
};

template<class ContainerT>
concept has_capacity = requires(std::remove_cvref_t<ContainerT> const& cont) {
    cont.capacity();
};

template<class ContainerT>
concept has_max_size = requires(std::remove_cvref_t<ContainerT> const& cont) {
    cont.max_size();
};

template<class ContainerT>
concept has_clear = requires(std::remove_cvref_t<ContainerT>& cont) {
    cont.clear();
};

template<class ContainerT>
concept has_flip = requires(std::remove_cvref_t<ContainerT>& cont) {
    cont.flip();
};

template<class ContainerT, class... Args>
concept has_try_emplace_back = requires(std::remove_cvref_t<ContainerT>& cont, Args&&... args) {
    cont.try_emplace_back(std::forward<Args>(args)...);
};

template<class ContainerT, class ValueT>
concept has_try_push_back = requires(std::remove_cvref_t<ContainerT>& cont, ValueT&& value) {
    cont.try_push_back(std::forward<ValueT>(value));
};

template<class ContainerT, class R>
concept has_try_append_range = requires(std::remove_cvref_t<ContainerT>& cont, R&& r) {
    cont.try_append_range(std::forward<R>(r));
};

template<class ContainerT, class... Args>
concept has_unchecked_emplace_back = requires(std::remove_cvref_t<ContainerT>& cont, Args&&... args) {
    cont.unchecked_emplace_back(std::forward<Args>(args)...);
};

template<class ContainerT, class ValueT>
concept has_unchecked_push_back = requires(std::remove_cvref_t<ContainerT>& cont, ValueT&& value) {
    cont.unchecked_push_back(std::forward<ValueT>(value));
};

} // iris::container

#endif
