// SPDX-License-Identifier: MIT

#include <iris/pp/add.hpp>
#include <iris/pp/bool.hpp>
#include <iris/pp/cat.hpp>
#include <iris/pp/comma.hpp>
#include <iris/pp/decrement.hpp>
#include <iris/pp/for.hpp>
#include <iris/pp/if.hpp>
#include <iris/pp/increment.hpp>
#include <iris/pp/not_equal.hpp>
#include <iris/pp/rec.hpp>
#include <iris/pp/repeat.hpp>
#include <iris/pp/seq.hpp>
#include <iris/pp/stringize.hpp>
#include <iris/pp/sub.hpp>
#include <iris/pp/tuple.hpp>
#include <iris/pp/va.hpp>
#include <iris/pp/while.hpp>
#include <iris/pp/overload.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <iterator>
#include <ranges>

using namespace std::string_view_literals;

#define IRIS_TEST_0_TO_63 \
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, \
    16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, \
    32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, \
    48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63

#define IRIS_TEST_REPEAT_INNER(j, i) constexpr int IRIS_PP_CAT(IRIS_PP_CAT(IRIS_PP_CAT(baz_, i), _), j) = i * 10 + j;
#define IRIS_TEST_REPEAT_OUTER(i, d) IRIS_PP_REPEAT(i, IRIS_TEST_REPEAT_INNER, i)

#define IRIS_TEST_REPEAT_DECLARE_VAR(index, name) constexpr int IRIS_PP_CAT(name, index) = index;

#define IRIS_TEST_REPEAT_LIST(index, data) data + index,

#define IRIS_TEST_REPEAT_LEVEL_3(k, ij) constexpr int IRIS_PP_CAT(IRIS_PP_CAT(qux_, ij), k) = 1;
#define IRIS_TEST_REPEAT_LEVEL_2(j, i) IRIS_PP_REPEAT(1, IRIS_TEST_REPEAT_LEVEL_3, IRIS_PP_CAT(IRIS_PP_CAT(i, _), j))
#define IRIS_TEST_REPEAT_LEVEL_1(i, d) IRIS_PP_REPEAT(1, IRIS_TEST_REPEAT_LEVEL_2, i)

TEST_CASE("repeat", "[preprocess]")
{
    IRIS_PP_REPEAT(5, IRIS_TEST_REPEAT_DECLARE_VAR, foo)
    STATIC_CHECK(foo0 == 0);
    STATIC_CHECK(foo1 == 1);
    STATIC_CHECK(foo2 == 2);
    STATIC_CHECK(foo3 == 3);
    STATIC_CHECK(foo4 == 4);

    IRIS_PP_REPEAT_FROM_TO(3, 5, IRIS_TEST_REPEAT_DECLARE_VAR, bar)
    STATIC_CHECK(bar3 == 3);
    STATIC_CHECK(bar4 == 4);

    IRIS_PP_REPEAT(3, IRIS_TEST_REPEAT_OUTER, data)
    STATIC_CHECK(baz_1_0 == 10);
    STATIC_CHECK(baz_2_0 == 20);
    STATIC_CHECK(baz_2_1 == 21);

    IRIS_PP_REPEAT_FROM_TO(1, 3, IRIS_TEST_REPEAT_LEVEL_1, data)
    STATIC_CHECK(qux_1_00 == 1);
    STATIC_CHECK(qux_2_00 == 1);

    {
        constexpr int arr[]{IRIS_PP_REPEAT(64, IRIS_TEST_REPEAT_LIST, 100)};
        STATIC_CHECK(std::ranges::equal(arr, std::views::iota(100, 164)));
    }
    {
        constexpr int arr[]{IRIS_PP_REPEAT_FROM_TO(1, 64, IRIS_TEST_REPEAT_LIST, 100)};
        STATIC_CHECK(std::ranges::equal(arr, std::views::iota(101, 164)));
    }
}
#undef IRIS_TEST_REPEAT_INNER
#undef IRIS_TEST_REPEAT_OUTER
#undef IRIS_TEST_REPEAT_DECLARE_VAR
#undef IRIS_TEST_REPEAT_LIST
#undef IRIS_TEST_REPEAT_LEVEL_3
#undef IRIS_TEST_REPEAT_LEVEL_2
#undef IRIS_TEST_REPEAT_LEVEL_1

