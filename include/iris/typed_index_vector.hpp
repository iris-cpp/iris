#ifndef IRIS_ZZ_TYPED_INDEX_VECTOR_HPP
#define IRIS_ZZ_TYPED_INDEX_VECTOR_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/container/ranges.hpp>
#include <iris/container/traits.hpp>
#include <iris/compare.hpp>
#include <iris/hash.hpp>
#include <iris/indexed_value.hpp>

#include <vector>
#include <memory>
#include <algorithm>
#include <functional>
#include <iterator>
#include <ranges>
#include <initializer_list>
#include <type_traits>
#include <concepts>
#include <utility>

#include <cstddef> // IWYU pragma: keep

namespace iris {

template<class IndexT, class T, class ContainerT = std::vector<T>>
class typed_index_vector
{
public:
    using base_type              = ContainerT;
    using index_type             = IndexT;
    using value_type             = base_type::value_type;
    using pointer                = base_type::pointer;
    using const_pointer          = base_type::const_pointer;
    using reference              = base_type::reference;
    using const_reference        = base_type::const_reference;
    using size_type              = base_type::size_type;
    using difference_type        = base_type::difference_type;
    using iterator               = base_type::iterator;
    using const_iterator         = base_type::const_iterator;
    using reverse_iterator       = base_type::reverse_iterator;
    using const_reverse_iterator = base_type::const_reverse_iterator;

    constexpr typed_index_vector() = default;

    template<class Alloc>
        requires std::uses_allocator_v<ContainerT, Alloc>
    constexpr explicit typed_index_vector(Alloc const& alloc) noexcept(std::is_nothrow_constructible_v<ContainerT, Alloc const&>)
        : base_(alloc)
    {
        check_invariants();
    }

    constexpr explicit typed_index_vector(size_type n)
        : base_(n)
    {
        check_invariants();
    }

    template<class Alloc>
        requires std::uses_allocator_v<ContainerT, Alloc>
    constexpr typed_index_vector(size_type n, Alloc const& alloc)
        : base_(n, alloc)
    {
        check_invariants();
    }

    constexpr typed_index_vector(size_type n, T const& value)
        : base_(n, value)
    {
        check_invariants();
    }

    template<class Alloc>
        requires std::uses_allocator_v<ContainerT, Alloc>
    constexpr typed_index_vector(size_type n, T const& value, Alloc const& alloc)
        : base_(n, value, alloc)
    {
        check_invariants();
    }

    template<container::compatible_iterator<T> InputIt>
    constexpr typed_index_vector(InputIt first, InputIt last)
        : base_(first, last)
    {
        check_invariants();
    }

    template<container::compatible_iterator<T> InputIt, class Alloc>
        requires std::uses_allocator_v<ContainerT, Alloc>
    constexpr typed_index_vector(InputIt first, InputIt last, Alloc const& alloc)
        : base_(first, last, alloc)
    {
        check_invariants();
    }

    template<container::compatible_range<T> R>
    constexpr typed_index_vector(std::from_range_t, R&& r)
        : base_(std::from_range, std::forward<R>(r))
    {
        check_invariants();
    }

    template<container::compatible_range<T> R, class Alloc>
        requires std::uses_allocator_v<ContainerT, Alloc>
    constexpr typed_index_vector(std::from_range_t, R&& r, Alloc const& alloc)
        : base_(std::from_range, std::forward<R>(r), alloc)
    {
        check_invariants();
    }

    constexpr typed_index_vector(typed_index_vector const&) = default;
    constexpr typed_index_vector(typed_index_vector&&) = default;

    template<class Alloc>
        requires std::uses_allocator_v<ContainerT, Alloc>
    constexpr typed_index_vector(typed_index_vector const& other, Alloc const& alloc)
        : base_(other.base_, alloc)
    {
        check_invariants();
    }

