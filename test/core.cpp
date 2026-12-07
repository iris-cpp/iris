// SPDX-License-Identifier: MIT

#include "iris_test.hpp"

#include <iris/type_traits.hpp>
#include <iris/requirements.hpp>
#include <iris/compare.hpp>
#include <iris/string.hpp>
#include <iris/fixed_string.hpp>
#include <iris/exception.hpp>
#include <iris/hash.hpp>
#include <iris/container/traits.hpp>

#include <concepts>
#include <string>
#include <string_view>
#include <utility>
#include <tuple>
#include <type_traits>
#include <ranges>
#include <array>
#include <vector>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>

namespace unit_test {

TEST_CASE("EBO")
{
    // https://learn.microsoft.com/en-us/cpp/cpp/empty-bases

    struct Empty1 {};
    STATIC_CHECK(sizeof(Empty1) == 1);

    struct Struct1 { char c; };
    STATIC_CHECK(sizeof(Struct1) == 1);

    struct Derived1 : Empty1 { char c; };
    STATIC_CHECK(sizeof(Derived1) == 1);

    struct Empty2 : Empty1 {};
    struct Derived2 : Empty2 { char c; };
    STATIC_CHECK(sizeof(Derived2) == 1);

    struct Empty3 {};
    struct Derived3 : Empty2, Empty3 { char c; };
    struct Derived4 : Empty2, Empty3 { std::int32_t i; };
    struct Struct2 : Struct1, Empty1 {};
    STATIC_CHECK(sizeof(Struct2) == 1);

#if !IRIS_COMPILER_STRICTLY_MSVC
    STATIC_CHECK(sizeof(Derived3) == 1);
    STATIC_CHECK(sizeof(Derived4) == 4);
#endif

    struct IRIS_EBO Derived3_fixed : Empty2, Empty3 { char c; };
    STATIC_CHECK(sizeof(Derived3_fixed) == 1);

    struct IRIS_EBO Derived4_fixed : Empty2, Empty3 { std::int32_t i; };
    STATIC_CHECK(sizeof(Derived4_fixed) == 4);

    struct IRIS_EBO Derived5 : Derived4 {};
#if !IRIS_COMPILER_STRICTLY_MSVC
    STATIC_CHECK(sizeof(Derived5) == 4);
#endif

    struct Derived5_fixed : Derived4_fixed {};
    STATIC_CHECK(sizeof(Derived5_fixed) == 4);
}

TEST_CASE("Cpp17EqualityComparable")
{
    STATIC_REQUIRE(iris::req::Cpp17EqualityComparable<int>);
    {
        struct S
        {
            bool operator==(S const&) const { return true; }
        };
        STATIC_REQUIRE(iris::req::Cpp17EqualityComparable<S>);
    }
    {
        struct S
        {
            bool operator==(S const&) const = delete;
        };
        STATIC_REQUIRE(!iris::req::Cpp17EqualityComparable<S>);
    }
}

TEST_CASE("Cpp17LessThanComparable")
{
    STATIC_REQUIRE(iris::req::Cpp17LessThanComparable<int>);
    {
        struct S
        {
            bool operator<(S const&) const { return false; }
        };
        STATIC_REQUIRE(iris::req::Cpp17LessThanComparable<S>);
    }
    {
        struct S
        {
            bool operator<(S const&) const = delete;
        };
        STATIC_REQUIRE(!iris::req::Cpp17LessThanComparable<S>);
    }
}

TEST_CASE("Cpp17DefaultConstructible")
{
    STATIC_REQUIRE(iris::req::Cpp17DefaultConstructible<int>);
    {
        using T = int const;
        STATIC_REQUIRE(std::is_default_constructible_v<T>);
        // ReSharper disable once CppStaticAssertFailure
        STATIC_REQUIRE(!std::default_initializable<T>);
        // ReSharper disable once CppStaticAssertFailure
        STATIC_REQUIRE(!iris::req::Cpp17DefaultConstructible<T>);
    }
    {
        using T = int const[10];
        STATIC_REQUIRE(std::is_default_constructible_v<T>);
        STATIC_REQUIRE(!iris::req::Cpp17DefaultConstructible<T>);
    }
    {
        struct S
        {
            S() = delete;
        };
        STATIC_REQUIRE(!std::is_default_constructible_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17DefaultConstructible<S>);
    }
}

TEST_CASE("Cpp17MoveConstructible")
{
    STATIC_REQUIRE(iris::req::Cpp17MoveConstructible<int>);
    {
        using T = int const;
        STATIC_REQUIRE(std::is_move_constructible_v<T>);
        STATIC_REQUIRE(iris::req::Cpp17MoveConstructible<T>);
    }
    {
        using T = int const[10];
        STATIC_REQUIRE(!std::is_move_constructible_v<T>);
        STATIC_REQUIRE(!std::move_constructible<T>);
        STATIC_REQUIRE(!iris::req::Cpp17MoveConstructible<T>);
    }
    {
        struct S
        {
            S(S&&) = delete;
        };
        STATIC_REQUIRE(!std::is_move_constructible_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17MoveConstructible<S>);
    }
    {
        struct S
        {
            explicit S(S&&) noexcept {}
        };
        STATIC_REQUIRE(std::is_move_constructible_v<S>);
        STATIC_REQUIRE(!std::move_constructible<S>);
        STATIC_REQUIRE(!iris::req::Cpp17MoveConstructible<S>);
    }
}

TEST_CASE("Cpp17CopyConstructible")
{
    STATIC_REQUIRE(iris::req::Cpp17CopyConstructible<int>);
    {
        using T = int const;
        STATIC_REQUIRE(std::is_copy_constructible_v<T>);
        STATIC_REQUIRE(iris::req::Cpp17CopyConstructible<T>);
    }
    {
        using T = int const[10];
        STATIC_REQUIRE(!std::is_copy_constructible_v<T>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyConstructible<T>);
    }
    {
        struct S
        {
            int const t[10];  // NOLINT(cppcoreguidelines-avoid-const-or-ref-data-members)
        };
        STATIC_REQUIRE(std::is_copy_constructible_v<S>);
        STATIC_REQUIRE(iris::req::Cpp17CopyConstructible<S>);
    }
    {
        struct S
        {
            S(S&&) = default;
            S(S const&) = delete;
        };
        STATIC_REQUIRE(!std::is_copy_constructible_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyConstructible<S>);
    }
    {
        struct S
        {
            S(S&&) = delete;
            S(S const&) = default;
        };
        STATIC_REQUIRE(std::is_copy_constructible_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyConstructible<S>);
    }
    {
        struct S
        {
            explicit S(S const&) {}  // NOLINT(modernize-use-equals-default)
        };
        STATIC_REQUIRE(std::is_copy_constructible_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyConstructible<S>);
    }
    {
        struct S
        {
            S(S&) = delete;
            S(S const&) {}  // NOLINT(modernize-use-equals-default)
            S(S const&&) noexcept {}
        };
        STATIC_REQUIRE(std::is_copy_constructible_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyConstructible<S>);
    }
    {
        struct S
        {
            S(S&) {}  // NOLINT(modernize-use-equals-default)
            S(S const&) = delete;
            S(S const&&) noexcept {}
        };
        STATIC_REQUIRE(!std::is_copy_constructible_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyConstructible<S>);
    }
    {
        struct S
        {
            S(S&) {}  // NOLINT(modernize-use-equals-default)
            S(S const&) {}  // NOLINT(modernize-use-equals-default)
            S(S const&&) = delete;
        };
        STATIC_REQUIRE(std::is_copy_constructible_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyConstructible<S>);
    }
}

TEST_CASE("Cpp17MoveAssignable")
{
    STATIC_REQUIRE(iris::req::Cpp17MoveAssignable<int>);
    {
        using T = int const;
        STATIC_REQUIRE(!std::is_move_assignable_v<T>);
        STATIC_REQUIRE(!std::assignable_from<T&, T&&>);
        STATIC_REQUIRE(!iris::req::Cpp17MoveAssignable<T>);
    }
    {
        using T = int const [10];
        STATIC_REQUIRE(!std::is_move_assignable_v<T>);
        STATIC_REQUIRE(!std::assignable_from<T&, T&&>);
        STATIC_REQUIRE(!iris::req::Cpp17MoveAssignable<T>);
    }
    {
        struct S
        {
            S& operator=(S&&) = delete;
        };
        STATIC_REQUIRE(!std::is_move_assignable_v<S>);
        STATIC_REQUIRE(!std::assignable_from<S&, S&&>);
        STATIC_REQUIRE(!iris::req::Cpp17MoveAssignable<S>);
    }
}

TEST_CASE("Cpp17CopyAssignable")
{
    STATIC_REQUIRE(iris::req::Cpp17CopyAssignable<int>);
    {
        using T = int const;
        STATIC_REQUIRE(!std::is_copy_assignable_v<T>);
        STATIC_REQUIRE(!std::assignable_from<T&, T const&>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyAssignable<T>);
    }
    {
        using T = int const [10];
        STATIC_REQUIRE(!std::is_copy_assignable_v<T>);
        STATIC_REQUIRE(!std::assignable_from<T&, T const&>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyAssignable<T>);
    }
    {
        struct S
        {
            S& operator=(S const&) = delete;
        };
        STATIC_REQUIRE(!std::is_copy_assignable_v<S>);
        STATIC_REQUIRE(!std::assignable_from<S&, S const&>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyAssignable<S>);
    }
    {
        struct S
        {
            S& operator=(S&) = delete;
            S& operator=(S const&) { return *this; }  // NOLINT(modernize-use-equals-default)
            S& operator=(S const&&) noexcept { return *this; }  // NOLINT(misc-unconventional-assign-operator)
        };
        STATIC_REQUIRE(std::is_copy_assignable_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyAssignable<S>);
    }
    {
        struct S
        {
            S& operator=(S&) { return *this; }  // NOLINT(modernize-use-equals-default, misc-unconventional-assign-operator)
            S& operator=(S const&) = delete;
            S& operator=(S const&&) noexcept { return *this; }  // NOLINT(misc-unconventional-assign-operator)
        };
        STATIC_REQUIRE(!std::is_copy_assignable_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyAssignable<S>);
    }
    {
        struct S
        {
            S& operator=(S&) { return *this; }  // NOLINT(misc-unconventional-assign-operator, modernize-use-equals-default)
            S& operator=(S const&) { return *this; }  // NOLINT(modernize-use-equals-default)
            S& operator=(S const&&) = delete;
        };
        STATIC_REQUIRE(std::is_copy_assignable_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyAssignable<S>);
    }
    {
        struct S
        {
            S& operator=(S const&) { return *this; }  // NOLINT(modernize-use-equals-default)
            S& operator=(S&&) = delete;
        };
        STATIC_REQUIRE(std::is_copy_assignable_v<S>);
        STATIC_REQUIRE(!iris::req::Cpp17CopyAssignable<S>);
    }
}

TEST_CASE("Cpp17Destructible")
{
    STATIC_REQUIRE(iris::req::Cpp17Destructible<int>);
    {
        struct S
        {
            ~S() {}  // NOLINT(modernize-use-equals-default)
        };
        STATIC_REQUIRE(std::is_nothrow_destructible_v<S>);
        STATIC_REQUIRE(iris::req::Cpp17Destructible<S>);
    }
    {
        struct S
        {
            ~S() noexcept(true) {}  // NOLINT(modernize-use-equals-default)
        };
        STATIC_REQUIRE(std::is_nothrow_destructible_v<S>);
        STATIC_REQUIRE(iris::req::Cpp17Destructible<S>);
    }
    {
        struct S
        {
            ~S() noexcept(false) {}  // NOLINT(modernize-use-equals-default)
        };
        STATIC_REQUIRE(std::is_destructible_v<S>);
        STATIC_REQUIRE(!std::is_nothrow_destructible_v<S>);
        STATIC_REQUIRE(iris::req::Cpp17Destructible<S>); // noexcept(false) should still satisfy this, as long as the exception is not propagated

        // Cpp17Destructible is NOT the same as std::destructible
        STATIC_REQUIRE(!std::destructible<S>); // noexcept(false) is not satisfied
    }
    {
        // https://eel.is/c++draft/utility.arg.requirements#tab:cpp17.destructible-row-3-column-1-note-3
        // > Array types and non-object types are not Cpp17Destructible.

        STATIC_REQUIRE(!iris::req::Cpp17Destructible<int[]>);
        STATIC_REQUIRE(!iris::req::Cpp17Destructible<int[1]>);
        STATIC_REQUIRE(!iris::req::Cpp17Destructible<void>);
        STATIC_REQUIRE(!iris::req::Cpp17Destructible<int&>);

        // Cpp17Destructible is NOT the same as std::destructible
        STATIC_REQUIRE(!std::destructible<int[]>);
        STATIC_REQUIRE( std::destructible<int[1]>);
        STATIC_REQUIRE(!std::destructible<void>);
        STATIC_REQUIRE( std::destructible<int&>);
    }
    {
        // Pointer types *should* be destructible
        STATIC_REQUIRE(iris::req::Cpp17Destructible<int*>);

        struct Class;
        STATIC_REQUIRE(iris::req::Cpp17Destructible<Class*>);
    }
}

namespace {

struct NonMovable
{
    NonMovable() {}  // NOLINT(modernize-use-equals-default)
    NonMovable(NonMovable const&) = delete;
    NonMovable(NonMovable&&) = delete;
    NonMovable& operator=(NonMovable const&) = delete;
    NonMovable& operator=(NonMovable&&) = delete;
    ~NonMovable() {}  // NOLINT(modernize-use-equals-default)
};

struct S
{
    [[maybe_unused]] NonMovable nm;
};

struct Ss
{
    [[maybe_unused]] NonMovable nm;
    friend void swap(Ss&, Ss&) noexcept {}
};

} // anonymous

TEST_CASE("Cpp17Swappable")
{
    STATIC_REQUIRE(iris::req::Cpp17Swappable<int>);
    {
        STATIC_REQUIRE(!std::is_swappable_v<S&>);
        STATIC_REQUIRE(!iris::req::Cpp17Swappable<S>);
    }
    {
        STATIC_REQUIRE(std::is_swappable_v<Ss&>);
        STATIC_REQUIRE(iris::req::Cpp17Swappable<Ss>);

        Ss a, b;
        using std::swap;
        swap(a, b);
    }
}

TEST_CASE("synth_three_way")
{
    struct NoThreeWay
    {
        int value = 0;

        constexpr bool operator<(NoThreeWay const& other) const noexcept
        {
            return value < other.value;
        }
    };

    static_assert(!std::three_way_comparable<NoThreeWay>);
    static_assert(!std::three_way_comparable_with<NoThreeWay, NoThreeWay>);

    STATIC_CHECK(std::same_as<iris::cmp::synth_three_way_result<NoThreeWay>, std::weak_ordering>);
    STATIC_CHECK(noexcept(iris::cmp::synth_three_way{}(NoThreeWay{0}, NoThreeWay{1})));
    STATIC_CHECK(iris::cmp::synth_three_way{}(NoThreeWay{0}, NoThreeWay{1}) == std::weak_ordering::less);
}

TEST_CASE("StringLike")
{
    STATIC_CHECK(iris::StringLike<char const*>);
    STATIC_CHECK(iris::StringLike<wchar_t const*>);
    STATIC_CHECK(iris::StringLike<char8_t const*>);
    STATIC_CHECK(iris::StringLike<char16_t const*>);
    STATIC_CHECK(iris::StringLike<char32_t const*>);

    STATIC_CHECK(iris::StringLike<std::string>);
    STATIC_CHECK(iris::StringLike<std::wstring>);
    STATIC_CHECK(iris::StringLike<std::u8string>);
    STATIC_CHECK(iris::StringLike<std::u16string>);
    STATIC_CHECK(iris::StringLike<std::u32string>);

    STATIC_CHECK(iris::StringLike<std::string_view>);
    STATIC_CHECK(iris::StringLike<std::wstring_view>);
    STATIC_CHECK(iris::StringLike<std::u8string_view>);
    STATIC_CHECK(iris::StringLike<std::u16string_view>);
    STATIC_CHECK(iris::StringLike<std::u32string_view>);

    struct InvalidValueRange
    {
        struct Invalid { Invalid(Invalid const&) = delete; };

        using value_type = Invalid;
        value_type const* begin() const { return nullptr; }
        value_type const* end() const { return nullptr; }
        std::size_t size() const { return 0; }
    };
    static_assert(std::ranges::sized_range<InvalidValueRange>);
    static_assert(std::ranges::contiguous_range<InvalidValueRange>);

    // hard error as per [strings.general]/1
    //std::basic_string_view sv{InvalidValueRange{}};

    // should NOT yield hard error
    STATIC_CHECK(!iris::StringLike<InvalidValueRange>);
}

TEST_CASE("fixed_string")
{
    using namespace std::string_view_literals;
    constexpr iris::fixed_string str = "foobar";
    CHECK((std::ranges::equal(str, "foobar"sv)));
}


#define IRIS_TEST_THROWF(expected, E, ...) \
    CHECK_THROWS_AS( \
        ([]{ \
            try { \
                iris::throwf<E>(__VA_ARGS__); \
            } catch (std::exception const& e) { \
                CHECK(e.what() == std::string_view{expected}); \
                throw; \
            } \
        })(), \
        E \
    )

TEST_CASE("throwf")
{
    class my_exception : public std::runtime_error
    {
    public:
        my_exception(std::string const& name, std::string const& message)
            : runtime_error(name + ": " + message)
        {}
    };

    IRIS_TEST_THROWF("foo", std::runtime_error, "foo");
    IRIS_TEST_THROWF("foo", std::runtime_error, std::string{"foo"});
    IRIS_TEST_THROWF("foo", std::runtime_error, std::string{"foo"}.c_str());
    IRIS_TEST_THROWF("foo", std::runtime_error, std::string_view{"foo"});
    IRIS_TEST_THROWF("{}", std::runtime_error, "{}");
    IRIS_TEST_THROWF("42", std::runtime_error, "{}", 42);
    IRIS_TEST_THROWF("foo", std::runtime_error, "{}", "foo");
    IRIS_TEST_THROWF("foo", std::runtime_error, "{}", std::string{"foo"});
    IRIS_TEST_THROWF("foo", std::runtime_error, "{}", std::string{"foo"}.c_str());
    IRIS_TEST_THROWF("foo", std::runtime_error, "{}", std::string_view{"foo"});

    IRIS_TEST_THROWF("{}: bar", my_exception, "{}", "bar");
    IRIS_TEST_THROWF("foo: bar", my_exception, "foo", "bar");

    // constructible with argument
    IRIS_TEST_THROWF("foobar", std::runtime_error, "foobar");

    // constructible with format string
    IRIS_TEST_THROWF("33 - 4", std::runtime_error, "{} - {}", 33, 4);

    CHECK_THROWS_AS(
        ([]{
            try {
                iris::throwf<std::system_error>(std::make_error_code(std::errc::invalid_argument), "{}", 42);
            } catch (std::system_error const& e) {
                CHECK(e.code() == std::make_error_code(std::errc::invalid_argument));
                throw;
            }
        })(),
        std::system_error
    );

    CHECK_THROWS_AS(
        ([]{
            try {
                iris::throwf<std::system_error>(33 - 4, std::generic_category(), "{}", 42);
            } catch (std::system_error const& e) {
                CHECK((e.code() == std::error_code{33 - 4, std::generic_category()}));
                throw;
            }
        })(),
        std::system_error
    );
}

} // unit_test