TEST_CASE("tuple", "[preprocess]")
{
    STATIC_CHECK(IRIS_PP_TUPLE_SIZE(()) == 0);
    STATIC_CHECK(IRIS_PP_TUPLE_SIZE((a1)) == 1);
    STATIC_CHECK(IRIS_PP_TUPLE_SIZE((a1, a2)) == 2);
    STATIC_CHECK(IRIS_PP_TUPLE_SIZE((a1, a2, a3)) == 3);
    STATIC_CHECK(IRIS_PP_TUPLE_SIZE((IRIS_TEST_0_TO_63)) == 64);

    {
        STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_TUPLE_ELEM(0, (a, b, c))) == "a"sv);
        STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_TUPLE_ELEM(1, (a, b, c))) == "b"sv);
        STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_TUPLE_ELEM(2, (a, b, c))) == "c"sv);
        STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_TUPLE_ELEM(1, (a, (b, c), d))) == "(b, c)"sv);
        STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_TUPLE_ELEM(31, (
            a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15,
            a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31
        ))) == "a31"sv);
        STATIC_CHECK(IRIS_PP_TUPLE_ELEM(32, (IRIS_TEST_0_TO_63)) == 32);
        STATIC_CHECK(IRIS_PP_TUPLE_ELEM(63, (IRIS_TEST_0_TO_63)) == 63);
    }

    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_TUPLE_TO_SEQ((a, b))) == "(a)(b)"sv);
    STATIC_CHECK(IRIS_PP_SEQ_SIZE(IRIS_PP_TUPLE_TO_SEQ((IRIS_TEST_0_TO_63))) == 64);
}

TEST_CASE("if", "[preprocess]")
{
    STATIC_CHECK(IRIS_PP_IF(0, true, false) == false);
    STATIC_CHECK(IRIS_PP_IF(1, true, false) == true);
    STATIC_CHECK(IRIS_PP_IF(2, true, false) == true);
    STATIC_CHECK(IRIS_PP_IF(3, true, false) == true);
    STATIC_CHECK(IRIS_PP_IF(64, true, false) == true);
}

TEST_CASE("not_equal", "[preprocess]")
{
    STATIC_CHECK(IRIS_PP_NOT_EQUAL(0, 0) == 0);
    STATIC_CHECK(IRIS_PP_NOT_EQUAL(0, 1) == 1);
    STATIC_CHECK(IRIS_PP_NOT_EQUAL(1, 0) == 1);
    STATIC_CHECK(IRIS_PP_NOT_EQUAL(1, 1) == 0);
    STATIC_CHECK(IRIS_PP_NOT_EQUAL(63, 64) == 1);
    STATIC_CHECK(IRIS_PP_NOT_EQUAL(64, 64) == 0);
}

TEST_CASE("increment", "[preprocess]")
{
    STATIC_CHECK(IRIS_PP_INCREMENT(0) == 1);
    STATIC_CHECK(IRIS_PP_INCREMENT(1) == 2);
    STATIC_CHECK(IRIS_PP_INCREMENT(2) == 3);
    STATIC_CHECK(IRIS_PP_INCREMENT(32) == 33);
    STATIC_CHECK(IRIS_PP_INCREMENT(63) == 64);
    STATIC_CHECK(IRIS_PP_INCREMENT(64) == 64);
}

TEST_CASE("decrement", "[preprocess]")
{
    STATIC_CHECK(IRIS_PP_DECREMENT(64) == 63);
    STATIC_CHECK(IRIS_PP_DECREMENT(33) == 32);
    STATIC_CHECK(IRIS_PP_DECREMENT(3) == 2);
    STATIC_CHECK(IRIS_PP_DECREMENT(2) == 1);
    STATIC_CHECK(IRIS_PP_DECREMENT(1) == 0);
}