    template<class Alloc>
        requires std::uses_allocator_v<ContainerT, Alloc>
    constexpr typed_index_vector(typed_index_vector&& other, Alloc const& alloc)
        : base_(std::move(other).base_, alloc)
    {
        check_invariants();
    }

    constexpr typed_index_vector(std::initializer_list<T> il)
        : base_(il)
    {
        check_invariants();
    }

    template<class Alloc>
        requires std::uses_allocator_v<ContainerT, Alloc>
    constexpr typed_index_vector(std::initializer_list<T> il, Alloc const& alloc)
        : base_(il, alloc)
    {
        check_invariants();
    }

    constexpr explicit typed_index_vector(base_type const& base)
        : base_(base)
    {
        check_invariants();
    }

    constexpr explicit typed_index_vector(base_type&& base) noexcept(std::is_nothrow_move_constructible_v<base_type>)
        : base_(std::move(base))
    {
        check_invariants();
    }

    constexpr ~typed_index_vector() = default;

    constexpr typed_index_vector& operator=(typed_index_vector const&) = default;
    constexpr typed_index_vector& operator=(typed_index_vector&&) = default;

    constexpr typed_index_vector& operator=(std::initializer_list<T> il)
    {
        check_invariants();
        base_ = il;
        return *this;
    }

    template<container::compatible_iterator<T> InputIt>
    constexpr void assign(InputIt first, InputIt last)
    {
        check_invariants();
        base_.assign(first, last);
    }

    template<container::compatible_range<T> R>
    constexpr void assign_range(R&& r)
    {
        check_invariants();
        base_.assign_range(std::forward<R>(r));
    }

    constexpr void assign(size_type n, T const& value)
    {
        check_invariants();
        base_.assign(n, value);
    }

    constexpr void assign(std::initializer_list<T> il)
    {
        check_invariants();
        base_.assign(il);
    }

    [[nodiscard]] constexpr auto get_allocator() const noexcept
        requires iris::container::allocator_aware<ContainerT>
    {
        return base_.get_allocator();
    }

    [[nodiscard]] constexpr base_type& base() & noexcept { return base_; }
    [[nodiscard]] constexpr base_type const& base() const& noexcept { return base_; }
    [[nodiscard]] constexpr base_type&& base() && noexcept { return std::move(base_); }
    [[nodiscard]] constexpr base_type const&& base() const&& noexcept { return std::move(base_); }

    [[nodiscard]] constexpr iterator begin() noexcept { return base_.begin(); }
    [[nodiscard]] constexpr const_iterator begin() const noexcept { return base_.begin(); }
    [[nodiscard]] constexpr iterator end() noexcept { return base_.end(); }
    [[nodiscard]] constexpr const_iterator end() const noexcept { return base_.end(); }
    [[nodiscard]] constexpr reverse_iterator rbegin() noexcept { return base_.rbegin(); }
    [[nodiscard]] constexpr const_reverse_iterator rbegin() const noexcept { return base_.rbegin(); }
    [[nodiscard]] constexpr reverse_iterator rend() noexcept { return base_.rend(); }
    [[nodiscard]] constexpr const_reverse_iterator rend() const noexcept { return base_.rend(); }

    [[nodiscard]] constexpr const_iterator cbegin() const noexcept { return base_.cbegin(); }
    [[nodiscard]] constexpr const_iterator cend() const noexcept { return base_.cend(); }
    [[nodiscard]] constexpr const_reverse_iterator crbegin() const noexcept { return base_.crbegin(); }
    [[nodiscard]] constexpr const_reverse_iterator crend() const noexcept { return base_.crend(); }

    [[nodiscard]] constexpr bool empty() const noexcept { return base_.empty(); }
    [[nodiscard]] constexpr size_type size() const noexcept { return base_.size(); }

    [[nodiscard]] constexpr size_type max_size() const noexcept
        requires iris::container::has_max_size<ContainerT>
    {
        return base_.max_size();
    }

