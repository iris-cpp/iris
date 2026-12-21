// SPDX-License-Identifier: MIT

#include "iris_test.hpp"

#include <iris/strong_index.hpp>

#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <format>
#include <functional>
#include <iterator>
#include <limits>
#include <ranges>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <utility>

#include <cstddef> // IWYU pragma: keep
#include <cstdint>

struct U8Index : iris::strong_index<U8Index, std::uint8_t>
{
    using iris::strong_index<U8Index, std::uint8_t>::strong_index;
};

struct U32Index : iris::strong_index<U32Index, std::uint32_t>
{
    using iris::strong_index<U32Index, std::uint32_t>::strong_index;
};

struct I32Index : iris::strong_index<I32Index, std::int32_t>
{
    using iris::strong_index<I32Index, std::int32_t>::strong_index;
};

struct U64Index : iris::strong_index<U64Index, std::uint64_t>
{
    using iris::strong_index<U64Index, std::uint64_t>::strong_index;
};

struct SizeIndex : iris::strong_index<SizeIndex, std::size_t>
{
    using iris::strong_index<SizeIndex, std::size_t>::strong_index;
};

struct OtherU32Index : iris::strong_index<OtherU32Index, std::uint32_t>
{
    using iris::strong_index<OtherU32Index, std::uint32_t>::strong_index;
};

TEST_CASE("basic type traits", "[strong_index]")
{
    STATIC_CHECK(std::is_trivially_copyable_v<U32Index>);

    STATIC_CHECK(std::same_as<U32Index::value_type, std::uint32_t>);
    STATIC_CHECK(std::same_as<U32Index::difference_type, std::ptrdiff_t>);
    STATIC_CHECK(std::same_as<I32Index::value_type, std::int32_t>);
    STATIC_CHECK(std::same_as<I32Index::difference_type, std::ptrdiff_t>);
    STATIC_CHECK(std::same_as<U64Index::difference_type, std::ptrdiff_t>);
}

template<class IndexT, class Arg>
concept brace_constructible_from_non_constant = requires(Arg arg) { IndexT{arg}; };

template<class IndexT>
concept brace_constructible_from_minus_one = requires { IndexT{-1}; };

TEST_CASE("construction", "[strong_index]")
{
    STATIC_CHECK([] constexpr {
        U32Index idx{};
        return idx == U32Index{0};
    }());
    STATIC_CHECK([] constexpr {
        U32Index idx;
        return idx == U32Index{0};
    }());

    STATIC_CHECK(U32Index{5}.value == 5);
    STATIC_CHECK(U32Index{std::size_t{5}}.value == 5);
    STATIC_CHECK(U32Index{std::ptrdiff_t{5}}.value == 5);
    STATIC_CHECK(I32Index{std::size_t{5}}.value == 5);
    STATIC_CHECK(I32Index{std::ptrdiff_t{-5}}.value == -5);

    STATIC_CHECK(brace_constructible_from_non_constant<U32Index, std::uint32_t>);
    STATIC_CHECK(brace_constructible_from_non_constant<U32Index, std::uint16_t>);
    STATIC_CHECK(brace_constructible_from_non_constant<U32Index, std::size_t>);
    STATIC_CHECK(brace_constructible_from_non_constant<U32Index, std::ptrdiff_t>);
    STATIC_CHECK(!brace_constructible_from_non_constant<U32Index, std::int32_t>);
    STATIC_CHECK(!brace_constructible_from_minus_one<U32Index>);

    STATIC_CHECK(brace_constructible_from_non_constant<I32Index, std::int32_t>);
    STATIC_CHECK(brace_constructible_from_non_constant<I32Index, std::int16_t>);
    STATIC_CHECK(brace_constructible_from_non_constant<I32Index, std::size_t>);
    STATIC_CHECK(brace_constructible_from_non_constant<I32Index, std::ptrdiff_t>);
    STATIC_CHECK(!brace_constructible_from_non_constant<I32Index, std::uint32_t>);
    STATIC_CHECK(brace_constructible_from_minus_one<I32Index>);

    STATIC_CHECK(!std::convertible_to<int, U32Index>);
    STATIC_CHECK(!std::convertible_to<std::uint32_t, U32Index>);
    STATIC_CHECK(!std::convertible_to<std::size_t, U32Index>);
    STATIC_CHECK(!std::convertible_to<std::ptrdiff_t, U32Index>);
}

