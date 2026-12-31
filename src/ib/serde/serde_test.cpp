// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/serde/json.hpp"
#include "ib/serde/serde.hpp"
#include "ib/test/test.hpp"

namespace ib::serde::test
{

struct Shape
{
    enum class Kind : u8
    {
        Empty,
        Circle,
        Rect,
        Named,
    };

    Kind kind = Kind::Empty;
    i64 a = 0;
    i64 b = 0;
    String name{};

    static constexpr Str VARIANTS[] = {"Empty", "Circle", "Rect", "Named"};

public:
    void serialize(auto& ser) const
    {
        switch (kind)
        {
            case Kind::Empty:
                return ser.serialize_unit_variant("Empty");
            case Kind::Circle:
                return ser.serialize_newtype_variant("Circle", a);
            case Kind::Rect:
            {
                auto seq = ser.serialize_tuple_variant("Rect");
                seq.serialize_element(a);
                seq.serialize_element(b);
                return;
            }
            case Kind::Named:
            {
                auto obj = ser.serialize_struct_variant("Named");
                obj.serialize_entry("name", name);
                return;
            }
        }
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Shape>
    {
        auto access_res = des.deserialize_enum("Shape", VARIANTS);
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        auto res = Shape{Kind(access.index())};
        switch (res.kind)
        {
            case Kind::Empty:
                _TRY(access.unit_variant());
                break;
            case Kind::Circle:
            {
                auto val = access.template newtype_variant<i64>();
                _TRY(val);
                res.a = val.unwrap_unchecked();
                break;
            }
            case Kind::Rect:
            {
                auto val = access.template tuple_variant<i64, i64>();
                _TRY(val);
                const auto tuple = val.unwrap_unchecked();
                res.a = tuple.template get<0>();
                res.b = tuple.template get<1>();
                break;
            }
            case Kind::Named:
                _TRY(access.struct_variant({"Named"}, serde::field("name", res.name)));
                break;
        }
        return res;
    }
};

struct Config
{
    i32 id = 0;
    Option<String> title{};
    Vec<Shape> shapes{};
    Tuple<bool, f64> pair{false, 0.0};
    u8 bytes[2] = {};
    char32_t letter = 'x';
    collections::BTreeMap<i16, String> names{};
    i64 level = 7;

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("id", id);
        obj.serialize_entry("title", title);
        obj.serialize_entry("shapes", shapes);
        obj.serialize_entry("pair", pair);
        obj.serialize_entry("bytes", bytes);
        obj.serialize_entry("letter", letter);
        obj.serialize_entry("names", names);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Config>
    {
        auto res = Config{};
        _TRY(serde::deserialize_struct(des, {"Config"}, serde::field("id", res.id), serde::field("title", res.title),
            serde::field("shapes", res.shapes), serde::field("pair", res.pair), serde::field("bytes", res.bytes),
            serde::field("letter", res.letter), serde::field("names", res.names),
            serde::field("level", res.level).with_default()));
        return res;
    }
};

static constexpr auto JSON =
    Str{R"({"id": -3, "title": null, "shapes": ["Empty", {"Circle": 4}, {"Rect": [1, 2]}, {"Named": {"name": "n"}}], )"
        R"("pair": [true, 1.500000], "bytes": [1, 255], "letter": "a", "names": {"-7": "x", "12": "y"}})"};

IB_TEST(json_data_model)
{
    auto des = json::Deserializer::from_str(JSON);
    const auto config = des.deserialize_any<Config>().unwrap();
    ib::assert_eq(config.id, -3);
    ib::assert_eq(config.title.is_none(), true);
    ib::assert_eq(config.shapes.len(), 4U);
    ib::assert_eq(config.shapes[2].b, 2);
    ib::assert_eq(config.shapes[3].name, "n");
    ib::assert_eq(config.pair.get<1>(), 1.5);
    ib::assert_eq(config.bytes[1], 255);
    ib::assert_eq(config.level, 7);
    ib::assert_eq(json::to_string(config), JSON);
}

IB_TEST(json_errors)
{
    const auto parse = [](Str s)
    {
        auto des = json::Deserializer::from_str(s);
        return des.deserialize_any<Shape>().is_ok();
    };
    ib::assert_eq(parse("\"Empty\""), true);
    ib::assert_eq(parse("\"Other\""), false);
    ib::assert_eq(parse("\"Circle\""), false);
    ib::assert_eq(parse("{\"Rect\": [1]}"), false);
    ib::assert_eq(parse("{\"Named\": {}}"), false);
    ib::assert_eq(parse("{\"Named\": {\"name\": \"a\", \"name\": \"b\"}}"), false);
    // others are skipped
    ib::assert_eq(parse("{\"Named\": {\"x\": [1, {\"y\": null}], \"name\": \"a\"}}"), true);
}

IB_TEST(json_set)
{
    auto des = json::Deserializer::from_str("[3, 3, 4]");
    const auto set = des.deserialize_any<collections::HashSet<i32>>().unwrap();
    ib::assert_eq(set.len(), 2U);
    ib::assert_eq(set.contains(4), true);
}

IB_TEST(content)
{
    auto des = json::Deserializer::from_str(R"({"type": "a", "list": [1, -2.5, "s", null, true]})");
    auto val = des.deserialize_content().unwrap();
    ib::assert_eq(val.take("type")->as_str(), "a");
    ib::assert_eq(val.take("type").is_none(), true);
    ib::assert_eq(val.map().len(), 1U);

    using Items = Tuple<u8, f32, String, Option<i32>, bool>;
    const auto items = serde::from_content<Items, json::Deserializer>(val.map()[0].val).unwrap();
    ib::assert_eq(items.get<1>(), -2.5F);
    ib::assert_eq(items.get<2>(), "s");
    ib::assert_eq(items.get<3>().is_none(), true);
}

IB_TEST(int)
{
    ib::assert_eq(string::format("{}", Int::from(num::Int<i64>::MIN)), "-9223372036854775808");
    ib::assert_eq(string::format("{}", Int::from(num::Int<u64>::MAX)), "18446744073709551615");
    ib::assert_eq(string::format("{}", Int::from(0)), "0");
    ib::assert_eq(*Int::from_str("-128")->to<i8>(), i8(-128));
    ib::assert_eq(Int::from_str("-129")->to<i8>().is_none(), true);
    ib::assert_eq(Int::from_str("128")->to<i8>().is_none(), true);
    ib::assert_eq(*Int::from_str("+255")->to<u8>(), u8(255));
    ib::assert_eq(Int::from_str("-1")->to<u8>().is_none(), true);
    ib::assert_eq(*Int::from_str("-0")->to<u8>(), u8(0));
    ib::assert_eq(*Int::from_str("-9223372036854775808")->to<i64>(), num::Int<i64>::MIN);
    ib::assert_eq(Int::from_str("9223372036854775808")->to<i64>().is_none(), true);
    ib::assert_eq(*Int::from_str("18446744073709551615")->to<u64>(), num::Int<u64>::MAX);
    ib::assert_eq(Int::from_str("").is_none(), true);
    ib::assert_eq(Int::from_str("-").is_none(), true);
    ib::assert_eq(Int::from_str("1_0").is_none(), true);
#if IB_HAS_INT128
    static constexpr Str TEXTS[] = {"340282366920938463463374607431768211455",
        "-170141183460469231731687303715884105728", "34028236692093846346337460743176821145",
        "100000000000000000000000000000000000000"};
    for (const auto text : TEXTS)
    {
        ib::assert_eq(string::format("{}", *Int::from_str(text)), text);
    }
    ib::assert_eq(Int::from_str("340282366920938463463374607431768211455")->to<u128>().is_some(), true);
    ib::assert_eq(Int::from_str("340282366920938463463374607431768211456").is_none(), true);
    ib::assert_eq(Int::from_str("-170141183460469231731687303715884105728")->to<i128>().is_some(), true);
    ib::assert_eq(Int::from_str("-170141183460469231731687303715884105729")->to<i128>().is_none(), true);
#endif
}

IB_TEST(messages)
{
    const Str names[] = {"a", "b", "c"};
    ib::assert_eq(serde::unknown_field("x", Slice<const Str>{names, 0}), "unknown field `x`, there are no fields");
    ib::assert_eq(serde::unknown_field("x", Slice<const Str>{names, 1}), "unknown field `x`, expected `a`");
    ib::assert_eq(serde::unknown_field("x", Slice<const Str>{names, 2}), "unknown field `x`, expected `a` or `b`");
    ib::assert_eq(
        serde::unknown_variant("x", Slice<const Str>{names, 3}), "unknown variant `x`, expected one of `a`, `b`, `c`");
    ib::assert_eq(Unexpected::floating(1.0), "floating point `1.0`");
    ib::assert_eq(Unexpected::string("a\"\n"), "string \"a\\\"\\n\"");
}

}  // namespace ib::serde::test
