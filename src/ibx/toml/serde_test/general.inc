// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/{toml,toml_edit}/tests/serde/general.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

namespace ib::IB_TOML_CRATE::test::general
{

using collections::BTreeMap;
using collections::HashSet;
using toml_datetime::Date;
using toml_datetime::Datetime;
using toml_datetime::Time;

template <typename T>
struct FieldA
{
    T a{};

public:
    IB_SERDE_FIELDS(FieldA, a)
};

template <typename T>
struct FieldAb
{
    T a_b{};

public:
    IB_SERDE_FIELDS(FieldAb, a_b)
};

IB_TEST(smoke)
{
    equivalent(FieldA<i64>{2}, toml::table("a", 2));
}

struct Renamed
{
    i64 a_b = 0;

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("a-b", a_b);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Renamed>
    {
        auto res = Renamed{};
        _TRY(serde::deserialize_struct(des, {"Foo2"}, serde::field("a-b", res.a_b)));
        return res;
    }
};

IB_TEST(smoke_hyphen)
{
    equivalent(FieldAb<i64>{2}, toml::table("a_b", 2));
    equivalent(Renamed{2}, toml::table("a-b", 2));
}

struct Nested
{
    i64 a = 0;
    FieldA<String> b{};

public:
    IB_SERDE_FIELDS(Nested, a, b)
};

IB_TEST(nested)
{
    equivalent(Nested{2, {s("test")}}, toml::table("a", 2, "b", toml::table("a", "test")));
}

struct Range10
{
    usize val = 0;

public:
    void serialize(auto& ser) const { ser.serialize_any(val); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Range10>
    {
        auto res = des.template deserialize_any<usize>();
        _TRY(res);
        const auto val = res.unwrap_unchecked();
        if (val > 10)
        {
            return D::custom_error("more than 10");
        }
        return Range10{val};
    }
};

IB_TEST(application_decode_error)
{
    check_ok(toml::Value{5}.try_into<Range10>(), "5");
    ib::assert_(toml::Value{"not an isize"}.try_into<Range10>().is_err(), "a string");
    ib::assert_(toml::Value{11}.try_into<Range10>().is_err(), "it is too large");
}

IB_TEST(array)
{
    equivalent(FieldA<Vec<i64>>{vec_of<i64>(1, 2, 3, 4)}, toml::table("a", toml::array(1, 2, 3, 4)));
}

struct WithMaps
{
    BTreeMap<String, i64> map{};
    HashSet<char32_t> set{};

public:
    IB_SERDE_FIELDS(WithMaps, map, set)
};

IB_TEST(hashmap)
{
    auto literal = WithMaps{};
    literal.set.insert(U'a');
    literal.map.insert(s("bar"), 4);
    literal.map.insert(s("foo"), 10);
    equivalent(literal, toml::table("map", toml::table("bar", 4, "foo", 10), "set", toml::array("a")));
}

IB_TEST(table_array)
{
    equivalent(FieldA<Vec<FieldA<i64>>>{vec_of(FieldA<i64>{1}, FieldA<i64>{2})},
        toml::table("a", toml::array(toml::table("a", 1), toml::table("a", 2))));
}

struct Foo
{
    i64 bar = 0;

public:
    IB_SERDE_FIELDS(Foo, bar)
};

struct Bar
{
    Foo foo{};

public:
    IB_SERDE_FIELDS(Bar, foo)
};

IB_TEST(type_errors)
{
    check_errors<Foo>(toml::table("bar", "a"), 
        "TOML parse error at line 1, column 7\n"
        "  |\n"
        "1 | bar = \"a\"\n"
        "  |       ^^^\n"
        "invalid type: string \"a\", expected i64\n", 
        "invalid type: string \"a\", expected i64\n"
        "in `bar`\n");
    check_errors<Bar>(toml::table("foo", toml::table("bar", "a")), pick(
        "TOML parse error at line 2, column 7\n"
        "  |\n"
        "2 | bar = \"a\"\n"
        "  |       ^^^\n"
        "invalid type: string \"a\", expected i64\n", 
        "TOML parse error at line 1, column 15\n"
        "  |\n"
        "1 | foo = { bar = \"a\" }\n"
        "  |               ^^^\n"
        "invalid type: string \"a\", expected i64\n"), 
        "invalid type: string \"a\", expected i64\n"
        "in `foo.bar`\n");
}

IB_TEST(missing_errors)
{
    check_errors<Foo>(toml::table(), 
        "TOML parse error at line 1, column 1\n"
        "  |\n"
        "1 | \n"
        "  | ^\n"
        "missing field `bar`\n", "missing field `bar`\n");
}

struct WithTest
{
    String test{};

public:
    IB_SERDE_FIELDS(WithTest, test)
};

/// `#[serde(untagged)]`
struct Untagged
{
    Option<i64> bar{};
    Option<String> baz{};
    WithTest last{};

public:
    static auto of(i64 val) -> Untagged { return {Option<i64>{val}}; }
    static auto of(String val) -> Untagged { return {{}, Option<String>{mem::move(val)}}; }
    static auto of(WithTest val) -> Untagged { return {{}, {}, mem::move(val)}; }

