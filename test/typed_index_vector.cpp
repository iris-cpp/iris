// SPDX-License-Identifier: MIT

#include "iris_test.hpp"

#include <iris/typed_index_vector.hpp>
#include <iris/typed_index_vector_pmr.hpp>
#include <iris/strong_index.hpp>
#include <iris/indexed_value.hpp>
#include <iris/requirements.hpp>
#include <iris/container/traits.hpp>
#include <iris/hash.hpp>

#include <algorithm>
#include <array>
#include <concepts>
#include <iterator>
#include <memory>
#include <memory_resource>
#include <ranges>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>

#include <cstddef> // IWYU pragma: keep
#include <cstdint>

struct ElementIndex : iris::strong_index<ElementIndex, std::uint32_t>
{
    using strong_index::strong_index;
};

struct OtherIndex : iris::strong_index<OtherIndex, std::uint32_t>
{
    using strong_index::strong_index;
};

template<class T>
class no_allocator_container
{
public:
    using value_type = T;
    using pointer = T*;
    using const_pointer = T const*;
    using reference = T&;
    using const_reference = T const&;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using iterator = T*;
    using const_iterator = T const*;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
};

using IntVector = iris::typed_index_vector<ElementIndex, int>;
using BoolVector = iris::typed_index_vector<ElementIndex, bool>;
using StringVector = iris::typed_index_vector<ElementIndex, std::string>;
using AllocatorFreeVector = iris::typed_index_vector<ElementIndex, int, no_allocator_container<int>>;

TEST_CASE("member types", "[typed_index_vector]")
{
    STATIC_CHECK(std::same_as<IntVector::index_type, ElementIndex>);
    STATIC_CHECK(std::same_as<IntVector::base_type, std::vector<int>>);
    STATIC_CHECK(std::same_as<AllocatorFreeVector::base_type, no_allocator_container<int>>);
    STATIC_CHECK(std::same_as<iris::pmr::typed_index_vector<ElementIndex, int>::base_type, std::pmr::vector<int>>);
}

template<class VectorT, class IndexT>
concept subscriptable_by = requires(VectorT& vec, IndexT index) { vec[index]; };

template<class VectorT, class IndexT>
concept at_callable_with = requires(VectorT& vec, IndexT index) { vec.at(index); };

TEST_CASE("type safety", "[typed_index_vector]")
{
    STATIC_CHECK(subscriptable_by<IntVector, ElementIndex>);
    STATIC_CHECK(subscriptable_by<IntVector const, ElementIndex>);
    STATIC_CHECK(!subscriptable_by<IntVector, OtherIndex>);
    STATIC_CHECK(!subscriptable_by<IntVector, std::size_t>);
    STATIC_CHECK(!subscriptable_by<IntVector, int>);

    STATIC_CHECK(at_callable_with<IntVector, ElementIndex>);
    STATIC_CHECK(at_callable_with<IntVector const, ElementIndex>);
    STATIC_CHECK(!at_callable_with<IntVector, OtherIndex>);
    STATIC_CHECK(!at_callable_with<IntVector, std::size_t>);
    STATIC_CHECK(!at_callable_with<IntVector, int>);

    STATIC_CHECK(!std::convertible_to<IntVector, std::vector<int>>);
    STATIC_CHECK(!std::convertible_to<std::vector<int>, IntVector>);
    STATIC_CHECK(!std::convertible_to<std::vector<int> const&, IntVector>);

    STATIC_CHECK(iris::req::half_equality_comparable<IntVector, IntVector>);
    STATIC_CHECK(!iris::req::half_equality_comparable<IntVector, iris::typed_index_vector<OtherIndex, int>>);
    STATIC_CHECK(!iris::req::half_equality_comparable<IntVector, std::vector<int>>);
}