#define IRIS_TEST_FOR_PRED(state) IRIS_PP_NOT_EQUAL(IRIS_PP_TUPLE_ELEM(0, state), 5)
#define IRIS_TEST_FOR_PRED_64(state) IRIS_PP_NOT_EQUAL(IRIS_PP_TUPLE_ELEM(0, state), 64)
#define IRIS_TEST_FOR_UPDATE(state) (IRIS_PP_INCREMENT(IRIS_PP_TUPLE_ELEM(0, state)), IRIS_PP_TUPLE_ELEM(1, state))
#define IRIS_TEST_FOR_USE_STATE(state) constexpr int IRIS_PP_CAT(IRIS_PP_TUPLE_ELEM(1, state), IRIS_PP_TUPLE_ELEM(0, state)) = IRIS_PP_TUPLE_ELEM(0, state);
#define IRIS_TEST_FOR_LIST(state) IRIS_PP_TUPLE_ELEM(1, state) + IRIS_PP_TUPLE_ELEM(0, state),

TEST_CASE("for", "[preprocess]")
{
    IRIS_PP_FOR((0, foo), IRIS_TEST_FOR_PRED, IRIS_TEST_FOR_UPDATE, IRIS_TEST_FOR_USE_STATE);
    STATIC_CHECK(foo0 == 0);
    STATIC_CHECK(foo1 == 1);
    STATIC_CHECK(foo2 == 2);
    STATIC_CHECK(foo3 == 3);
    STATIC_CHECK(foo4 == 4);

    {
        constexpr int arr[]{IRIS_PP_FOR((0, 100), IRIS_TEST_FOR_PRED_64, IRIS_TEST_FOR_UPDATE, IRIS_TEST_FOR_LIST)};
        STATIC_CHECK(std::ranges::equal(arr, std::views::iota(100, 164)));
    }
}

#define IRIS_TEST_SEQ_EXEC(elem, data) constexpr std::string_view IRIS_PP_CAT(data, elem) = IRIS_PP_STRINGIZE(elem);
#define IRIS_TEST_SEQ_EXEC2(index, elem, data) constexpr int IRIS_PP_CAT(data, elem) = index;
#define IRIS_TEST_SEQ_EXEC_WHILE(elem, data) constexpr int IRIS_PP_CAT(data, elem) = IRIS_PP_WHILE(0, IRIS_TEST_WHILE_NEQ_5, IRIS_PP_INCREMENT);
#define IRIS_TEST_WHILE_NEQ_5(expr) IRIS_PP_NOT_EQUAL(expr, 5)
#define IRIS_TEST_WHILE_NEQ_64(expr) IRIS_PP_NOT_EQUAL(expr, 64)
#define IRIS_TEST_SEQ_64 IRIS_PP_TUPLE_TO_SEQ((IRIS_TEST_0_TO_63))
#define IRIS_TEST_SEQ_LIST(elem, data) data + elem,
#define IRIS_TEST_SEQ_LIST_WITH_INDEX(index, elem, data) (index == elem ? data + index : -1),