TEST_CASE("conversion", "[strong_index]")
{
    STATIC_CHECK(static_cast<std::uint32_t>(U32Index{42}) == 42);
    STATIC_CHECK(static_cast<std::size_t>(U32Index{42}) == 42);
    STATIC_CHECK(static_cast<std::size_t>(I32Index{42}) == 42);
    STATIC_CHECK(static_cast<std::size_t>(SizeIndex{42}) == 42);

    STATIC_CHECK(!std::convertible_to<U32Index, std::uint32_t>);
    STATIC_CHECK(!std::convertible_to<U32Index, std::size_t>);
    STATIC_CHECK(!std::convertible_to<SizeIndex, std::size_t>);
    STATIC_CHECK(!std::is_constructible_v<int, U32Index>);
}

TEST_CASE("comparison", "[strong_index]")
{
    STATIC_CHECK(std::totally_ordered<U32Index>);
    STATIC_CHECK(!std::equality_comparable_with<U32Index, std::uint32_t>);
    STATIC_CHECK(!std::equality_comparable_with<U32Index, OtherU32Index>);

    CHECK(U32Index{1} == U32Index{1});
    CHECK(U32Index{1} != U32Index{2});
    CHECK(U32Index{1} < U32Index{2});
    CHECK((U32Index{1} <=> U32Index{2}) == std::strong_ordering::less);
    CHECK((U32Index{2} <=> U32Index{2}) == std::strong_ordering::equal);
    CHECK((U32Index{3} <=> U32Index{2}) == std::strong_ordering::greater);
}

TEST_CASE("hash", "[strong_index]")
{
    STATIC_CHECK(std::is_nothrow_invocable_r_v<std::size_t, std::hash<U32Index>, U32Index const&>);

    std::unordered_set<U32Index> const indices{U32Index{1}, U32Index{2}, U32Index{1}};
    CHECK(indices.size() == 2);
    CHECK(indices.contains(U32Index{1}));
    CHECK(indices.contains(U32Index{2}));
    CHECK(!indices.contains(U32Index{3}));
}

TEST_CASE("format", "[strong_index]")
{
    STATIC_CHECK(std::formattable<U32Index, char>);
    STATIC_CHECK(std::formattable<U32Index, wchar_t>);

    CHECK(std::format("{}", U32Index{42}) == "42");
    CHECK(std::format("{:>4}", U32Index{7}) == "   7");
    CHECK(std::format("{:#x}", U32Index{255}) == "0xff");
    CHECK(std::format("{}", I32Index{-3}) == "-3");
    CHECK(std::format(L"{}", U32Index{42}) == L"42");
}

TEST_CASE("increment and decrement", "[strong_index]")
{
    STATIC_CHECK(std::same_as<std::iter_difference_t<U32Index>, U32Index::difference_type>);
    STATIC_CHECK(std::weakly_incrementable<U32Index>);
    STATIC_CHECK(std::incrementable<U32Index>);
    STATIC_CHECK(++U32Index{0} == U32Index{1});
    STATIC_CHECK(--U32Index{1} == U32Index{0});

    {
        U32Index idx{0};
        U32Index const& result = ++idx;
        CHECK(&result == &idx);
        CHECK(idx.value == 1);
    }
    {
        U32Index idx{1};
        U32Index const result = idx++;
        CHECK(result.value == 1);
        CHECK(idx.value == 2);
    }
    {
        U32Index idx{2};
        U32Index const& result = --idx;
        CHECK(&result == &idx);
        CHECK(idx.value == 1);
    }
    {
        U32Index idx{1};
        U32Index const result = idx--;
        CHECK(result.value == 1);
        CHECK(idx.value == 0);
    }

    CHECK(std::ranges::equal(
        std::views::iota(U32Index{0}, U32Index{3}),
        std::array{U32Index{0}, U32Index{1}, U32Index{2}}
    ));
}

