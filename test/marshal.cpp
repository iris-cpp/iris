#include "iris_test.hpp"

#include <iris/alloy/adapted/std_pair.hpp>
#include <iris/alloy/adapted/std_tuple.hpp>

#include <iris/marshal/serialize_traits.hpp>
#include <iris/marshal/adapt.hpp>
#include <iris/marshal/serialize_json.hpp>

#include <iris/format.hpp>
#include <iris/strong_index.hpp>
#include <iris/units/quantity.hpp>

#include <concepts>
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <unordered_map>
#include <flat_map>
#include <optional>
#include <expected>
#include <limits>
#include <type_traits>

#include <cstdint>

using namespace std::string_view_literals;

namespace marshal = iris::marshal;
namespace json = marshal::json;

using marshal::generic_format;

enum non_scoped_enum : int {};
enum struct scoped_enum : int {};

struct NonSerializable {};


TEST_CASE("marshal: type traits (generic_format)")
{
    STATIC_CHECK(marshal::detail::marshal_format<generic_format>);
    STATIC_CHECK(!marshal::serializable_array<int*>);
}

TEST_CASE("marshal: type traits (json::format)")
{
    STATIC_CHECK(marshal::detail::marshal_format<json::format>);
    STATIC_CHECK(marshal::writer<json::dom_writer>);

    // CharT = char
    {
        STATIC_CHECK(!marshal::adapted_proxy<char const*, json::format>);
        STATIC_CHECK(!marshal::adapted_proxy<std::string, json::format>);
        STATIC_CHECK(!marshal::adapted_proxy<std::string_view, json::format>);
    }
    // CharT = char32_t
    {
        STATIC_CHECK(marshal::adapted_proxy<char32_t const*, json::format>);
        STATIC_CHECK(std::same_as<marshal::adapted_proxy_native_type_t<char32_t const*, json::format>, std::string>);
        STATIC_CHECK(marshal::detail::proxy_writable<char32_t const*, json::format>);

        STATIC_CHECK(marshal::adapted_proxy<std::u32string, json::format>);
        STATIC_CHECK(std::same_as<marshal::adapted_proxy_native_type_t<std::u32string, json::format>, std::string>);
        STATIC_CHECK(marshal::detail::proxy_writable<std::u32string, json::format>);

        STATIC_CHECK(marshal::adapted_proxy<std::u32string_view, json::format>);
        STATIC_CHECK(std::same_as<marshal::adapted_proxy_native_type_t<std::u32string_view, json::format>, std::string>);
        STATIC_CHECK(marshal::detail::proxy_writable<std::u32string_view, json::format>);
    }
}