    [[nodiscard]] constexpr size_type capacity() const noexcept
        requires iris::container::has_capacity<ContainerT>
    {
        return base_.capacity();
    }

    constexpr void resize(size_type n)
    {
        base_.resize(n);
    }

    constexpr void resize(size_type n, T const& value)
    {
        check_invariants();
        base_.resize(n, value);
    }

    constexpr void reserve(size_type n)
        requires iris::container::has_reserve<ContainerT, size_type>
    {
        base_.reserve(n);
    }

    constexpr void shrink_to_fit()
        requires iris::container::has_shrink_to_fit<ContainerT>
    {
        base_.shrink_to_fit();
    }

    [[nodiscard]] constexpr reference operator[](IndexT index)
        noexcept(noexcept(base_[static_cast<std::size_t>(index)]))
    {
        return base_[static_cast<std::size_t>(index)];
    }

    [[nodiscard]] constexpr const_reference operator[](IndexT index) const
        noexcept(noexcept(base_[static_cast<std::size_t>(index)]))
    {
        return base_[static_cast<std::size_t>(index)];
    }

    [[nodiscard]] constexpr reference at(IndexT index) { return base_.at(static_cast<std::size_t>(index)); }
    [[nodiscard]] constexpr const_reference at(IndexT index) const { return base_.at(static_cast<std::size_t>(index)); }
    [[nodiscard]] constexpr reference front() noexcept(noexcept(base_.front())) { return base_.front(); }
    [[nodiscard]] constexpr const_reference front() const noexcept(noexcept(base_.front())) { return base_.front(); }
    [[nodiscard]] constexpr reference back() noexcept(noexcept(base_.back())) { return base_.back(); }
    [[nodiscard]] constexpr const_reference back() const noexcept(noexcept(base_.back())) { return base_.back(); }

    [[nodiscard]] constexpr IndexT next_index() const noexcept(is_index_nothrow_from_size)
    {
        return static_cast<IndexT>(static_cast<std::size_t>(base_.size()));
    }

    [[nodiscard]] constexpr IndexT index_of(const_iterator pos) const
        noexcept(noexcept(static_cast<IndexT>(static_cast<std::size_t>(pos - base_.begin()))))
    {
        return static_cast<IndexT>(static_cast<std::size_t>(pos - base_.begin()));
    }

    [[nodiscard]] constexpr auto indices() const
        noexcept(
            is_index_nothrow_from_size &&
            std::is_nothrow_default_constructible_v<IndexT> &&
            std::is_nothrow_copy_constructible_v<IndexT>
        )
        requires std::weakly_incrementable<IndexT>
    {
        return std::views::iota(IndexT{}, this->next_index());
    }

    [[nodiscard]] constexpr auto indexed() & noexcept
    {
        return typed_index_vector::make_indexed_view(base_.begin(), base_.end());
    }

    [[nodiscard]] constexpr auto indexed() const& noexcept
    {
        return typed_index_vector::make_indexed_view(base_.begin(), base_.end());
    }

    constexpr void indexed() const&& = delete;

    [[nodiscard]] constexpr T* data() noexcept { return base_.data(); }
    [[nodiscard]] constexpr T const* data() const noexcept { return base_.data(); }

    template<class... Args>
    constexpr reference emplace_back(Args&&... args)
    {
        check_invariants();
        return base_.emplace_back(std::forward<Args>(args)...);
    }

    template<class... Args>
    constexpr indexed_value<IndexT, reference> emplace_back_indexed(Args&&... args)
    {
        check_invariants();
        IndexT const index = this->next_index();
        return {index, base_.emplace_back(std::forward<Args>(args)...)};
    }

    constexpr void push_back(T const& value)
    {
        check_invariants();
        base_.push_back(value);
    }

    constexpr void push_back(T&& value)
    {
        check_invariants();
        base_.push_back(std::move(value));
    }

