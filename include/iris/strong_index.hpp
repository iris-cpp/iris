#ifndef IRIS_ZZ_STRONG_INDEX_HPP
#define IRIS_ZZ_STRONG_INDEX_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/type_traits.hpp>

#include <functional>
#include <format>
#include <limits>
#include <utility>
#include <type_traits>
#include <concepts>
#include <compare>

#include <cstddef> // IWYU pragma: keep
#include <cassert>

namespace iris {

template<class Derived, class T>
struct strong_index
{
    static_assert(iris::numeric_integral<T>);

    using value_type = T;
    using difference_type = std::ptrdiff_t;

    constexpr strong_index() noexcept = default;

    constexpr explicit strong_index(T value) noexcept
        : value(value)
    {}

    template<class U>
        requires std::same_as<U, std::size_t> || std::same_as<U, std::ptrdiff_t>
    constexpr explicit strong_index(U index) noexcept
        : value(static_cast<T>(index))
    {
        assert(std::in_range<T>(index));
    }

    [[nodiscard]] constexpr explicit operator T() const noexcept
        requires (!std::same_as<T, std::size_t>)
    {
        return value;
    }

    [[nodiscard]] constexpr explicit operator std::size_t() const noexcept
    {
        if constexpr (std::is_signed_v<T>) {
            assert(value >= static_cast<T>(0));
        }
        return static_cast<std::size_t>(value);
    }

    [[nodiscard]] constexpr bool operator==(strong_index const&) const noexcept = default;
    [[nodiscard]] constexpr std::strong_ordering operator<=>(strong_index const&) const noexcept = default;

    constexpr Derived& operator++() noexcept
    {
        assert(value != std::numeric_limits<T>::max());
        ++value;
        return static_cast<Derived&>(*this);
    }

    [[nodiscard]] constexpr Derived operator++(int) noexcept
    {
        Derived const old = static_cast<Derived const&>(*this);
        ++*this;
        return old;
    }

    constexpr Derived& operator--() noexcept
    {
        assert(value != std::numeric_limits<T>::min());
        --value;
        return static_cast<Derived&>(*this);
    }

    [[nodiscard]] constexpr Derived operator--(int) noexcept
    {
        Derived const old = static_cast<Derived const&>(*this);
        --*this;
        return old;
    }

    constexpr Derived& operator+=(difference_type n) noexcept
    {
        this->advance(n >= 0, strong_index::magnitude(n));
        return static_cast<Derived&>(*this);
    }

    constexpr Derived& operator-=(difference_type n) noexcept
    {
        this->advance(n < 0, strong_index::magnitude(n));
        return static_cast<Derived&>(*this);
    }

    [[nodiscard]] friend constexpr Derived operator+(Derived idx, difference_type n) noexcept
    {
        idx += n;
        return idx;
    }

    [[nodiscard]] friend constexpr Derived operator+(difference_type n, Derived idx) noexcept
    {
        idx += n;
        return idx;
    }

    [[nodiscard]] friend constexpr Derived operator-(Derived idx, difference_type n) noexcept
    {
        idx -= n;
        return idx;
    }

    [[nodiscard]] friend constexpr difference_type operator-(Derived const& a, Derived const& b) noexcept
    {
        if (a.value >= b.value) {
            wide_unsigned const distance = static_cast<wide_unsigned>(a.value) - static_cast<wide_unsigned>(b.value);
            assert(std::in_range<difference_type>(distance));
            return static_cast<difference_type>(distance);
        }

        wide_unsigned const distance = static_cast<wide_unsigned>(b.value) - static_cast<wide_unsigned>(a.value);
        assert(distance <= strong_index::magnitude(std::numeric_limits<difference_type>::min()));
        return static_cast<difference_type>(wide_unsigned{0} - distance);
    }

    T value{};

private:
    using wide_unsigned = std::make_unsigned_t<std::common_type_t<T, difference_type>>;

    [[nodiscard]] static constexpr wide_unsigned magnitude(difference_type n) noexcept
    {
        return n >= 0 ? static_cast<wide_unsigned>(n) : wide_unsigned{0} - static_cast<wide_unsigned>(n);
    }

    constexpr void advance(bool upward, wide_unsigned distance) noexcept
    {
        auto const current = static_cast<wide_unsigned>(value);
        if (upward) {
            assert(distance <= static_cast<wide_unsigned>(std::numeric_limits<T>::max()) - current);
            value = static_cast<T>(current + distance);

        } else {
            assert(distance <= current - static_cast<wide_unsigned>(std::numeric_limits<T>::min()));
            value = static_cast<T>(current - distance);
        }
    }
};

namespace detail {

template<class IndexT>
concept derived_strong_index = std::derived_from<
    IndexT,
    strong_index<IndexT, typename IndexT::value_type>
>;

} // detail

} // iris

template<iris::detail::derived_strong_index IndexT>
struct std::hash<IndexT>
{
    [[nodiscard]] static std::size_t operator()(IndexT const& idx) noexcept
    {
        return std::hash<typename IndexT::value_type>{}(idx.value);
    }
};

template<iris::detail::derived_strong_index IndexT, class CharT>
struct std::formatter<IndexT, CharT>
    : std::formatter<typename IndexT::value_type, CharT>
{
    template<class Context>
    Context::iterator format(IndexT const& idx, Context& ctx) const
    {
        return std::formatter<typename IndexT::value_type, CharT>::format(idx.value, ctx);
    }
};

#endif