    void serialize(auto& ser) const
    {
        bar ? ser.serialize_any(*bar) : (baz ? ser.serialize_any(*baz) : ser.serialize_any(last));
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Untagged>
    {
        auto content_res = des.deserialize_content();
        _TRY(content_res);
        const auto content = content_res.unwrap_unchecked();
        if (auto res = serde::from_content<i64, D>(content); res.is_ok())
        {
            return Untagged::of(res.unwrap_unchecked());
        }
        if (auto res = serde::from_content<String, D>(content); res.is_ok())
        {
            return Untagged::of(res.unwrap_unchecked());
        }
        if (auto res = serde::from_content<WithTest, D>(content); res.is_ok())
        {
            return Untagged::of(res.unwrap_unchecked());
        }
        return D::custom_error("data did not match any variant of untagged enum E");
    }
};

IB_TEST(parse_enum)
{
    equivalent(FieldA<Untagged>{Untagged::of(10)}, toml::table("a", 10));
    equivalent(FieldA<Untagged>{Untagged::of(s("foo"))}, toml::table("a", "foo"));
    equivalent(
        FieldA<Untagged>{Untagged::of(WithTest{s("test")})}, toml::table("a", toml::table("test", "test")));
}

/// an enum of units, `N` tells which names it has
template <usize N>
struct Sort
{
    usize index = 0;

    static constexpr Str VARIANTS[2] = {N == 0 ? "asc" : "ascending", N == 0 ? "desc" : "Desc"};

public:
    auto cmp(const Sort& other) const -> i32 { return index < other.index ? -1 : (index > other.index ? 1 : 0); }

    auto operator<=>(const Sort& other) const -> i32 { return this->cmp(other); }

    auto operator==(const Sort& other) const -> bool { return index == other.index; }

    void serialize(auto& ser) const { ser.serialize_unit_variant(VARIANTS[index]); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Sort>
    {
        auto res = serde::deserialize_unit_enum(des, "Sort", VARIANTS);
        _TRY(res);
        return Sort{res.unwrap_unchecked()};
    }
};

IB_TEST(parse_enum_string)
{
    equivalent(FieldA<Sort<0>>{{1}}, toml::table("a", "desc"));
}

/// `Int(i32, i32)` and `String(String, String)`, or the same with the names `first` and `second`
template <bool IS_STRUCT>
struct Pair
{
    Option<Tuple<i32, i32>> num{};
    Tuple<String, String> text{String{}, String{}};

    static constexpr Str VARIANTS[] = {"Int", "String"};

public:
    void serialize(auto& ser) const { num ? this->serialize(ser, "Int", *num) : this->serialize(ser, "String", text); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Pair>
    {
        auto access_res = des.deserialize_enum("Enum", VARIANTS);
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        auto res = Pair{};
        if (access.index() == 0)
        {
            auto val = Pair::template read<i32, D>(access);
            _TRY(val);
            res.num = Option<Tuple<i32, i32>>{val.unwrap_unchecked()};
        }
        else
        {
            auto val = Pair::template read<String, D>(access);
            _TRY(val);
            res.text = val.unwrap_unchecked();
        }
        return res;
    }

private:
    static void serialize(auto& ser, Str name, const auto& val)
    {
        if constexpr (IS_STRUCT)
        {
            auto obj = ser.serialize_struct_variant(name);
            obj.serialize_entry("first", val.template get<0>());
            obj.serialize_entry("second", val.template get<1>());
        }
        else
        {
            auto seq = ser.serialize_tuple_variant(name);
            seq.serialize_element(val.template get<0>());
            seq.serialize_element(val.template get<1>());
        }
    }

    template <typename T, typename D>
    static auto read(auto& access) -> D::template Result<Tuple<T, T>>
    {
        if constexpr (IS_STRUCT)
        {
            auto first = T{};
            auto second = T{};
            _TRY(access.struct_variant({"Enum"}, serde::field("first", first), serde::field("second", second)));
            return Tuple<T, T>{mem::move(first), mem::move(second)};
        }
        else
        {
            return access.template tuple_variant<T, T>();
        }
    }
};

template <bool IS_STRUCT>
struct Pairs
{
    Vec<Pair<IS_STRUCT>> inner{};

public:
    IB_SERDE_FIELDS(Pairs, inner)