    template<container::compatible_range<T> R>
    constexpr void append_range(R&& r)
    {
        check_invariants();
        base_.append_range(std::forward<R>(r));
    }

    template<class... Args>
        requires iris::container::has_try_emplace_back<ContainerT, Args...>
    [[nodiscard]] constexpr pointer try_emplace_back(Args&&... args)
    {
        check_invariants();
        return base_.try_emplace_back(std::forward<Args>(args)...);
    }

    [[nodiscard]] constexpr pointer try_push_back(T const& value)
        requires iris::container::has_try_push_back<ContainerT, T const&>
    {
        check_invariants();
        return base_.try_push_back(value);
    }

    [[nodiscard]] constexpr pointer try_push_back(T&& value)
        requires iris::container::has_try_push_back<ContainerT, T>
    {
        check_invariants();
        return base_.try_push_back(std::move(value));
    }

    template<container::compatible_range<T> R>
        requires iris::container::has_try_append_range<ContainerT, R>
    [[nodiscard]] constexpr std::ranges::borrowed_iterator_t<R> try_append_range(R&& r)
    {
        check_invariants();
        return base_.try_append_range(std::forward<R>(r));
    }

    template<class... Args>
        requires iris::container::has_unchecked_emplace_back<ContainerT, Args...>
    constexpr reference unchecked_emplace_back(Args&&... args)
    {
        check_invariants();
        return base_.unchecked_emplace_back(std::forward<Args>(args)...);
    }

    constexpr reference unchecked_push_back(T const& value)
        requires iris::container::has_unchecked_push_back<ContainerT, T const&>
    {
        check_invariants();
        return base_.unchecked_push_back(value);
    }

    constexpr reference unchecked_push_back(T&& value)
        requires iris::container::has_unchecked_push_back<ContainerT, T>
    {
        check_invariants();
        return base_.unchecked_push_back(std::move(value));
    }

    constexpr void pop_back()
    {
        base_.pop_back();
    }

    template<class... Args>
    constexpr iterator emplace(const_iterator pos, Args&&... args)
    {
        check_invariants();
        return base_.emplace(pos, std::forward<Args>(args)...);
    }

    constexpr iterator insert(const_iterator pos, T const& value)
    {
        check_invariants();
        return base_.insert(pos, value);
    }

    constexpr iterator insert(const_iterator pos, T&& value)
    {
        check_invariants();
        return base_.insert(pos, std::move(value));
    }

    constexpr iterator insert(const_iterator pos, size_type n, T const& value)
    {
        check_invariants();
        return base_.insert(pos, n, value);
    }

    template<container::compatible_iterator<T> InputIt>
    constexpr iterator insert(const_iterator pos, InputIt first, InputIt last)
    {
        check_invariants();
        return base_.insert(pos, first, last);
    }

    template<container::compatible_range<T> R>
    constexpr iterator insert_range(const_iterator pos, R&& r)
    {
        check_invariants();
        return base_.insert_range(pos, std::forward<R>(r));
    }

    constexpr iterator insert(const_iterator pos, std::initializer_list<T> il)
    {
        check_invariants();
        return base_.insert(pos, il);
    }

    constexpr iterator erase(const_iterator pos)
    {
        return base_.erase(pos);
    }

    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        return base_.erase(first, last);
    }

    constexpr void swap(typed_index_vector& other)
        noexcept(noexcept(base_.swap(other.base_)))
    {
        base_.swap(other.base_);
    }

    constexpr void clear() noexcept
    {
        base_.clear();
    }

    constexpr void flip()
        noexcept(noexcept(base_.flip()))
        requires iris::container::has_flip<ContainerT>
    {
        base_.flip();
    }

private:
    static constexpr bool is_index_nothrow_from_size = noexcept(static_cast<IndexT>(std::declval<std::size_t>()));

    static constexpr void check_invariants() noexcept
    {
        static_assert(std::same_as<T, value_type>);
    }