TEST_CASE("construction from the base container", "[typed_index_vector]")
{
    STATIC_CHECK(std::is_constructible_v<IntVector, std::vector<int> const&>);
    STATIC_CHECK(std::is_nothrow_constructible_v<IntVector, std::vector<int>&&>);

    {
        std::vector<int> const elements{1, 2, 3};
        IntVector const vec(elements);
        CHECK(vec.base() == elements);
        CHECK(elements.size() == 3);
    }
    {
        std::vector<int> elements{1, 2, 3};
        int const* const data = elements.data();
        IntVector const vec(std::move(elements));
        CHECK(vec.data() == data);
        CHECK(vec.base() == std::vector<int>{1, 2, 3});
    }
}

TEST_CASE("base", "[typed_index_vector]")
{
    STATIC_CHECK(std::same_as<decltype(std::declval<IntVector&>().base()), std::vector<int>&>);
    STATIC_CHECK(std::same_as<decltype(std::declval<IntVector const&>().base()), std::vector<int> const&>);
    STATIC_CHECK(std::same_as<decltype(std::declval<IntVector&&>().base()), std::vector<int>&&>);
    STATIC_CHECK(std::same_as<decltype(std::declval<IntVector const&&>().base()), std::vector<int> const&&>);

    {
        IntVector vec{1, 2};
        vec.base().emplace_back(3);
        CHECK(vec.size() == 3);
        CHECK(vec[ElementIndex{2}] == 3);
        CHECK(std::as_const(vec).base() == std::vector<int>{1, 2, 3});
    }
    {
        IntVector vec{1, 2, 3};
        int const* const data = vec.data();
        std::vector<int> const moved = std::move(vec).base();
        CHECK(moved.data() == data);
        CHECK(moved == std::vector<int>{1, 2, 3});
    }
}

TEST_CASE("next_index", "[typed_index_vector]")
{
    STATIC_CHECK(std::same_as<decltype(std::declval<IntVector const&>().next_index()), ElementIndex>);

    STATIC_CHECK(IntVector{}.next_index() == ElementIndex{0});
    STATIC_CHECK(IntVector{10, 20}.next_index() == ElementIndex{2});

    {
        IntVector vec{10, 20};
        vec.pop_back();
        CHECK(vec.next_index() == ElementIndex{1});
    }
}

TEST_CASE("index_of", "[typed_index_vector]")
{
    {
        IntVector vec{10, 20, 30};
        CHECK(vec.index_of(vec.begin()) == ElementIndex{0});
        CHECK(vec.index_of(std::ranges::find(vec, 30)) == ElementIndex{2});
        CHECK(vec.index_of(std::ranges::find(std::as_const(vec), 20)) == ElementIndex{1});
        CHECK(vec.index_of(vec.end()) == vec.next_index());
    }
}

TEST_CASE("indices", "[typed_index_vector]")
{
    {
        IntVector const vec{10, 20, 30};
        CHECK(std::ranges::equal(vec.indices(), std::array{ElementIndex{0}, ElementIndex{1}, ElementIndex{2}}));
        CHECK(std::ranges::equal(
            vec.indices() | std::views::reverse,
            std::array{ElementIndex{2}, ElementIndex{1}, ElementIndex{0}}
        ));
    }
    {
        IntVector vec{10, 20};
        for (ElementIndex const index : vec.indices()) {
            vec.emplace_back(vec[index] + 1);
        }
        CHECK(vec == IntVector{10, 20, 11, 21});
    }
}

TEST_CASE("indexed", "[typed_index_vector]")
{
    {
        IntVector vec{10, 20, 30};
        for (auto const [index, value] : vec.indexed()) {
            CHECK(&value == &vec[index]);
            value += static_cast<int>(index.value);
        }
        CHECK(vec == IntVector{10, 21, 32});
    }
    {
        IntVector const vec{10, 20, 30};
        auto const indexed = vec.indexed();
        auto const it = std::ranges::find_if(indexed, [](auto const& elem) { return elem.value == 20; });
        REQUIRE(it != indexed.end());
        CHECK((*it).index == ElementIndex{1});
    }
    {
        BoolVector bits{true, false};
        for (auto [index, bit] : bits.indexed()) {
            bit = index == ElementIndex{1};
        }
        CHECK(bits == BoolVector{false, true});
    }
}