    static auto example() -> Pairs
    {
        return {vec_of(Pair<IS_STRUCT>{Option<Tuple<i32, i32>>{Tuple<i32, i32>{1, 1}}},
            Pair<IS_STRUCT>{{}, Tuple<String, String>{s("2"), s("2")}})};
    }
};

IB_TEST(parse_tuple_variant)
{
    const auto input = Pairs<false>::example();
    ib::assert_eq(test::to_string(input).unwrap(), pick(
        "[[inner]]\n"
        "Int = [1, 1]\n"
        "\n"
        "[[inner]]\n"
        "String = [\"2\", \"2\"]\n", "inner = [{ Int = [1, 1] }, { String = [\"2\", \"2\"] }]\n"));
    ib::assert_eq(test::to_string_pretty(input).unwrap(), 
        "[[inner]]\n"
        "Int = [\n"
        "    1,\n"
        "    1,\n"
        "]\n"
        "\n"
        "[[inner]]\n"
        "String = [\n"
        "    \"2\",\n"
        "    \"2\",\n"
        "]\n");
    equivalent(input,
        toml::table("inner",
            toml::array(toml::table("Int", toml::array(1, 1)), toml::table("String", toml::array("2", "2")))));
}

IB_TEST(parse_struct_variant)
{
    const auto input = Pairs<true>::example();
    ib::assert_eq(test::to_string(input).unwrap(), pick(
        "[[inner]]\n"
        "\n"
        "[inner.Int]\n"
        "first = 1\n"
        "second = 1\n"
        "\n"
        "[[inner]]\n"
        "\n"
        "[inner.String]\n"
        "first = \"2\"\n"
        "second = \"2\"\n", "inner = [{ Int = { first = 1, second = 1 } }, { String = { first = \"2\", second = \"2\" } }]\n"));
    ib::assert_eq(test::to_string_pretty(input).unwrap(), 
        "[[inner]]\n"
        "\n"
        "[inner.Int]\n"
        "first = 1\n"
        "second = 1\n"
        "\n"
        "[[inner]]\n"
        "\n"
        "[inner.String]\n"
        "first = \"2\"\n"
        "second = \"2\"\n");
    equivalent(input,
        toml::table("inner",
            toml::array(toml::table("Int", toml::table("first", 1, "second", 1)),
                toml::table("String", toml::table("first", "2", "second", "2")))));
}

IB_TEST(map_key_unit_variants)
{
    // the order of the variants is not the one of their names
    if (!toml::Table::PRESERVES_ORDER)
    {
        return;
    }
    auto map = BTreeMap<Sort<1>, i32>{};
    map.insert({0}, 1);
    map.insert({1}, 2);
    equivalent(map, toml::table("ascending", 1, "Desc", 2));
}

struct Empty
{
public:
    void serialize(auto& ser) const { ser.serialize_unit_struct("Bar"); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Empty>
    {
        _TRY(des.deserialize_unit_struct("Bar"));
        return Empty{};
    }
};

IB_TEST(empty_arrays)
{
    equivalent(FieldA<Vec<Empty>>{}, toml::table("a", toml::array()));
}

IB_TEST(extra_keys)
{
    const auto table = toml::table("a", 2, "b", 2);
    check_ok(table.try_into<FieldA<i64>>(), R"({"a": 2})");
    check_ok(from_str<FieldA<i64>>(test::to_string(table).unwrap().as_str()), R"({"a": 2})");
    check_ok(from_str<FieldA<i64>>(test::to_string_pretty(table).unwrap().as_str()), R"({"a": 2})");
}

template <typename T>
struct NewType
{
    T val{};

public:
    auto cmp(const NewType& other) const -> i32 { return val.as_str().cmp(other.val.as_str()); }

    auto operator<=>(const NewType& other) const -> i32 { return this->cmp(other); }

    auto operator==(const NewType& other) const -> bool { return val == other.val; }

    IB_SERDE_NEWTYPE(NewType, T)
};

template <typename T>
struct FieldB
{
    T b{};

public:
    IB_SERDE_FIELDS(FieldB, b)
};

struct Xyz
{
    u32 x = 0;
    u32 y = 1;
    u32 z = 2;

public:
    IB_SERDE_FIELDS(Xyz, x, y, z)
};

IB_TEST(newtypes)
{
    equivalent(FieldB<NewType<u32>>{{2}}, toml::table("b", 2));
}

IB_TEST(newtypes2)
{
    equivalent(
        FieldB<NewType<Option<Xyz>>>{{Option<Xyz>{Xyz{}}}}, toml::table("b", toml::table("x", 0, "y", 1, "z", 2)));
}

struct Variant
{
    u8 val = 0;