namespace unit_test {

struct HashSpecializedRange
{
    int const* begin() const { return nullptr; }
    int const* end() const { return nullptr; }
};

} // unit_test

template<>
struct std::hash<unit_test::HashSpecializedRange>
{
    static std::size_t operator()(unit_test::HashSpecializedRange const&)
    {
        return 114514uz;
    }
};

namespace unit_test {

TEST_CASE("hash")
{
    static_assert(iris::hash_all(std::vector<int>{}) == 0);
    {
        int const value = 0;
        CHECK(iris::hash_all(value) == iris::hash_value(value));
        CHECK(iris::hash_all(value) == std::hash<int>{}(value));
    }
    {
        std::vector<int> const vec{1};
        CHECK(iris::hash_all(vec) == iris::hash_combine(0uz, iris::hash_value(1)));
    }
    {
        std::vector<int> const vec{1, 2};
        CHECK(iris::hash_all(vec) == iris::hash_combine(iris::hash_combine(0uz, iris::hash_value(1)), iris::hash_value(2)));
    }

    {
        static_assert(std::ranges::input_range<HashSpecializedRange const>);
        CHECK(iris::hash_value(HashSpecializedRange{}) == 114514uz); // NOT `0`
    }
}

struct AdlHashed
{
    friend std::size_t hash_value(AdlHashed const&) { return 42; }
};

struct NotHashable {};

struct TupleLikeRecord
{
    int id = 0;
    int value = 0;