struct TreeNode
{
    iris::typed_index_vector<ElementIndex, TreeNode> children;
};

TEST_CASE("emplace_back_indexed", "[typed_index_vector]")
{
    STATIC_CHECK(std::same_as<
        decltype(std::declval<StringVector&>().emplace_back_indexed()),
        iris::indexed_value<ElementIndex, std::string&>
    >);
    STATIC_CHECK(std::same_as<
        decltype(std::declval<BoolVector&>().emplace_back_indexed(true)),
        iris::indexed_value<ElementIndex, std::vector<bool>::reference>
    >);

    {
        IntVector vec{10};
        auto const [index, value] = vec.emplace_back_indexed(20);
        CHECK(index == ElementIndex{1});
        CHECK(value == 20);
        CHECK(vec.size() == 2);
    }
    {
        StringVector vec{"a"};
        auto const [index, value] = vec.emplace_back_indexed(3, 'x');
        CHECK(index == ElementIndex{1});
        CHECK(value == "xxx");
        CHECK(&value == &vec[index]);
        CHECK(vec.next_index() == ElementIndex{2});
    }
    {
        BoolVector bits;
        auto [index, bit] = bits.emplace_back_indexed(false);
        bit = true;
        CHECK(index == ElementIndex{0});
        CHECK(bits[index]);
    }
    {
        TreeNode root;
        auto const [index, child] = root.children.emplace_back_indexed();
        child.children.emplace_back();
        CHECK(index == ElementIndex{0});
        CHECK(root.children[index].children.size() == 1);
    }
}

enum struct EnumIndex : std::uint32_t
{};

TEST_CASE("index-like types", "[typed_index_vector]")
{
    using IntIndexedVector = iris::typed_index_vector<int, std::string>;
    using EnumIndexedVector = iris::typed_index_vector<EnumIndex, std::string>;

    STATIC_CHECK(std::same_as<
        decltype(std::declval<IntIndexedVector&>().emplace_back_indexed()),
        iris::indexed_value<int, std::string&>
    >);
    STATIC_CHECK(std::same_as<
        decltype(std::declval<EnumIndexedVector&>().emplace_back_indexed()),
        iris::indexed_value<EnumIndex, std::string&>
    >);

    {
        IntIndexedVector vec{"a"};
        CHECK(vec.next_index() == 1);
        auto const [index, value] = vec.emplace_back_indexed("b");
        CHECK(index == 1);
        CHECK(&value == &vec[index]);
        CHECK(vec.at(index) == "b");
        CHECK(vec.next_index() == 2);
        CHECK(vec.index_of(vec.begin() + 1) == 1);
        CHECK(std::ranges::equal(vec.indices(), std::array{0, 1}));
        CHECK(std::ranges::equal(vec.indexed(), std::array{0, 1}, {}, [](auto const& elem) { return elem.index; }));
    }
    {
        EnumIndexedVector vec{"a"};
        CHECK(vec.next_index() == EnumIndex{1});
        auto const [index, value] = vec.emplace_back_indexed("b");
        CHECK(index == EnumIndex{1});
        CHECK(&value == &vec[index]);
        CHECK(vec.at(index) == "b");
        CHECK(vec.next_index() == EnumIndex{2});
        CHECK(vec.index_of(vec.begin() + 1) == EnumIndex{1});
        CHECK(std::ranges::equal(vec.indexed(), std::array{EnumIndex{0}, EnumIndex{1}}, {}, [](auto const& elem) { return elem.index; }));
    }
}