    static constexpr Str VARIANTS[] = {"Variant"};

public:
    void serialize(auto& ser) const { ser.serialize_newtype_variant("Variant", val); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Variant>
    {
        auto access_res = des.deserialize_enum("Enum", VARIANTS);
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        auto res = access.template newtype_variant<u8>();
        _TRY(res);
        return Variant{res.unwrap_unchecked()};
    }
};

struct WithField
{
    Variant field{};

public:
    IB_SERDE_FIELDS(WithField, field)
};

IB_TEST(newtype_variant)
{
    equivalent(WithField{{21}}, toml::table("field", toml::table("Variant", 21)));
}

IB_TEST(newtype_key)
{
    auto map = BTreeMap<NewType<String>, u32>{};
    map.insert({s("x")}, 1);
    map.insert({s("y")}, 2);
    equivalent(map, toml::table("x", 1, "y", 2));
}

struct Entity
{
    i32 pos[2] = {1, 2};

public:
    IB_SERDE_FIELDS(Entity, pos)
};

IB_TEST(fixed_size_array)
{
    equivalent(Entity{}, toml::table("pos", toml::array(1, 2)));
}

struct Collection
{
    Tuple<i64, i64, i64> elems{0, 1, 2};

public:
    IB_SERDE_FIELDS(Collection, elems)
};

IB_TEST(homogeneous_tuple)
{
    equivalent(Collection{}, toml::table("elems", toml::array(0, 1, 2)));
}

struct Object
{
    Tuple<Vec<String>, Vec<String>, Vec<String>> obj{Vec<String>{}, Vec<String>{}, Vec<String>{}};

public:
    IB_SERDE_FIELDS(Object, obj)
};

IB_TEST(homogeneous_tuple_struct)
{
    auto literal = Object{};
    literal.obj.get<0>() = vec_of(s("foo"));
    literal.obj.get<2>() = vec_of(s("bar"), s("baz"));
    equivalent(
        literal, toml::table("obj", toml::array(toml::array("foo"), toml::array(), toml::array("bar", "baz"))));
}

IB_TEST(json_interoperability)
{
    auto des = serde::json::Deserializer::from_str(
        "\n"
        "        {\"any\":1}\n"
        "    ");
    ib::assert_eq(des.deserialize_any<toml::Table>().unwrap(), toml::table("any", 1));
}

/// `#[serde(untagged, expecting = "expected a boolean or an integer")]`
struct U32OrBool
{
    Option<u32> num{};
    bool flag = false;

public:
    void serialize(auto& ser) const { num ? ser.serialize_any(*num) : ser.serialize_any(flag); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<U32OrBool>
    {
        auto content_res = des.deserialize_content();
        _TRY(content_res);
        const auto content = content_res.unwrap_unchecked();
        if (auto res = serde::from_content<u32, D>(content); res.is_ok())
        {
            return U32OrBool{Option<u32>{res.unwrap_unchecked()}};
        }
        if (auto res = serde::from_content<bool, D>(content); res.is_ok())
        {
            return U32OrBool{{}, res.unwrap_unchecked()};
        }
        return D::custom_error("expected a boolean or an integer");
    }
};

struct Dev
{
    U32OrBool debug{};

public:
    IB_SERDE_FIELDS(Dev, debug)
};

struct Profile
{
    Dev dev{};

public:
    IB_SERDE_FIELDS(Profile, dev)
};

struct Package
{
    String name{};
    String version{};
    Vec<String> authors{};

public:
    IB_SERDE_FIELDS(Package, name, version, authors)
};

struct WithProfile
{
    Profile profile{};

public:
    IB_SERDE_FIELDS(WithProfile, profile)
};

struct Manifest
{
    Vec<String> cargo_features{};
    Package package{};
    Profile profile{};

public:
    IB_SERDE_FIELDS(Manifest, cargo_features, package, profile)
};

IB_TEST(error_includes_key)
{
    check_err(from_str<WithProfile>(
        "\n"
        "[package]\n"
        "name = \"foo\"\n"
        "version = \"0.0.0\"\n"
        "authors = []\n"
        "\n"
        "[profile.dev]\n"
        "debug = 'a'\n"), 
        "TOML parse error at line 8, column 9\n"
        "  |\n"
        "8 | debug = 'a'\n"
        "  |         ^^^\n"
        "expected a boolean or an integer\n");
    check_err(from_str<WithProfile>(
        "\n"
        "[package]\n"
        "name = \"foo\"\n"
        "version = \"0.0.0\"\n"
        "authors = []\n"
        "\n"
        "[profile]\n"
        "dev = { debug = 'a' }\n"), 
        "TOML parse error at line 8, column 17\n"
        "  |\n"
        "8 | dev = { debug = 'a' }\n"
        "  |                 ^^^\n"
        "expected a boolean or an integer\n");
}

struct Name
{
    String name{};

public:
    IB_SERDE_FIELDS(Name, name)
};

struct WithPackage
{
    Name package{};

public:
    IB_SERDE_FIELDS(WithPackage, package)
};

IB_TEST(newline_key_value)
{
    ib::assert_eq(test::to_string(Name{s("foo")}).unwrap(), "name = \"foo\"\n");
    ib::assert_eq(test::to_string_pretty(Name{s("foo")}).unwrap(), "name = \"foo\"\n");
}

IB_TEST(newline_table)
{
    ib::assert_eq(test::to_string(WithPackage{{s("foo")}}).unwrap(), pick(
        "[package]\n"
        "name = \"foo\"\n", "package = { name = \"foo\" }\n"));
    ib::assert_eq(test::to_string_pretty(WithPackage{{s("foo")}}).unwrap(), 
        "[package]\n"
        "name = \"foo\"\n");
}

IB_TEST(newline_dotted_table)
{
    const auto package = WithProfile{Profile{Dev{U32OrBool{{}, true}}}};
    ib::assert_eq(test::to_string(package).unwrap(), pick(
        "[profile.dev]\n"
        "debug = true\n", "profile = { dev = { debug = true } }\n"));
    ib::assert_eq(test::to_string_pretty(package).unwrap(), 
        "[profile.dev]\n"
        "debug = true\n");
}

IB_TEST(newline_mixed_tables)
{
    const auto package = Manifest{{}, {s("foo"), s("1.0.0"), {}}, Profile{Dev{U32OrBool{{}, true}}}};
    ib::assert_eq(test::to_string(package).unwrap(), pick(
        "cargo_features = []\n"
        "\n"
        "[package]\n"
        "name = \"foo\"\n"
        "version = \"1.0.0\"\n"
        "authors = []\n"
        "\n"
        "[profile.dev]\n"
        "debug = true\n", 
        "cargo_features = []\n"
        "package = { name = \"foo\", version = \"1.0.0\", authors = [] }\n"
        "profile = { dev = { debug = true } }\n"));
    ib::assert_eq(test::to_string_pretty(package).unwrap(), 
        "cargo_features = []\n"
        "\n"
        "[package]\n"
        "name = \"foo\"\n"
        "version = \"1.0.0\"\n"
        "authors = []\n"
        "\n"
        "[profile.dev]\n"
        "debug = true\n");
}

IB_TEST(i64_min)
{
    equivalent(FieldAb<i64>{num::Int<i64>::MIN}, toml::table("a_b", num::Int<i64>::MIN));
}

IB_TEST(i64_max)
{
    equivalent(FieldAb<i64>{num::Int<i64>::MAX}, toml::table("a_b", num::Int<i64>::MAX));
}

/// `toml` can read and write every integer, `toml_edit` and the values of `toml` only the ones of an `i64`
template <typename T>
static void check_large_int(T value, Str text, Str error_edit, Str error_table)
{
    const auto literal = FieldAb<T>{value};
    const auto document = string::format("\na_b = {}\n", text);
    if (IS_EDIT)
    {
        check_err(test::to_string(literal), error_edit);
        check_err(test::to_string_pretty(literal), error_edit);
        const auto marks = String::from("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^");
        check_err(from_str<FieldAb<T>>(document.as_str()),
            string::format("TOML parse error at line 2, column 7\n  |\n2 | a_b = {}\n  |       {}\n"
                           "integer number overflowed\n",
                text,
                marks.as_str()[{0, text.len()}])
                .as_str());
    }
    else
    {
        ib::assert_eq(test::to_string(literal).unwrap(), string::format("a_b = {}\n", text));
        ib::assert_eq(test::to_string_pretty(literal).unwrap(), string::format("a_b = {}\n", text));
        auto res = from_str<FieldAb<T>>(document.as_str());
        ib::assert_(res.is_ok() && res.as_ok()->a_b == value, "{}", text);
    }
    check_err(toml::Table::try_from(literal), error_table);
    check_err(toml::Value::try_from(literal), error_table);
}

IB_TEST(u64_max)
{
    check_large_int(num::Int<u64>::MAX,
        "18446744073709551615",
        "out-of-range value for u64 type",
        "u64 value was too large");
}

#if IB_HAS_INT128
IB_TEST(i128_min)
{
    check_large_int(serde::i128(serde::u128{1} << 127),
        "-170141183460469231731687303715884105728",
        "i128 is not supported",
        "i128 is not supported");
}

IB_TEST(i128_max)
{
    check_large_int(serde::i128(~serde::u128{0} >> 1),
        "170141183460469231731687303715884105727",
        "i128 is not supported",
        "i128 is not supported");
}

IB_TEST(u128_max)
{
    check_large_int(~serde::u128{0},
        "340282366920938463463374607431768211455",
        "u128 is not supported",
        "u128 is not supported");
}
#endif

IB_TEST(float_min)
{
    equivalent(FieldAb<f64>{-0x1.fffffffffffffp1023}, toml::table("a_b", -0x1.fffffffffffffp1023));
}

IB_TEST(float_max)
{
    equivalent(FieldAb<f64>{0x1.fffffffffffffp1023}, toml::table("a_b", 0x1.fffffffffffffp1023));
}

IB_TEST(unsupported_root_type)
{
    check_err(test::to_string(Str{"value"}), pick("unsupported str type", "unsupported rust type"));
    check_err(test::to_string_pretty(Str{"value"}), pick("unsupported str type", "unsupported rust type"));
}

struct WithUnit
{
    Unit unused{};

public:
    IB_SERDE_FIELDS(WithUnit, unused)
};

IB_TEST(unsupported_nested_type)
{
    check_err(test::to_string(WithUnit{}), "unsupported unit type");
    check_err(test::to_string_pretty(WithUnit{}), "unsupported unit type");
}

struct Compare
{
    static constexpr Str VARIANTS[] = {"Gt"};

public:
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Compare>
    {
        auto access_res = des.deserialize_enum("Compare", VARIANTS);
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        _TRY(access.template newtype_variant<u32>());
        return Compare{};
    }
};

struct DataFile
{
    Compare data{};

public:
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<DataFile>
    {
        auto res = DataFile{};
        _TRY(serde::deserialize_struct(des, {"DataFile"}, serde::field("data", res.data)));
        return res;
    }
};

IB_TEST(table_type_enum_regression_issue_388)
{
    ib::assert_(from_str<DataFile>(
        "\n"
        "        data.Gt = 5\n"
        "        ").is_ok(), "dotted table");
    ib::assert_(from_str<DataFile>(
        "\n"
        "        data = { Gt = 5 }\n"
        "        ").is_ok(), "inline table");
}

IB_TEST(deserialize_datetime_from_value_issue_440)
{
    const auto input = Str{"1979-05-27T07:32:00Z"};
    const auto value = value_from_str<toml::Value>(input).unwrap();
    ib::assert_eq(value.try_into<String>().unwrap(), input);
    ib::assert_eq(string::format("{}", value.try_into<Datetime>().unwrap()), input);
}

template <typename T>
struct WithDate
{
    T date{};

public:
    IB_SERDE_FIELDS(WithDate, date)
};

IB_TEST(serialize_datetime_issue_333)
{
    const auto input = WithDate<Datetime>{Datetime::from(Date{2022, 1, 1})};
    ib::assert_eq(test::to_string(input).unwrap(), "date = 2022-01-01\n");
    ib::assert_eq(test::to_string_pretty(input).unwrap(), "date = 2022-01-01\n");
    ib::assert_eq(test::to_string_value(input.date).unwrap(), "2022-01-01");
}

IB_TEST(serialize_date)
{
    const auto input = WithDate<Date>{Date{2024, 1, 1}};
    ib::assert_eq(test::to_string(input).unwrap(), "date = 2024-01-01\n");
    ib::assert_eq(test::to_string_pretty(input).unwrap(), "date = 2024-01-01\n");
    ib::assert_eq(test::to_string_value(input.date).unwrap(), "2024-01-01");
}

IB_TEST(serialize_time)
{
    const auto input = WithDate<Time>{Time{5, 0, {}, {}}};
    ib::assert_eq(test::to_string(input).unwrap(), "date = 05:00\n");
    ib::assert_eq(test::to_string_pretty(input).unwrap(), "date = 05:00\n");
    ib::assert_eq(test::to_string_value(input.date).unwrap(), "05:00");
}

IB_TEST(deserialize_date)
{
    const auto document = from_str<WithDate<Date>>("date = 2024-01-01").unwrap();
    ib::assert_eq(document.date == Date{2024, 1, 1}, true);
    const auto error = error_of(from_str<WithDate<Date>>("date = 2024-01-01T05:00:00"));
    ib::assert_eq(error.message(), "invalid type: local datetime, expected local date");
}

struct WithTime
{
    Time time{};

public:
    IB_SERDE_FIELDS(WithTime, time)
};

IB_TEST(deserialize_time)
{
    const auto document = from_str<WithTime>("time = 05:00:00").unwrap();
    ib::assert_eq(document.time == Time{5, 0, Option<u8>{u8(0)}, {}}, true);
    const auto error = error_of(from_str<WithTime>("time = 2024-01-01T05:00:00"));
    ib::assert_eq(error.message(), "invalid type: local datetime, expected local time");
}

template <typename T>
struct WithValues
{
    Vec<T> values{};

public:
    IB_SERDE_FIELDS(WithValues, values)
};

IB_TEST(serialize_array_with_none_value)
{
    using Item = Option<usize>;
    const auto input = WithValues<Item>{vec_of(Item{1U}, Item{2U}, Item{3U})};
    ib::assert_eq(test::to_string(input).unwrap(), "values = [1, 2, 3]\n");
    ib::assert_eq(test::to_string_pretty(input).unwrap(), 
        "values = [\n"
        "    1,\n"
        "    2,\n"
        "    3,\n"
        "]\n");

    const auto with_none = WithValues<Item>{vec_of(Item{1U}, Item{}, Item{3U})};
    check_err(test::to_string(with_none), "unsupported None value");
    check_err(test::to_string_pretty(with_none), "unsupported None value");
}

struct OptionalField
{
    u8 x = 0;
    Option<u8> y{};

public:
    IB_SERDE_FIELDS(OptionalField, x, y)