    template<class It>
    [[nodiscard]] static constexpr auto make_indexed_view(It first, It last) noexcept
    {
        using indexed_type = indexed_value<IndexT, std::iter_reference_t<It>>;
        return std::views::iota(first, last)
            | std::views::transform(
                [first](It const& it)
                    noexcept(noexcept(indexed_type{static_cast<IndexT>(static_cast<std::size_t>(it - first)), *it}))
                    -> indexed_type
                {
                    return {static_cast<IndexT>(static_cast<std::size_t>(it - first)), *it};
                }
            );
    }

    base_type base_;
};

template<class IndexT, class T, class ContainerT>
constexpr void swap(typed_index_vector<IndexT, T, ContainerT>& x, typed_index_vector<IndexT, T, ContainerT>& y)
    noexcept(noexcept(x.swap(y)))
{
    x.swap(y);
}

template<class IndexT, class T, class ContainerT>
[[nodiscard]] constexpr bool
operator==(typed_index_vector<IndexT, T, ContainerT> const& x, typed_index_vector<IndexT, T, ContainerT> const& y)
    // cannot be noexcept for recursive types
{
    return x.base() == y.base();
}

template<class IndexT, class T, class ContainerT>
[[nodiscard]] constexpr cmp::synth_three_way_result<T>
operator<=>(typed_index_vector<IndexT, T, ContainerT> const& x, typed_index_vector<IndexT, T, ContainerT> const& y)
    // cannot be noexcept for recursive types
{
    return x.base() <=> y.base();
}

#if __cpp_lib_algorithm_default_value_type >= 202403L
template<class IndexT, class T, class ContainerT, class U = T>
#else
template<class IndexT, class T, class ContainerT, class U>
#endif
constexpr typed_index_vector<IndexT, T, ContainerT>::size_type
erase(typed_index_vector<IndexT, T, ContainerT>& c, U const& value)
{
    auto const it = std::remove(c.begin(), c.end(), value);
    auto const removed = std::distance(it, c.end());
    c.erase(it, c.end());
    return static_cast<typed_index_vector<IndexT, T, ContainerT>::size_type>(removed);
}

template<class IndexT, class T, class ContainerT, class Predicate>
constexpr typed_index_vector<IndexT, T, ContainerT>::size_type
erase_if(typed_index_vector<IndexT, T, ContainerT>& c, Predicate pred)
{
    auto const it = std::remove_if(c.begin(), c.end(), pred);
    auto const removed = std::distance(it, c.end());
    c.erase(it, c.end());
    return static_cast<typed_index_vector<IndexT, T, ContainerT>::size_type>(removed);
}

} // iris

template<class IndexT, class T, class ContainerT, class Alloc>
struct std::uses_allocator<iris::typed_index_vector<IndexT, T, ContainerT>, Alloc>
    : std::uses_allocator<ContainerT, Alloc>::type
{};

template<class IndexT, class T, class ContainerT>
    requires iris::is_hash_enabled_v<ContainerT>
struct std::hash<iris::typed_index_vector<IndexT, T, ContainerT>>
{
    [[nodiscard]] static std::size_t operator()(iris::typed_index_vector<IndexT, T, ContainerT> const& vec)
        noexcept(iris::is_nothrow_hashable_v<ContainerT>)
    {
        return std::hash<ContainerT>{}(vec.base());
    }
};

template<class IndexT, class T, class ContainerT>
    requires (!iris::is_hash_enabled_v<ContainerT>) && iris::is_hash_enabled_v<T>
struct std::hash<iris::typed_index_vector<IndexT, T, ContainerT>>
{
    [[nodiscard]] static std::size_t operator()(iris::typed_index_vector<IndexT, T, ContainerT> const& vec)
        noexcept(noexcept(iris::hash_value(vec.base())))
    {
        return iris::hash_value(vec.base());
    }
};

#endif