TEST_CASE("vector<bool> operations", "[typed_index_vector]")
{
    STATIC_CHECK(iris::container::has_flip<BoolVector>);
    STATIC_CHECK(!iris::container::has_flip<IntVector>);

    {
        BoolVector bits{true, false, false};
        bits.flip();
        CHECK(bits == BoolVector{false, true, true});
    }
}

template<class T>
concept has_get_allocator = requires(T const& container) { container.get_allocator(); };

TEST_CASE("members depending on the base container", "[typed_index_vector]")
{
    STATIC_CHECK(has_get_allocator<IntVector>);
    STATIC_CHECK(iris::container::has_max_size<IntVector>);
    STATIC_CHECK(iris::container::has_capacity<IntVector>);
    STATIC_CHECK(iris::container::has_reserve<IntVector, IntVector::size_type>);
    STATIC_CHECK(iris::container::has_shrink_to_fit<IntVector>);

    STATIC_CHECK(!has_get_allocator<AllocatorFreeVector>);
    STATIC_CHECK(!iris::container::has_max_size<AllocatorFreeVector>);
    STATIC_CHECK(!iris::container::has_capacity<AllocatorFreeVector>);
    STATIC_CHECK(!iris::container::has_reserve<AllocatorFreeVector, AllocatorFreeVector::size_type>);
    STATIC_CHECK(!iris::container::has_shrink_to_fit<AllocatorFreeVector>);
}

TEST_CASE("allocator", "[typed_index_vector]")
{
    using PmrIntVector = iris::pmr::typed_index_vector<ElementIndex, int>;

    STATIC_CHECK(std::uses_allocator_v<IntVector, std::allocator<int>>);
    STATIC_CHECK(!std::uses_allocator_v<IntVector, std::pmr::polymorphic_allocator<int>>);
    STATIC_CHECK(std::uses_allocator_v<PmrIntVector, std::pmr::polymorphic_allocator<int>>);
    STATIC_CHECK(!std::uses_allocator_v<AllocatorFreeVector, std::allocator<int>>);

    STATIC_CHECK(std::is_constructible_v<IntVector, std::allocator<int> const&>);
    STATIC_CHECK(std::is_constructible_v<IntVector, std::size_t, std::allocator<int> const&>);
    STATIC_CHECK(!std::is_constructible_v<AllocatorFreeVector, std::allocator<int> const&>);
    STATIC_CHECK(!std::is_constructible_v<AllocatorFreeVector, std::size_t, std::allocator<int> const&>);

    {
        std::pmr::monotonic_buffer_resource resource;

        PmrIntVector const vec{std::pmr::polymorphic_allocator<int>{&resource}};
        CHECK(vec.get_allocator().resource() == &resource);

        std::pmr::vector<PmrIntVector> nested{&resource};
        nested.emplace_back();
        CHECK(nested.front().get_allocator().resource() == &resource);
    }
}

struct NonHashable
{};

TEST_CASE("hash", "[typed_index_vector]")
{
    STATIC_CHECK(iris::is_hash_enabled_v<IntVector>);
    STATIC_CHECK(iris::is_hash_enabled_v<BoolVector>);
    STATIC_CHECK(iris::is_hash_enabled_v<StringVector>);
    STATIC_CHECK(!iris::is_hash_enabled_v<iris::typed_index_vector<ElementIndex, NonHashable>>);

    {
        std::unordered_set<IntVector> const set{IntVector{1, 2}, IntVector{3}, IntVector{1, 2}};
        CHECK(set.size() == 2);
        CHECK(set.contains(IntVector{1, 2}));
        CHECK(set.contains(IntVector{3}));
        CHECK(!set.contains(IntVector{1}));
    }
    {
        std::unordered_set<BoolVector> const set{BoolVector{true, false}, BoolVector{true}, BoolVector{true, false}};
        CHECK(set.size() == 2);
        CHECK(set.contains(BoolVector{true, false}));
        CHECK(set.contains(BoolVector{true}));
        CHECK(!set.contains(BoolVector{false}));
    }
}