    static auto of(u8 a, u8 b) -> OptionalField { return {a, b != 0 ? Option<u8>{b} : Option<u8>{}}; }
};

IB_TEST(serialize_array_with_optional_struct_field)
{
    const auto input = WithValues<OptionalField>{
        vec_of(OptionalField::of(0, 4), OptionalField::of(2, 5), OptionalField::of(3, 7))};
    ib::assert_eq(test::to_string(input).unwrap(), pick(
        "[[values]]\n"
        "x = 0\n"
        "y = 4\n"
        "\n"
        "[[values]]\n"
        "x = 2\n"
        "y = 5\n"
        "\n"
        "[[values]]\n"
        "x = 3\n"
        "y = 7\n", "values = [{ x = 0, y = 4 }, { x = 2, y = 5 }, { x = 3, y = 7 }]\n"));
    ib::assert_eq(test::to_string_pretty(input).unwrap(), 
        "[[values]]\n"
        "x = 0\n"
        "y = 4\n"
        "\n"
        "[[values]]\n"
        "x = 2\n"
        "y = 5\n"
        "\n"
        "[[values]]\n"
        "x = 3\n"
        "y = 7\n");

    const auto with_none = WithValues<OptionalField>{
        vec_of(OptionalField::of(0, 4), OptionalField::of(2, 0), OptionalField::of(3, 7))};
    ib::assert_eq(test::to_string(with_none).unwrap(), pick(
        "[[values]]\n"
        "x = 0\n"
        "y = 4\n"
        "\n"
        "[[values]]\n"
        "x = 2\n"
        "\n"
        "[[values]]\n"
        "x = 3\n"
        "y = 7\n", "values = [{ x = 0, y = 4 }, { x = 2 }, { x = 3, y = 7 }]\n"));
    ib::assert_eq(test::to_string_pretty(with_none).unwrap(), 
        "[[values]]\n"
        "x = 0\n"
        "y = 4\n"
        "\n"
        "[[values]]\n"
        "x = 2\n"
        "\n"
        "[[values]]\n"
        "x = 3\n"
        "y = 7\n");
}

struct Choice
{
    Option<OptionalField> optional{};

public:
    static auto of(u8 a, u8 b) -> Choice { return {Option<OptionalField>{OptionalField::of(a, b)}}; }