    template<std::size_t I>
    int const& get() const { return I == 0 ? id : value; }
};

struct ListedUnorderedSet
{
    std::vector<int> elements;

    auto begin() const { return elements.begin(); }
    auto end() const { return elements.end(); }
};

} // unit_test

template<>
struct std::tuple_size<unit_test::TupleLikeRecord> : std::integral_constant<std::size_t, 2>
{};

template<std::size_t I>
struct std::tuple_element<I, unit_test::TupleLikeRecord>
{
    using type = int;
};

template<>
struct iris::container::is_unordered_container<unit_test::ListedUnorderedSet> : std::true_type
{};

namespace unit_test {

TEST_CASE("hash tuple")
{
    CHECK(iris::hash_value(std::pair<int, int>{1, 2}) == iris::hash_all(1, 2));
    CHECK(iris::hash_value(std::pair<int const, std::string>{1, "a"}) == iris::hash_all(1, std::string{"a"}));
    CHECK(iris::hash_value(std::tuple<int>{1}) == iris::hash_all(1));
    CHECK(iris::hash_value(std::tuple<int, std::string, int>{1, "a", 2}) == iris::hash_all(1, std::string{"a"}, 2));
    CHECK(iris::hash_value(std::tuple<>{}) == 0uz);

    int const referenced = 1;
    CHECK(iris::hash_value(std::tuple<int const&, int>{referenced, 2}) == iris::hash_all(1, 2));

    CHECK(iris::hash_value(std::tuple<std::pair<int, int>, int>{{1, 2}, 3}) == iris::hash_all(std::pair<int, int>{1, 2}, 3));
    CHECK(iris::hash_value(std::pair<AdlHashed, int>{}) == iris::hash_all(AdlHashed{}, 0));

    STATIC_CHECK(!std::invocable<decltype(iris::hash_value), std::pair<NotHashable, int> const&>);
    STATIC_CHECK(!std::invocable<decltype(iris::hash_value), std::tuple<int, NotHashable> const&>);

    auto const [id, value] = TupleLikeRecord{1, 2};
    CHECK(id == 1);
    CHECK(value == 2);
    STATIC_CHECK(!std::invocable<decltype(iris::hash_value), TupleLikeRecord const&>);
}

TEST_CASE("hash unordered container")
{
    {
        std::unordered_set<int> a{1, 2, 3};
        std::unordered_set<int> b;
        b.insert(3);
        b.insert(1);
        b.insert(2);
        b.rehash(64);
        REQUIRE(a == b);
        CHECK(iris::hash_value(a) == iris::hash_value(b));
    }
    {
        std::unordered_map<int, std::string> a{{1, "a"}, {2, "b"}, {3, "c"}};
        std::unordered_map<int, std::string> b;
        b.emplace(3, "c");
        b.emplace(1, "a");
        b.emplace(2, "b");
        b.rehash(64);
        REQUIRE(a == b);
        CHECK(iris::hash_value(a) == iris::hash_value(b));
    }
    {
        std::unordered_multiset<int> a{1, 1, 2};
        std::unordered_multiset<int> b;
        b.insert(2);
        b.insert(1);
        b.insert(1);
        b.rehash(64);
        REQUIRE(a == b);
        CHECK(iris::hash_value(a) == iris::hash_value(b));
    }
    CHECK(iris::hash_value(ListedUnorderedSet{{1, 2, 3}}) == iris::hash_value(ListedUnorderedSet{{3, 1, 2}}));
}

TEST_CASE("hash ordered container")
{
    CHECK(iris::hash_value(std::map<int, int>{{1, 2}, {3, 4}}) == iris::hash_value(std::vector<std::pair<int, int>>{{1, 2}, {3, 4}}));
    CHECK(iris::hash_value(std::set<int>{2, 1}) == iris::hash_value(std::vector<int>{1, 2}));
    CHECK(iris::hash_value(std::array<int, 2>{1, 2}) == iris::hash_value(std::vector<int>{1, 2}));
}

} // unit_test