TEST_CASE("marshal: serialize (builtin types)")
{
    STATIC_CHECK(!json::serializable<NonSerializable>);

    STATIC_CHECK(json::serializable_scalar<int const>);
    STATIC_CHECK(!json::deserializable_scalar<int const>);

#define IRIS_CHECK_SERIALIZABLE(kind, ...) \
    STATIC_CHECK(json::serializable_ ## kind<__VA_ARGS__>); \
    STATIC_CHECK(json::deserializable_ ## kind<__VA_ARGS__>);

    IRIS_CHECK_SERIALIZABLE(scalar, int);
    IRIS_CHECK_SERIALIZABLE(scalar, non_scoped_enum);
    IRIS_CHECK_SERIALIZABLE(scalar, scoped_enum);

    IRIS_CHECK_SERIALIZABLE(scalar, std::string);
    IRIS_CHECK_SERIALIZABLE(scalar, std::string_view);
    IRIS_CHECK_SERIALIZABLE(proxy, std::u32string);
    IRIS_CHECK_SERIALIZABLE(proxy, std::u32string_view);

    IRIS_CHECK_SERIALIZABLE(optional, std::optional<int>);
    IRIS_CHECK_SERIALIZABLE(optional, std::optional<std::string>);
    IRIS_CHECK_SERIALIZABLE(optional, std::optional<std::u32string>);
    STATIC_CHECK(!json::serializable<std::optional<NonSerializable>>);

    IRIS_CHECK_SERIALIZABLE(tuple, std::pair<int, int>);
    IRIS_CHECK_SERIALIZABLE(tuple, std::tuple<int, int>);
    IRIS_CHECK_SERIALIZABLE(tuple, std::pair<std::string, int>);
    IRIS_CHECK_SERIALIZABLE(tuple, std::tuple<std::string, int>);
    IRIS_CHECK_SERIALIZABLE(tuple, std::pair<std::u32string, int>);
    IRIS_CHECK_SERIALIZABLE(tuple, std::tuple<std::u32string, int>);
    STATIC_CHECK(!json::serializable<std::pair<int, NonSerializable>>);
    STATIC_CHECK(!json::serializable<std::tuple<int, NonSerializable>>);

    IRIS_CHECK_SERIALIZABLE(array, std::vector<int>);
    IRIS_CHECK_SERIALIZABLE(array, std::vector<std::string>);
    IRIS_CHECK_SERIALIZABLE(array, std::vector<std::u32string>);
    STATIC_CHECK(!json::serializable<std::vector<NonSerializable>>);

    IRIS_CHECK_SERIALIZABLE(map, std::map<char const*, int>);
    IRIS_CHECK_SERIALIZABLE(map, std::map<std::string_view, int>);
    IRIS_CHECK_SERIALIZABLE(map, std::map<std::string, int>);

    IRIS_CHECK_SERIALIZABLE(map, std::map<char32_t const*, int>);
    IRIS_CHECK_SERIALIZABLE(map, std::map<std::u32string_view, int>);
    IRIS_CHECK_SERIALIZABLE(map, std::map<std::u32string, int>);

    STATIC_CHECK(!json::serializable_map<std::map<int, int>>);
    STATIC_CHECK(!json::serializable_array<std::map<int, int>>);
    STATIC_CHECK(!json::serializable<std::map<int, NonSerializable>>);

    // NOT map
    IRIS_CHECK_SERIALIZABLE(array, std::vector<std::pair<std::string, int>>);
    STATIC_CHECK(!json::serializable_map<std::vector<std::pair<std::string, int>>>);
    STATIC_CHECK(!json::deserializable_map<std::vector<std::pair<std::string, int>>>);

    // Adapted map
    {
        using PipedPairVec = decltype(std::declval<std::vector<std::pair<std::string, int>>>() | iris::ranges::as_map);
        STATIC_CHECK(json::serializable_map<PipedPairVec>);
        STATIC_CHECK(!json::deserializable_map<PipedPairVec>);
    }

#undef IRIS_CHECK_SERIALIZABLE

    {
        nlohmann::json j;
        int const value = 42;
        json::save(j, value);
        CHECK(j.get<int>() == value);
        CHECK(json::load<int>(j) == value);
    }
    {
        nlohmann::json j;
        auto const value = std::numeric_limits<std::uint64_t>::max();
        json::save(j, value);
        CHECK(json::load<std::uint64_t>(j) == value);
        CHECK_THROWS_AS((void)json::load<std::int32_t>(j), marshal::load_error);
    }

    {
        nlohmann::json j;
        auto const value = non_scoped_enum{42};
        json::save(j, value);
        CHECK(j.get<non_scoped_enum>() == value);
        CHECK(json::load<non_scoped_enum>(j) == value);
    }
    {
        nlohmann::json j;
        auto const value = scoped_enum{42};
        json::save(j, value);
        CHECK(j.get<scoped_enum>() == value);
        CHECK(json::load<scoped_enum>(j) == value);
    }

    {
        nlohmann::json j;
        std::string const str = "foo";
        json::save(j, str);
        CHECK(j.get<std::string>() == str);
        CHECK(json::load<std::string>(j) == str);
    }
    {
        nlohmann::json j;
        std::u32string const str = U"あいう";
        json::save(j, str);
        CHECK(iris::to_u32string_ref(j.get<std::string>()) == str);
        CHECK(json::load<std::u32string>(j) == str);
    }

    {
        nlohmann::json j;
        std::vector<int> const arr{0, 1, 2};
        json::save(j, arr);
        CHECK(j.get<std::vector<int>>() == arr);
        CHECK(json::load<std::vector<int>>(j) == arr);
    }
    {
        nlohmann::json j;
        std::vector<std::string> const arr{"foo", "bar"};
        json::save(j, arr);
        CHECK(j.get<std::vector<std::string>>() == arr);
        CHECK(json::load<std::vector<std::string>>(j) == arr);
    }
    {
        nlohmann::json j;
        std::vector<std::u32string> const arr{U"foo", U"あいう"};
        json::save(j, arr);
        CHECK(json::load<std::vector<std::u32string>>(j) == arr);
    }

    {
        nlohmann::json j;
        std::vector<std::pair<std::string, int>> const arr{{"foo", 0}};
        json::save(j, arr);
        CHECK(j.get<std::vector<std::pair<std::string, int>>>() == arr);
        CHECK(json::load<std::vector<std::pair<std::string, int>>>(j) == arr);
    }
    {
        nlohmann::json j;
        std::vector<std::pair<std::u32string, int>> const arr{{U"あいう", 0}};
        json::save(j, arr);
        CHECK(json::load<std::vector<std::pair<std::u32string, int>>>(j) == arr);
    }

    {
        nlohmann::json j;
        std::map<std::string, int> const map{{"foo", 0}, {"bar", 1}};
        json::save(j, map);
        CHECK(j.get<std::map<std::string, int>>() == map);
        CHECK(json::load<std::map<std::string, int>>(j) == map);
    }
    {
        nlohmann::json j;
        std::map<std::string, std::string> const map{{"foo", "0"}, {"bar", "1"}};
        json::save(j, map);
        CHECK(j.get<std::map<std::string, std::string>>() == map);
        CHECK(json::load<std::map<std::string, std::string>>(j) == map);
    }
    {
        nlohmann::json j;
        std::map<std::u32string, int> const map{{U"foo", 0}, {U"あいう", 1}};
        json::save(j, map);
        CHECK(json::load<std::map<std::u32string, int>>(j) == map);
    }
    {
        nlohmann::json j;
        std::map<std::u32string, std::u32string> const map{{U"foo", U"0"}, {U"あいう", U"1"}};
        json::save(j, map);
        CHECK(json::load<std::map<std::u32string, std::u32string>>(j) == map);
    }

    {
        nlohmann::json j;
        std::unordered_map<std::string, int> const map{{"foo", 0}, {"bar", 1}};
        json::save(j, map);
        CHECK(j.get<std::map<std::string, int>>() == std::map<std::string, int>{std::from_range, map});
        CHECK(json::load<std::unordered_map<std::string, int>>(j) == map);
    }

    {
        nlohmann::json j;
        std::flat_map<std::string, int> const map{{"foo", 0}, {"bar", 1}};
        json::save(j, map);
        CHECK(j.get<std::map<std::string, int>>() == std::map<std::string, int>{std::from_range, map});
        CHECK(json::load<std::flat_map<std::string, int>>(j) == map);
    }

    {
        nlohmann::json j;
        std::multimap<std::string, int> const map{{"foo", 0}, {"bar", 1}};
        json::save(j, map);
        CHECK(j.get<std::multimap<std::string, int>>() == map);
        CHECK(json::load<std::multimap<std::string, int>>(j) == map);
    }

    {
        nlohmann::json j;
        std::pair const pair{0, 1};
        json::save(j, pair);
        CHECK(j.get<std::pair<int, int>>() == pair);
        CHECK(json::load<std::pair<int, int>>(j) == pair);
    }

    {
        nlohmann::json j;
        std::pair<std::string, int> const pair{"foo", 0};
        json::save(j, pair);
        CHECK(j.get<std::pair<std::string, int>>() == pair);
        CHECK(json::load<std::pair<std::string, int>>(j) == pair);
    }
    {
        nlohmann::json j;
        std::pair<std::u32string, int> const pair{U"あいう", 0};
        json::save(j, pair);
        CHECK(json::load<std::pair<std::u32string, int>>(j) == pair);
    }

    {
        nlohmann::json j;
        std::tuple const tup{0, 1, 2};
        json::save(j, tup);
        CHECK(j.get<std::tuple<int, int, int>>() == tup);
        CHECK(json::load<std::tuple<int, int, int>>(j) == tup);
    }

    {
        nlohmann::json j;
        std::optional<int> const opt = 42;
        json::save(j, opt);
        CHECK(j.get<std::optional<int>>() == opt);
        CHECK(json::load<std::optional<int>>(j) == opt);
    }
    {
        nlohmann::json j;
        std::optional<std::string> const opt = "foo";
        json::save(j, opt);
        CHECK(j.get<std::optional<std::string>>() == opt);
        CHECK(json::load<std::optional<std::string>>(j) == opt);
    }
    {
        nlohmann::json j;
        std::optional<std::u32string> const opt = U"あいう";
        json::save(j, opt);
        CHECK(json::load<std::optional<std::u32string>>(j) == opt);
    }

    {
        nlohmann::json j;
        std::vector<std::optional<int>> const vec_opt = {42, std::nullopt, 44};
        json::save(j, vec_opt);
        CHECK(j.get<std::vector<std::optional<int>>>() == vec_opt);
        CHECK(json::load<std::vector<std::optional<int>>>(j) == vec_opt);
    }
}


struct MyData
{
    IRIS_MARSHAL_CLASS(MyData)

    IRIS_MARSHAL_FIELD(std::string, name)
    IRIS_MARSHAL_FIELD(std::string, text, "empty text")
    IRIS_MARSHAL_FIELD((std::pair<int, int>), pair)
    IRIS_MARSHAL_FIELD(int, age)
    IRIS_MARSHAL_FIELD(bool, enabled, true)

    std::string public_mem_str;
};

IRIS_MARSHAL_ADAPT(
    MyData, name, text, age, enabled, public_mem_str
);

template<>
struct std::formatter<MyData> : iris::no_spec_formatter<char>
{
    template<class Ctx>
    static Ctx::iterator format(MyData const& my_data, Ctx& ctx)
    {
        return std::format_to(
            ctx.out(),
            "{{name: \"{}\", text: \"{}\", pair: ({},{}), age: {}, enabled: {}}}",
            my_data.get_name(),
            my_data.get_text(),
            my_data.get_pair().first, my_data.get_pair().second,
            my_data.get_age(),
            my_data.is_enabled()
        );
    }
};

TEST_CASE("marshal: serialize (class type)")
{
    STATIC_CHECK(marshal::serializable_class<MyData>);
    STATIC_CHECK(!marshal::serializable_tuple<MyData>);

    {
        MyData my_data;

        STATIC_CHECK(std::same_as<decltype(my_data.get_name()), std::string const&>);
        CHECK(my_data.get_name().empty());
        my_data.set_name("foo");
        CHECK(my_data.get_name() == "foo"sv);

        CHECK(my_data.get_text() == "empty text"sv);

        STATIC_CHECK(std::same_as<decltype(my_data.get_age()), int>);
        CHECK(my_data.get_age() == 0);

        STATIC_CHECK(std::same_as<decltype(my_data.is_enabled()), bool>);
        CHECK(my_data.is_enabled() == true);
    }

    {
        nlohmann::json j;
        MyData my_data;
        my_data.set_name("foo");
        my_data.set_age(42);
        my_data.set_enabled(true);
        json::save(j, my_data);

        CHECK(j.at("name").get<std::string>() == "foo"sv);
        CHECK(j.at("text").get<std::string>() == "empty text"sv);
        CHECK(j.at("age").get<int>() == 42);
        CHECK(j.at("enabled").get<bool>() == true);

        CHECK(json::load<MyData>(j) == my_data);
    }
}

struct ManyFieldsData
{
    int m0 = 0, m1 = 0, m2 = 0, m3 = 0, m4 = 0, m5 = 0, m6 = 0, m7 = 0;
    int m8 = 0, m9 = 0, m10 = 0, m11 = 0, m12 = 0, m13 = 0, m14 = 0, m15 = 0;
    int m16 = 0, m17 = 0, m18 = 0, m19 = 0, m20 = 0, m21 = 0, m22 = 0, m23 = 0;
    int m24 = 0, m25 = 0, m26 = 0, m27 = 0, m28 = 0, m29 = 0, m30 = 0, m31 = 0;
    int m32 = 0, m33 = 0, m34 = 0, m35 = 0, m36 = 0, m37 = 0, m38 = 0, m39 = 0;
    int m40 = 0, m41 = 0, m42 = 0, m43 = 0, m44 = 0, m45 = 0, m46 = 0, m47 = 0;
    int m48 = 0, m49 = 0, m50 = 0, m51 = 0, m52 = 0, m53 = 0, m54 = 0, m55 = 0;
    int m56 = 0, m57 = 0, m58 = 0, m59 = 0, m60 = 0, m61 = 0, m62 = 0, m63 = 0;

    [[nodiscard]] bool operator==(ManyFieldsData const&) const noexcept = default;
};

IRIS_MARSHAL_ADAPT(
    ManyFieldsData,
    m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13, m14, m15,
    m16, m17, m18, m19, m20, m21, m22, m23, m24, m25, m26, m27, m28, m29, m30, m31,
    m32, m33, m34, m35, m36, m37, m38, m39, m40, m41, m42, m43, m44, m45, m46, m47,
    m48, m49, m50, m51, m52, m53, m54, m55, m56, m57, m58, m59, m60, m61, m62, m63
);

TEST_CASE("marshal: serialize (class type with 64 fields)")
{
    nlohmann::json j;
    ManyFieldsData data;
    data.m0 = 1;
    data.m31 = 2;
    data.m32 = 3;
    data.m63 = 4;
    json::save(j, data);

    CHECK(j.size() == 64);
    CHECK(j.at("m0").get<int>() == 1);
    CHECK(j.at("m31").get<int>() == 2);
    CHECK(j.at("m32").get<int>() == 3);
    CHECK(j.at("m63").get<int>() == 4);

    CHECK(json::load<ManyFieldsData>(j) == data);
}

struct WrapperTestIndex : iris::strong_index<WrapperTestIndex, std::uint32_t>
{
    using strong_index::strong_index;
};

template<class T>
struct WrapperTestCount final : iris::units::quantity<T>
{
    using iris::units::quantity<T>::quantity;
};
IRIS_UNITS_QUANTITY(, WrapperTestCount);

struct NonSerializableWrapper
{
    using value_type = NonSerializable;

    explicit NonSerializableWrapper(NonSerializable) {}
    explicit operator NonSerializable() const { return {}; }
};

struct SelfValueType
{
    using value_type = SelfValueType;
};

struct SaveOnlyWrapper
{
    using value_type = int;

    int value;

    explicit SaveOnlyWrapper(int value) : value(value) {}
    SaveOnlyWrapper& operator=(SaveOnlyWrapper const&) = delete;
    explicit operator int() const { return value; }
};

struct ProxiedWrapper
{
    using value_type = int;

    int value = 0;

    ProxiedWrapper() = default;
    explicit ProxiedWrapper(int value) : value(value) {}
    explicit operator int() const { return value; }
};

template<>
struct iris::marshal::adapted_proxy_traits<ProxiedWrapper, json::format>
{
    using native_type = std::string;

    [[nodiscard]] static native_type to_native_type(ProxiedWrapper const& wrapper) { return std::to_string(wrapper.value); }
    [[nodiscard]] static ProxiedWrapper from_native_type(native_type const& str) { return ProxiedWrapper{std::stoi(str)}; }
};

struct DataWithIndex
{
    IRIS_MARSHAL_CLASS(DataWithIndex)

    IRIS_MARSHAL_FIELD(WrapperTestIndex, index)
};

IRIS_MARSHAL_ADAPT(DataWithIndex, index);

TEST_CASE("marshal: serialize (value wrapper)")
{
    STATIC_CHECK(json::serializable_wrapper<WrapperTestIndex>);
    STATIC_CHECK(json::deserializable_wrapper<WrapperTestIndex>);
    STATIC_CHECK(json::serializable_array<std::vector<WrapperTestIndex>>);
    STATIC_CHECK(json::deserializable_array<std::vector<WrapperTestIndex>>);
    STATIC_CHECK(json::serializable_optional<std::optional<WrapperTestIndex>>);
    STATIC_CHECK(json::deserializable_optional<std::optional<WrapperTestIndex>>);
    STATIC_CHECK(!json::deserializable_wrapper<WrapperTestIndex const>);

    STATIC_CHECK(!json::serializable<NonSerializableWrapper>);
    STATIC_CHECK(!json::serializable<std::integral_constant<int, 3>>);
    STATIC_CHECK(!json::serializable<SelfValueType>);
    STATIC_CHECK(!json::serializable<std::expected<bool, int>>);

    STATIC_CHECK(json::serializable_wrapper<SaveOnlyWrapper>);
    STATIC_CHECK(!json::deserializable<SaveOnlyWrapper>);

    STATIC_CHECK(json::serializable_proxy<ProxiedWrapper>);
    STATIC_CHECK(!json::serializable_wrapper<ProxiedWrapper>);
    {
        nlohmann::json j;
        json::save(j, ProxiedWrapper{5});
        CHECK(j.get<std::string>() == "5"sv);
    }

    {
        nlohmann::json j;
        WrapperTestIndex const idx{42};
        json::save(j, idx);
        CHECK(j.get<std::uint32_t>() == 42);
        CHECK(json::load<WrapperTestIndex>(j) == idx);
    }
    {
        nlohmann::json j;
        WrapperTestCount<int> const count{3};
        json::save(j, count);
        CHECK(j.get<int>() == 3);
        CHECK(json::load<WrapperTestCount<int>>(j) == count);
    }

    {
        nlohmann::json j;
        std::vector<WrapperTestIndex> const indices{WrapperTestIndex{1}, WrapperTestIndex{2}};
        json::save(j, indices);
        CHECK(j.get<std::vector<std::uint32_t>>() == std::vector<std::uint32_t>{1, 2});
        CHECK(json::load<std::vector<WrapperTestIndex>>(j) == indices);
    }

    {
        nlohmann::json j;
        DataWithIndex data;
        data.set_index(WrapperTestIndex{7});
        json::save(j, data);
        CHECK(j.at("index").get<std::uint32_t>() == 7);
        CHECK(json::load<DataWithIndex>(j).get_index() == data.get_index());
    }
}

// ----------------------------------------------------
// pimpl related

#define IRIS_TEST_MY_PIMPL_DATA_FIELD_DEFS \
    (((std::map<std::string, int>), int_map)) \
    ((int, age))

struct MyPimplData
{
    IRIS_MARSHAL_PIMPL_CLASS(MyPimplData)
    IRIS_MARSHAL_PIMPL_FIELD_DECLARE(IRIS_TEST_MY_PIMPL_DATA_FIELD_DEFS)
};

IRIS_MARSHAL_ADAPT_DEFS(MyPimplData, IRIS_TEST_MY_PIMPL_DATA_FIELD_DEFS);

// ----------------------------------

struct MyPimplData::Impl
{
    IRIS_MARSHAL_PIMPL_FIELD_DEFS(IRIS_TEST_MY_PIMPL_DATA_FIELD_DEFS)
};

IRIS_MARSHAL_PIMPL_CLASS_DEFINE(MyPimplData);
IRIS_MARSHAL_PIMPL_FIELD_ACCESS_DEFINE(MyPimplData, IRIS_TEST_MY_PIMPL_DATA_FIELD_DEFS);

TEST_CASE("marshal: pimpl")
{
    nlohmann::json j;
    MyPimplData p_data;
    p_data.set_age(42);
    p_data.set_int_map({{"foo", 5}});

    json::save(j, p_data);
    CHECK(j.at("age").get<int>() == 42);
    CHECK(j.at("int_map").get<std::map<std::string, int>>() == std::map<std::string, int>{{"foo", 5}});

    auto const loaded_p_data = json::load<MyPimplData>(j);
    CHECK(loaded_p_data.get_age() == p_data.get_age());
    CHECK(loaded_p_data.get_int_map() == p_data.get_int_map());
}