    void serialize(auto& ser) const
    {
        optional ? ser.serialize_newtype_variant("Optional", *optional) : ser.serialize_unit_variant("Empty");
    }
};

struct Choices
{
    Vec<Choice> values{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("values", values);
    }
};

IB_TEST(serialize_array_with_enum_of_optional_struct_field)
{
    const auto input = Choices{vec_of(Choice::of(0, 4), Choice{}, Choice::of(2, 5), Choice::of(3, 7))};
    ib::assert_eq(test::to_string(input).unwrap(), "values = [{ Optional = { x = 0, y = 4 } }, \"Empty\", { Optional = { x = 2, y = 5 } }, { Optional = { x = 3, y = 7 } }]\n");
    ib::assert_eq(test::to_string_pretty(input).unwrap(), 
        "values = [\n"
        "    { Optional = { x = 0, y = 4 } },\n"
        "    \"Empty\",\n"
        "    { Optional = { x = 2, y = 5 } },\n"
        "    { Optional = { x = 3, y = 7 } },\n"
        "]\n");

    const auto with_none = Choices{vec_of(Choice::of(0, 4), Choice{}, Choice::of(2, 0), Choice::of(3, 7))};
    ib::assert_eq(test::to_string(with_none).unwrap(), "values = [{ Optional = { x = 0, y = 4 } }, \"Empty\", { Optional = { x = 2 } }, { Optional = { x = 3, y = 7 } }]\n");
    ib::assert_eq(test::to_string_pretty(with_none).unwrap(), 
        "values = [\n"
        "    { Optional = { x = 0, y = 4 } },\n"
        "    \"Empty\",\n"
        "    { Optional = { x = 2 } },\n"
        "    { Optional = { x = 3, y = 7 } },\n"
        "]\n");
}

template <typename T>
struct CanBeEmpty
{
    T a{};
    T b{};

public:
    IB_SERDE_FIELDS_DEFAULT(CanBeEmpty, a, b)
};

static constexpr auto EMPTY_JSON =
    Str{R"({"bar": {"a": null, "b": null}, "baz": {"a": null, "b": null}, )"
        R"("bazv": {"a": "foo", "b": null}, "foo": {"a": null, "b": null}})"};

IB_TEST(serialize_struct_with_none_string)
{
    const auto value = from_str<BTreeMap<String, CanBeEmpty<Option<String>>>>(
        "[bar]\n"
        "\n"
        "[baz]\n"
        "\n"
        "[bazv]\n"
        "a = \"foo\"\n"
        "\n"
        "[foo]").unwrap();
    ib::assert_eq(show(value), EMPTY_JSON);
    ib::assert_eq(test::to_string(value).unwrap(), pick(
        "[bar]\n"
        "\n"
        "[baz]\n"
        "\n"
        "[bazv]\n"
        "a = \"foo\"\n"
        "\n"
        "[foo]\n", 
        "bar = {}\n"
        "baz = {}\n"
        "bazv = { a = \"foo\" }\n"
        "foo = {}\n"));
    ib::assert_eq(test::to_string_pretty(value).unwrap(), 
        "[bar]\n"
        "\n"
        "[baz]\n"
        "\n"
        "[bazv]\n"
        "a = \"foo\"\n"
        "\n"
        "[foo]\n");
}

IB_TEST(serialize_struct_with_none_vec)
{
    using Items = Option<Vec<Empty>>;
    equivalent(FieldA<Items>{}, toml::table());
    equivalent(FieldA<Items>{Items{Vec<Empty>{}}}, toml::table("a", toml::array()));
}

struct Leaf
{
    String a{};
    f64 b = 0;

public:
    IB_SERDE_FIELDS(Leaf, a, b)
};

struct Tree
{
    Option<Box<Tree>> a{};
    Leaf b{};

public:
    IB_SERDE_FIELDS(Tree, a, b)
};

IB_TEST(serialize_struct_with_none_struct)
{
    auto child = Tree{{}, {s("foo"), 4.5}};
    equivalent(Tree{Option<Box<Tree>>{Box<Tree>::new_(mem::move(child))}, {s("bar"), 1.0}},
        toml::table("a", toml::table("b", toml::table("a", "foo", "b", 4.5)), "b", toml::table("a", "bar", "b", 1.0)));
}

IB_TEST(serialize_struct_with_newtype_with_none)
{
    const auto value = from_str<BTreeMap<String, CanBeEmpty<NewType<Option<String>>>>>(
        "[bar]\n"
        "\n"
        "[baz]\n"
        "\n"
        "[bazv]\n"
        "a = \"foo\"\n"
        "\n"
        "[foo]").unwrap();
    ib::assert_eq(show(value), EMPTY_JSON);
    ib::assert_eq(test::to_string(value).unwrap(), pick(
        "[bar]\n"
        "\n"
        "[baz]\n"
        "\n"
        "[bazv]\n"
        "a = \"foo\"\n"
        "\n"
        "[foo]\n", 
        "bar = {}\n"
        "baz = {}\n"
        "bazv = { a = \"foo\" }\n"
        "foo = {}\n"));
    ib::assert_eq(test::to_string_pretty(value).unwrap(), 
        "[bar]\n"
        "\n"
        "[baz]\n"
        "\n"
        "[bazv]\n"
        "a = \"foo\"\n"
        "\n"
        "[foo]\n");
}

struct NoFields
{
public:
    IB_SERDE_EMPTY(NoFields)
};

struct WithBench
{
    NoFields package{};
    Vec<NoFields> bench{};

public:
    IB_SERDE_FIELDS(WithBench, package, bench)
};

IB_TEST(span_for_sequence_as_map)
{
    const auto error = error_of(from_str<WithBench>(
        "\n"
        "[package]\n"
        "name = \"foo\"\n"
        "version = \"0.1.0\"\n"
        "edition = \"2021\"\n"
        "[[bench.foo]]\n"));
    ib::assert_eq(show(*error.span()), "61..66");
}

// upstream has no test of it for toml_edit
IB_TEST(borrow)
{
    const auto input = Str{"\nkey = \"value\"\n"};
    if (IS_EDIT)
    {
        return;
    }
    const auto table = from_str<BTreeMap<Str, Str>>(input).unwrap();
    const auto value = Str{*table.get("key")};
    ib::assert_eq(value, "value");
    ib::assert_(value.as_ptr() == input.as_ptr() + 8, "it is a copy");
}

struct Inner
{
    String value{};

public:
    IB_SERDE_FIELDS(Inner, value)
};

struct Config
{
    Inner target_linux{};
    Inner containerd_cri{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("cfg(target_os = \"linux\")", target_linux);
        obj.serialize_entry("io.containerd.grpc.v1.cri", containerd_cri);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Config>
    {
        auto res = Config{};
        _TRY(serde::deserialize_struct(des,
            {"Config"},
            serde::field("cfg(target_os = \"linux\")", res.target_linux),
            serde::field("io.containerd.grpc.v1.cri", res.containerd_cri)));
        return res;
    }
};

IB_TEST(attr_key)
{
    const auto config = Config{{s("some value")}, {s("other value")}};
    const auto text = test::to_string(config).unwrap();
    ib::assert_eq(text, pick(
        "['cfg(target_os = \"linux\")']\n"
        "value = \"some value\"\n"
        "\n"
        "[\"io.containerd.grpc.v1.cri\"]\n"
        "value = \"other value\"\n", 
        "'cfg(target_os = \"linux\")' = { value = \"some value\" }\n"
        "\"io.containerd.grpc.v1.cri\" = { value = \"other value\" }\n"));
    check_ok(from_str<Config>(text.as_str()), show(config).as_str());
}

}  // namespace ib::IB_TOML_CRATE::test::general