TEST_CASE("seq", "[preprocess]")
{
    STATIC_CHECK(IRIS_PP_SEQ_SIZE() == 0);
    STATIC_CHECK(IRIS_PP_SEQ_SIZE((a)) == 1);
    STATIC_CHECK(IRIS_PP_SEQ_SIZE((a)(b)) == 2);
    STATIC_CHECK(IRIS_PP_SEQ_SIZE((a)(b)(c)) == 3);

    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_SEQ_ELEM(0, (a)(b)(c))) == "a"sv);
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_SEQ_ELEM(1, (a)(b)(c))) == "b"sv);
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_SEQ_ELEM(2, (a)(b)(c))) == "c"sv);

    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_SEQ_HEAD((a)(b)(c))) == "a"sv);
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_SEQ_TAIL((a)(b)(c))) == "(b)(c)"sv);

    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_SEQ_ENUM()) == ""sv);
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_SEQ_ENUM((a))) == "a"sv);
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_SEQ_ENUM((a)(b)(c))) == "a, b, c"sv);
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_SEQ_ENUM(((a, b))(c))) == "(a, b), c"sv);

    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_VARIADIC_SEQ_TO_SEQ()) == ""sv);
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_VARIADIC_SEQ_TO_SEQ((a))) == "((a))"sv);
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_VARIADIC_SEQ_TO_SEQ((a, b)(c)(d, e, f))) == "((a, b)) ((c)) ((d, e, f))"sv);
    STATIC_CHECK(IRIS_PP_SEQ_SIZE(IRIS_PP_VARIADIC_SEQ_TO_SEQ((a, b)(c)(d, e, f))) == 3);

    IRIS_PP_SEQ_FOR_EACH((a)(b)(c), IRIS_TEST_SEQ_EXEC, foo)

    STATIC_CHECK(fooa == "a");
    STATIC_CHECK(foob == "b");
    STATIC_CHECK(fooc == "c");

    IRIS_PP_SEQ_FOR_EACH_WITH_INDEX((a)(b)(c), IRIS_TEST_SEQ_EXEC2, bar)

    STATIC_CHECK(bara == 0);
    STATIC_CHECK(barb == 1);
    STATIC_CHECK(barc == 2);

    IRIS_PP_SEQ_FOR_EACH(, IRIS_TEST_SEQ_EXEC, unused)
    IRIS_PP_SEQ_FOR_EACH_WITH_INDEX(, IRIS_TEST_SEQ_EXEC2, unused)

    IRIS_PP_SEQ_FOR_EACH((a)(b), IRIS_TEST_SEQ_EXEC_WHILE, baz)
    STATIC_CHECK(baza == 5);
    STATIC_CHECK(bazb == 5);

    STATIC_CHECK(IRIS_PP_SEQ_SIZE(IRIS_TEST_SEQ_64) == 64);
    STATIC_CHECK(IRIS_PP_SEQ_ELEM(63, IRIS_TEST_SEQ_64) == 63);
    {
        constexpr int arr[]{IRIS_PP_SEQ_ENUM(IRIS_TEST_SEQ_64)};
        STATIC_CHECK(std::ranges::equal(arr, std::views::iota(0, 64)));
    }
    {
        constexpr int arr[]{IRIS_PP_SEQ_FOR_EACH(IRIS_TEST_SEQ_64, IRIS_TEST_SEQ_LIST, 100)};
        STATIC_CHECK(std::ranges::equal(arr, std::views::iota(100, 164)));
    }
    {
        constexpr int arr[]{IRIS_PP_SEQ_FOR_EACH_WITH_INDEX(IRIS_TEST_SEQ_64, IRIS_TEST_SEQ_LIST_WITH_INDEX, 100)};
        STATIC_CHECK(std::ranges::equal(arr, std::views::iota(100, 164)));
    }
}

#define IRIS_TEST_VA_EXEC(elem, data) constexpr int IRIS_PP_CAT(data, elem) = 1;
#define IRIS_TEST_VA_ENUM(elem, data) data + elem
#define IRIS_TEST_VA_LIST(elem, data) data + elem,