TEST_CASE("arithmetic", "[strong_index]")
{
    {
        U32Index idx{3};
        U32Index const& result = idx += 2;
        CHECK(&result == &idx);
        CHECK(idx.value == 5);
    }
    {
        U32Index idx{5};
        U32Index const& result = idx -= 4;
        CHECK(&result == &idx);
        CHECK(idx.value == 1);
    }

    STATIC_CHECK((U32Index{1} + 2).value == 3);
    STATIC_CHECK((2 + U32Index{1}).value == 3);
    STATIC_CHECK((U32Index{1} - 1).value == 0);
    STATIC_CHECK(U32Index{5} - U32Index{2} == 3);
    STATIC_CHECK(U32Index{2} - U32Index{5} == -3);

    {
        U8Index idx{5};
        idx += -2;
        CHECK(idx.value == 3);
        idx -= -4;
        CHECK(idx.value == 7);
    }
    STATIC_CHECK(U8Index{3} - U8Index{4} == -1);
}

TEST_CASE("arithmetic across the value range", "[strong_index]")
{
    {
        U32Index idx{0};
        idx += 4'000'000'000;
        CHECK(idx.value == 4'000'000'000U);
        idx -= 4'000'000'000;
        CHECK(idx.value == 0);
    }
    {
        U8Index idx{250};
        idx += 5;
        CHECK(idx.value == 255);
        idx -= 255;
        CHECK(idx.value == 0);
    }
    STATIC_CHECK(U32Index{4'000'000'000U} - U32Index{0} == 4'000'000'000);
    STATIC_CHECK(U32Index{0} - U32Index{4'000'000'000U} == -4'000'000'000);

    {
        I32Index idx{-5};
        idx += 10;
        CHECK(idx.value == 5);
        idx -= 10;
        CHECK(idx.value == -5);
    }
    STATIC_CHECK(I32Index{5} - I32Index{-5} == 10);
    STATIC_CHECK(I32Index{-5} - I32Index{5} == -10);
    STATIC_CHECK(I32Index{std::numeric_limits<std::int32_t>::max()} - I32Index{std::numeric_limits<std::int32_t>::min()} == 4'294'967'295);

    STATIC_CHECK(U64Index{std::numeric_limits<std::uint64_t>::max()} - U64Index{std::numeric_limits<std::uint64_t>::max() - 3} == 3);
    STATIC_CHECK(U64Index{std::numeric_limits<std::uint64_t>::max() - 3} - U64Index{std::numeric_limits<std::uint64_t>::max()} == -3);
    STATIC_CHECK(U64Index{0} - U64Index{std::uint64_t{1} << 63U} == std::numeric_limits<std::ptrdiff_t>::min());
    {
        U64Index idx{std::numeric_limits<std::uint64_t>::max() - 3};
        idx += 3;
        CHECK(idx.value == std::numeric_limits<std::uint64_t>::max());
    }
}

TEST_CASE("iota", "[strong_index]")
{
    using iota_type = decltype(std::views::iota(U32Index{0}, U32Index{3}));
    STATIC_CHECK(std::ranges::random_access_range<iota_type>);
    STATIC_CHECK(std::ranges::sized_range<iota_type>);
    STATIC_CHECK(std::ranges::common_range<iota_type>);
    STATIC_CHECK(std::random_access_iterator<std::ranges::iterator_t<iota_type>>);
    STATIC_CHECK(std::sized_sentinel_for<std::ranges::iterator_t<iota_type>, std::ranges::iterator_t<iota_type>>);

    {
        auto const indices = std::views::iota(U32Index{0}, U32Index{3});
        CHECK(indices.size() == 3);
        CHECK(indices[1] == U32Index{1});
        CHECK(indices.end() - indices.begin() == 3);
        CHECK(*(indices.begin() + 2) == U32Index{2});
    }

    CHECK(std::views::iota(U32Index{0}, U32Index{3'000'000'000U}).size() == 3'000'000'000U);
}