TEST_CASE("va", "[preprocess]")
{
    IRIS_PP_VA_FOR_EACH(IRIS_TEST_VA_EXEC, foo, a, b, c)
    STATIC_CHECK(fooa == 1);
    STATIC_CHECK(foob == 1);
    STATIC_CHECK(fooc == 1);

    IRIS_PP_VA_FOR_EACH(IRIS_TEST_VA_EXEC, unused)

    constexpr int arr[]{IRIS_PP_VA_ENUM(IRIS_TEST_VA_ENUM, 10, 1, 2, 3)};
    STATIC_CHECK(std::size(arr) == 3);
    STATIC_CHECK(arr[0] == 11);
    STATIC_CHECK(arr[1] == 12);
    STATIC_CHECK(arr[2] == 13);

    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_VA_ENUM(IRIS_TEST_VA_ENUM, x)) == ""sv);
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_VA_ENUM(IRIS_TEST_VA_ENUM, x, (a, b))) == "x + (a, b)"sv);

    {
        constexpr int arr_64[]{IRIS_PP_VA_FOR_EACH(IRIS_TEST_VA_LIST, 100, IRIS_TEST_0_TO_63)};
        STATIC_CHECK(std::ranges::equal(arr_64, std::views::iota(100, 164)));
    }
    {
        constexpr int arr_64[]{IRIS_PP_VA_ENUM(IRIS_TEST_VA_ENUM, 100, IRIS_TEST_0_TO_63)};
        STATIC_CHECK(std::ranges::equal(arr_64, std::views::iota(100, 164)));
    }
}
#undef IRIS_TEST_VA_EXEC
#undef IRIS_TEST_VA_ENUM
#undef IRIS_TEST_VA_LIST


#define IRIS_TEST_REC_AVAILABLE_FROM_1(n) IRIS_PP_SUB(n, 0)
#define IRIS_TEST_REC_AVAILABLE_FROM_5(n) IRIS_PP_SUB(n, 4)
#define IRIS_TEST_REC_AVAILABLE_FROM_7(n) IRIS_PP_SUB(n, 6)
#define IRIS_TEST_REC_AVAILABLE_FROM_8(n) IRIS_PP_SUB(n, 7)

TEST_CASE("rec", "[preprocess]")
{
    STATIC_CHECK(IRIS_PP_REC(IRIS_TEST_REC_AVAILABLE_FROM_1, 8) == 1);
    STATIC_CHECK(IRIS_PP_REC(IRIS_TEST_REC_AVAILABLE_FROM_5, 8) == 5);
    STATIC_CHECK(IRIS_PP_REC(IRIS_TEST_REC_AVAILABLE_FROM_7, 8) == 7);
    STATIC_CHECK(IRIS_PP_REC(IRIS_TEST_REC_AVAILABLE_FROM_8, 8) == 8);

    STATIC_CHECK(IRIS_PP_REC(IRIS_TEST_REC_AVAILABLE_FROM_1, 4) == 1);
    STATIC_CHECK(IRIS_PP_REC(IRIS_TEST_REC_AVAILABLE_FROM_5, 4) == 4);
}
#undef IRIS_TEST_REC_AVAILABLE_FROM_1
#undef IRIS_TEST_REC_AVAILABLE_FROM_5
#undef IRIS_TEST_REC_AVAILABLE_FROM_7
#undef IRIS_TEST_REC_AVAILABLE_FROM_8

TEST_CASE("while", "[preprocess]")
{
    STATIC_CHECK(IRIS_PP_WHILE(0, IRIS_TEST_WHILE_NEQ_5, IRIS_PP_INCREMENT) == 5);
    STATIC_CHECK(IRIS_PP_WHILE(0, IRIS_TEST_WHILE_NEQ_64, IRIS_PP_INCREMENT) == 64);
}

TEST_CASE("add", "[preprocess]")
{
    STATIC_CHECK(IRIS_PP_ADD(0, 0) == 0);
    STATIC_CHECK(IRIS_PP_ADD(0, 1) == 1);
    STATIC_CHECK(IRIS_PP_ADD(1, 0) == 1);
    STATIC_CHECK(IRIS_PP_ADD(1, 1) == 2);

    STATIC_CHECK(IRIS_PP_ADD(3, 2) == 5);
    STATIC_CHECK(IRIS_PP_ADD(16, 16) == 32);
    STATIC_CHECK(IRIS_PP_ADD(30, 5) == 35);
    STATIC_CHECK(IRIS_PP_ADD(0, 64) == 64);
    STATIC_CHECK(IRIS_PP_ADD(62, 5) == 64);
}

TEST_CASE("sub", "[preprocess]")
{
    STATIC_CHECK(IRIS_PP_SUB(0, 0) == 0);
    STATIC_CHECK(IRIS_PP_SUB(1, 0) == 1);
    STATIC_CHECK(IRIS_PP_SUB(1, 1) == 0);

    STATIC_CHECK(IRIS_PP_SUB(3, 2) == 1);
    STATIC_CHECK(IRIS_PP_SUB(32, 31) == 1);
    STATIC_CHECK(IRIS_PP_SUB(64, 63) == 1);
    STATIC_CHECK(IRIS_PP_SUB(64, 64) == 0);
    STATIC_CHECK(IRIS_PP_SUB(2, 5) == 0);
}

#define IRIS_TEST_COMMA_IF(index, data) IRIS_PP_COMMA_IF(index) index

TEST_CASE("comma_if", "[preprocess]")
{
    constexpr int arr[]{IRIS_PP_REPEAT(3, IRIS_TEST_COMMA_IF, data)};
    STATIC_CHECK(arr[0] == 0);
    STATIC_CHECK(arr[1] == 1);
    STATIC_CHECK(arr[2] == 2);
}
#undef IRIS_TEST_COMMA_IF


#define IRIS_TEST_OVERLOAD_0() 0
#define IRIS_TEST_OVERLOAD_1(a) a
#define IRIS_TEST_OVERLOAD_2(a, b) a + b
#define IRIS_TEST_OVERLOAD_3(a, b, c) a + b + c
#define IRIS_TEST_OVERLOAD(...) IRIS_PP_OVERLOAD(IRIS_TEST_OVERLOAD_, __VA_ARGS__)(__VA_ARGS__)

#define IRIS_TEST_OVERLOAD_NESTED_1(a) IRIS_TEST_OVERLOAD(a, 10)
#define IRIS_TEST_OVERLOAD_NESTED_2(a, b) IRIS_TEST_OVERLOAD(a, b, 100)
#define IRIS_TEST_OVERLOAD_NESTED(...) IRIS_PP_OVERLOAD(IRIS_TEST_OVERLOAD_NESTED_, __VA_ARGS__)(__VA_ARGS__)

TEST_CASE("overload", "[preprocess]")
{
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_OVERLOAD(IRIS_TEST_OVERLOAD_, a, b)) == "IRIS_TEST_OVERLOAD_2"sv);
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_OVERLOAD(IRIS_TEST_OVERLOAD_, (a, b))) == "IRIS_TEST_OVERLOAD_1"sv);
    STATIC_CHECK(IRIS_PP_STRINGIZE(IRIS_PP_OVERLOAD(IRIS_TEST_OVERLOAD_, IRIS_TEST_0_TO_63)) == "IRIS_TEST_OVERLOAD_64"sv);

    STATIC_CHECK(IRIS_TEST_OVERLOAD() == 0);
    STATIC_CHECK(IRIS_TEST_OVERLOAD(1) == 1);
    STATIC_CHECK(IRIS_TEST_OVERLOAD(1, 2) == 3);
    STATIC_CHECK(IRIS_TEST_OVERLOAD(1, 2, 3) == 6);

    STATIC_CHECK(IRIS_TEST_OVERLOAD_NESTED(1) == 11);
    STATIC_CHECK(IRIS_TEST_OVERLOAD_NESTED(1, 2) == 103);
}
#undef IRIS_TEST_OVERLOAD_0
#undef IRIS_TEST_OVERLOAD_1
#undef IRIS_TEST_OVERLOAD_2
#undef IRIS_TEST_OVERLOAD_3
#undef IRIS_TEST_OVERLOAD

#undef IRIS_TEST_OVERLOAD_NESTED_1
#undef IRIS_TEST_OVERLOAD_NESTED_2
#undef IRIS_TEST_OVERLOAD_NESTED
