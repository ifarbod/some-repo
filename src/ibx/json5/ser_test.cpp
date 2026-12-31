// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' tests/ser.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "json5/test_types.hpp"
#include "json5/testdata.hpp"

namespace ib::json5::test
{

auto show(Result<String> res) -> String
{
    return res.is_ok() ? res.unwrap_unchecked() : string::format("{}", *res.as_err());
}

static auto text(const auto& val) -> String
{
    return test::show(json5::to_string(val));
}

static auto text_with(const auto& val, Options options) -> String
{
    return test::show(json5::to_string_with(val, options));
}

template <typename K, typename V, usize N>
static auto map_of(const Tuple<K, V> (&entries)[N]) -> IndexMap<K, V>
{
    auto res = IndexMap<K, V>{};
    for (const auto& entry : entries)
    {
        res.insert(mem::clone(entry.template get<0>()), mem::clone(entry.template get<1>()));
    }
    return res;
}

// https://spec.json5.org/#values
IB_TEST(serialize_null)
{
    ib::assert_eq(text(Unit{}), "null");
    ib::assert_eq(text(Z{}), "null");
}

// https://spec.json5.org/#values
IB_TEST(serialize_bool)
{
    ib::assert_eq(text(true), "true");
    ib::assert_eq(text(false), "false");
    ib::assert_eq(text(Option<bool>{true}), "true");
}

// https://spec.json5.org/#numbers
IB_TEST(serialize_number)
{
    const auto inf = __builtin_bit_cast(f64, u64{0x7FF0'0000'0000'0000});
    const auto nan = __builtin_bit_cast(f64, u64{0x7FF8'0000'0000'0000});
    const auto neg_nan = __builtin_bit_cast(f64, u64{0xFFF8'0000'0000'0000});

    ib::assert_eq(text(u8{123}), "123");
    ib::assert_eq(text(i8{123}), "123");
    ib::assert_eq(text(u16{123}), "123");
    ib::assert_eq(text(i16{123}), "123");
    ib::assert_eq(text(u32{123}), "123");
    ib::assert_eq(text(i32{123}), "123");
    ib::assert_eq(text(u64{123}), "123");
    ib::assert_eq(text(i64{123}), "123");
    ib::assert_eq(text(~u64{0}), "18446744073709551615");
    ib::assert_eq(text(num::Int<i64>::MIN), "-9223372036854775808");
    ib::assert_eq(text(123.456F), "123.456");
    ib::assert_eq(text(-123.456F), "-123.456");
    ib::assert_eq(text(123.456), "123.456");
    ib::assert_eq(text(-123.456), "-123.456");
    ib::assert_eq(text(1.0), "1");
    ib::assert_eq(text(-0.0), "-0");
    ib::assert_eq(text(1e21), "1000000000000000000000");
    ib::assert_eq(text(1.5e-9), "0.0000000015");
    ib::assert_eq(text(inf), "Infinity");
    ib::assert_eq(text(-inf), "-Infinity");
    ib::assert_eq(text(nan), "NaN");
    ib::assert_eq(text(neg_nan), "-NaN");
    ib::assert_eq(text(f32(-inf)), "-Infinity");
#if IB_HAS_INT128
    ib::assert_eq(text(serde::u128{123}), "123");
    ib::assert_eq(text(serde::i128{123}), "123");
    ib::assert_eq(text(~serde::u128{0}), "340282366920938463463374607431768211455");
    ib::assert_eq(text(serde::i128(serde::u128{1} << 127)), "-170141183460469231731687303715884105728");
#endif
}

// https://spec.json5.org/#strings
IB_TEST(serialize_string)
{
    ib::assert_eq(text("foo"), R"("foo")");
    ib::assert_eq(text(R"(double: ")"), R"('double: "')");
    ib::assert_eq(text("single: '"), R"("single: '")");
    ib::assert_eq(text(R"(double: ", single: ')"), R"("double: \", single: '")");
    ib::assert_eq(text("escapes: \\, \n, \r, \xE2\x80\xA8, \xE2\x80\xA9"), R"("escapes: \\, \n, \r, \u2028, \u2029")");
    ib::assert_eq(text("â€ \t\b"), "\"â€ \t\b\"");
    ib::assert_eq(text(U'"'), R"('"')");
    ib::assert_eq(text(U'\''), R"("'")");
    ib::assert_eq(text(U'\n'), R"("\n")");
    ib::assert_eq(text(U'好'), "\"好\"");
}

IB_TEST(serialize_bytes)
{
    ib::assert_eq(text(ByteBuf::from(Str{"\0\1\2", 3})), R"("000102")");
    ib::assert_eq(text(ByteBuf::from("JSON5")), R"("4a534f4e35")");
}

// https://spec.json5.org/#arrays
IB_TEST(serialize_array)
{
    const i32 items[] = {0, 1, 2};
    auto nested = Vec<Vec<i32>>{};
    nested.push(Vec<i32>::from({items, 1}));
    nested.push(Vec<i32>::from({items + 1, 2}));

    ib::assert_eq(text(Vec<i32>{}), "[]");
    ib::assert_eq(text(Array<i32, 0>{}), "[]");
    ib::assert_eq(text(items), "[\n  0,\n  1,\n  2,\n]");
    ib::assert_eq(text(Array{0, 1, 2}), "[\n  0,\n  1,\n  2,\n]");
    ib::assert_eq(text(nested), "[\n  [\n    0,\n  ],\n  [\n    1,\n    2,\n  ],\n]");
    ib::assert_eq(text(Tuple{1, true, Str{"three"}}), "[\n  1,\n  true,\n  \"three\",\n]");
}

// https://spec.json5.org/#objects
IB_TEST(serialize_object)
{
    const auto inf = __builtin_bit_cast(f64, u64{0x7FF0'0000'0000'0000});

    ib::assert_eq(text(IndexMap<Str, i32>{}), "{}");
    ib::assert_eq(
        text(map_of<Str, i32>({{"foo", 0}, {"bar", 1}, {"a b", 3}})), "{\n  foo: 0,\n  bar: 1,\n  \"a b\": 3,\n}");
    ib::assert_eq(text(map_of<bool, Str>({{true, "yes"}, {false, "no"}})), "{\n  true: \"yes\",\n  false: \"no\",\n}");
    ib::assert_eq(text(map_of<char32_t, f64>({{U'τ', 6.283185307179586}, {U'∞', inf}})),
        "{\n  τ: 6.283185307179586,\n  \"∞\": Infinity,\n}");
    ib::assert_eq(
        text(map_of<KeyEnum, char32_t>({{KeyEnum{0}, U'a'}, {KeyEnum{1}, U'b'}})), "{\n  A: \"a\",\n  B: \"b\",\n}");
    ib::assert_eq(
        text(Image{1920, 1080, "16:9"}), "{\n  width: 1920,\n  height: 1080,\n  \"aspect-ratio\": \"16:9\",\n}");
    ib::assert_eq(text(map_of<i32, Str>({{0, "zero"}, {1, "one"}})), "{\n  \"0\": \"zero\",\n  \"1\": \"one\",\n}");

    auto bytes = BTreeMap<ByteBuf, i32>{};
    bytes.insert(ByteBuf::from("JSON5"), 0);
    ib::assert_eq(text(bytes), "{\n  \"4a534f4e35\": 0,\n}");

    const auto invalid = map_of<KeyEnum, char32_t>({{KeyEnum{0}, U'a'}, {KeyEnum{1}, U'b'}, {KeyEnum{2}, U'c'}});
    ib::assert_eq(*json5::to_string(invalid).as_err() == Error::new_(ErrorCode::InvalidKey), true);
}

/// an object with `key` as its only key
template <typename K>
struct Keyed
{
    K key;

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry(key, 0);
    }
};

IB_TEST(serialize_keys)
{
    const auto compact = Options{.indent = 0, .trailing_commas = false};
    const auto key = [&](const auto& val) { return text_with(Keyed{val}, compact); };

    ib::assert_eq(key(Str{""}), R"({"":0})");
    ib::assert_eq(key(Str{"1a"}), R"({"1a":0})");
    ib::assert_eq(key(Str{"a1$_"}), "{a1$_:0}");
    ib::assert_eq(key(Str{"a-b"}), R"({"a-b":0})");
    ib::assert_eq(key(Str{"a\"b"}), R"({'a"b':0})");
    ib::assert_eq(key(1.5), R"({"1.5":0})");
    ib::assert_eq(key(-3), R"({"-3":0})");
    ib::assert_eq(key(Unit{}), "{null:0}");
    ib::assert_eq(key(Y{4}), R"({"4":0})");
    // these are not keys, or have no quotes, because upstream writes an option like a value
    ib::assert_eq(key(Option<Str>{"a"}), R"({"a":0})");
    ib::assert_eq(key(Option<i32>{1}), "{1:0}");
    ib::assert_eq(key(Option<i32>{}), "invalid key");
    ib::assert_eq(key(Tuple{1, 2}), "invalid key");
    ib::assert_eq(key(W{}), "invalid key");
    ib::assert_eq(key(E{1}), "invalid key");
    ib::assert_eq(key(E{0}), "invalid key");
    ib::assert_eq(key(E{3}), "{Z:0}");
}

IB_TEST(serialize_option)
{
    ib::assert_eq(text(Option<i32>{}), "null");
    ib::assert_eq(text(Option<i32>{42}), "42");
}

// Examples from https://serde.rs/json.html
IB_TEST(serialize_structs_and_enums)
{
    ib::assert_eq(text(W{}), "{\n  a: 0,\n  b: 0,\n}");
    ib::assert_eq(text(X{}), "[\n  0,\n  0,\n]");
    ib::assert_eq(text(Y{}), "0");
    ib::assert_eq(text(Z{}), "null");
    ib::assert_eq(text(E{0}), "{\n  W: {\n    a: 0,\n    b: 0,\n  },\n}");
    ib::assert_eq(text(E{1}), "{\n  X: [\n    0,\n    0,\n  ],\n}");
    ib::assert_eq(text(E{2}), "{\n  Y: 0,\n}");
    ib::assert_eq(text(E{3}), "\"Z\"");
}

// https://serde.rs/enum-representations.html
struct SerMessage
{
    enum class Repr : u8
    {
        External,
        Internal,
        Adjacent,
        Untagged,
    };

    Repr repr;
    bool is_request;

public:
    void write_fields(auto& obj) const
    {
        obj.serialize_entry("id", "0");
        is_request ? obj.serialize_entry("method", "post") : obj.serialize_entry("result", Unit{});
    }

    struct Fields
    {
        const SerMessage& message;

        void serialize(auto& ser) const
        {
            auto obj = ser.serialize_obj();
            message.write_fields(obj);
        }
    };

    void serialize(auto& ser) const
    {
        const auto name = Str{is_request ? "req" : "res"};
        if (repr == Repr::External)
        {
            auto obj = ser.serialize_struct_variant(name);
            return this->write_fields(obj);
        }
        auto obj = ser.serialize_obj();
        if (repr != Repr::Untagged)
        {
            obj.serialize_entry("type", name);
        }
        if (repr == Repr::Adjacent)
        {
            return obj.serialize_entry("value", Fields{*this});
        }
        this->write_fields(obj);
    }
};

IB_TEST(serialize_enum_representations)
{
    using Repr = SerMessage::Repr;
    ib::assert_eq(
        text(SerMessage{Repr::External, true}), "{\n  req: {\n    id: \"0\",\n    method: \"post\",\n  },\n}");
    ib::assert_eq(text(SerMessage{Repr::External, false}), "{\n  res: {\n    id: \"0\",\n    result: null,\n  },\n}");
    ib::assert_eq(text(SerMessage{Repr::Internal, true}), "{\n  type: \"req\",\n  id: \"0\",\n  method: \"post\",\n}");
    ib::assert_eq(text(SerMessage{Repr::Internal, false}), "{\n  type: \"res\",\n  id: \"0\",\n  result: null,\n}");
    ib::assert_eq(text(SerMessage{Repr::Adjacent, true}),
        "{\n  type: \"req\",\n  value: {\n    id: \"0\",\n    method: \"post\",\n  },\n}");
    ib::assert_eq(text(SerMessage{Repr::Adjacent, false}),
        "{\n  type: \"res\",\n  value: {\n    id: \"0\",\n    result: null,\n  },\n}");
    ib::assert_eq(text(SerMessage{Repr::Untagged, true}), "{\n  id: \"0\",\n  method: \"post\",\n}");
    ib::assert_eq(text(SerMessage{Repr::Untagged, false}), "{\n  id: \"0\",\n  result: null,\n}");
}

// MARK: the options, which upstream does not have

struct Sample
{
    Vec<i32> list{};
    BTreeMap<String, String> texts{};
    BTreeMap<i32, Vec<E>> nested{};
    f64 ratio = 0;
    Option<bool> none{};

public:
    static auto create() -> Sample
    {
        auto res = Sample{};
        res.ratio = 0.5;
        res.list.push(1);
        res.list.push(-2);
        for (const auto s :
            ib::Array{"", "a", "it's", "say \"hi\"", "'\"", "\\ \n \r \t", "\xE2\x80\xA8|\xE2\x80\xA9", "你好"})
        {
            res.texts.insert(String::from(s), String::from(s));
        }
        for (auto i = usize{0}; i < 4; ++i)
        {
            auto items = Vec<E>{};
            for (auto k = usize{0}; k < i; ++k)
            {
                items.push(E{k, i32(i), 7});
            }
            res.nested.insert(i32(i) - 1, mem::move(items));
        }
        return res;
    }

    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("list", list);
        obj.serialize_entry("texts", texts);
        obj.serialize_entry("nested", nested);
        obj.serialize_entry("a ratio", ratio);
        obj.serialize_entry("none", none);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Sample>
    {
        auto res = Sample{};
        _TRY(serde::deserialize_struct(des, serde::StructInfo{"Sample"}, serde::field("list", res.list),
            serde::field("texts", res.texts), serde::field("nested", res.nested), serde::field("a ratio", res.ratio),
            serde::field("none", res.none)));
        return res;
    }
};

using KeyStyle = Options::KeyStyle;
using QuoteStyle = Options::QuoteStyle;

IB_TEST(options_indent)
{
    const auto val = E{0, 1, 2};
    ib::assert_eq(text_with(val, Options{}), text(val));
    ib::assert_eq(text_with(val, {.indent = 4}), "{\n    W: {\n        a: 1,\n        b: 2,\n    },\n}");
    ib::assert_eq(text_with(val, {.indent = 0}), "{W:{a:1,b:2,},}");
    ib::assert_eq(text_with(val, {.indent = 0, .trailing_commas = false}), "{W:{a:1,b:2}}");
    ib::assert_eq(text_with(val, {.trailing_commas = false}), "{\n  W: {\n    a: 1,\n    b: 2\n  }\n}");
    // more spaces than are written at once
    const auto wide = text_with(val, {.indent = 50});
    ib::assert_eq(wide.as_str().split_once("a: 1").unwrap().get<0>().len(), 2U + 50 + 4 + 1 + 100);
    ib::assert_eq(text_with(Vec<i32>{}, {.indent = 0}), "[]");
    ib::assert_eq(text_with(E{3}, {.indent = 0}), "\"Z\"");
}

IB_TEST(options_key_style)
{
    const auto compact = Options{.indent = 0, .trailing_commas = false, .key_style = KeyStyle::AlwaysQuote};
    const auto key = [&](const auto& val) { return text_with(Keyed{val}, compact); };
    ib::assert_eq(key(Str{"a"}), R"({"a":0})");
    ib::assert_eq(key(Str{"a b"}), R"({"a b":0})");
    ib::assert_eq(key(1), R"({"1":0})");
    ib::assert_eq(key(true), R"({"true":0})");
    ib::assert_eq(key(U'x'), R"({"x":0})");
    ib::assert_eq(key(Unit{}), R"({"null":0})");
    ib::assert_eq(key(Option<i32>{1}), R"({"1":0})");
    ib::assert_eq(key(E{3}), R"({"Z":0})");
    ib::assert_eq(text_with(E{2, 5}, compact), R"({"Y":5})");
}

IB_TEST(options_quote_style)
{
    const auto quotes = [](Str s, QuoteStyle style) { return text_with(s, {.quote_style = style}); };
    ib::assert_eq(quotes("a", QuoteStyle::Auto), R"("a")");
    ib::assert_eq(quotes("a", QuoteStyle::AlwaysDouble), R"("a")");
    ib::assert_eq(quotes("a", QuoteStyle::AlwaysSingle), "'a'");
    ib::assert_eq(quotes("'\"\n", QuoteStyle::AlwaysDouble), R"("'\"\n")");
    ib::assert_eq(quotes("'\"\n", QuoteStyle::AlwaysSingle), R"('\'"\n')");
    ib::assert_eq(quotes("\"", QuoteStyle::AlwaysDouble), R"("\"")");

    const auto single = Options{.indent = 0, .quote_style = QuoteStyle::AlwaysSingle};
    ib::assert_eq(text_with(U'\'', single), R"('\'')");
    ib::assert_eq(text_with(Keyed{1}, single), "{'1':0,}");
    ib::assert_eq(text_with(ByteBuf::from("a"), single), "'61'");
}

IB_TEST(options_json)
{
    // another parser reads it, with the same result
    const auto json = text_with(E{0, 1, 2}, Options::json());
    auto des = serde::json::Deserializer::from_str(json.as_str());
    ib::assert_eq(text(des.deserialize_any<E>().unwrap()), text(E{0, 1, 2}));
    ib::assert_eq(text_with(E{0, 1, 2}, Options::json()), "{\n  \"W\": {\n    \"a\": 1,\n    \"b\": 2\n  }\n}");
}

IB_TEST(options_round_trip)
{
    const auto val = Sample::create();
    const auto expected = text(val);
    for (const auto indent : ib::Array{0U, 1U, 2U, 4U, 33U})
    {
        for (const auto commas : ib::Array{false, true})
        {
            for (const auto keys : ib::Array{KeyStyle::Auto, KeyStyle::AlwaysQuote})
            {
                for (const auto quotes :
                    ib::Array{QuoteStyle::Auto, QuoteStyle::AlwaysDouble, QuoteStyle::AlwaysSingle})
                {
                    const auto res = text_with(val, {indent, commas, keys, quotes});
                    const auto read = json5::from_str<Sample>(res.as_str());
                    ib::assert_(read.is_ok(), "it is not JSON5: {}", res);
                    ib::assert_eq(text(*read.as_ok()), expected);
                    ib::assert_eq(res.contains('\n'), indent != 0);
                }
            }
        }
    }
}

struct Failing
{
    auto write_str(Str) -> io::Result<> { return {io::Error::WriteZero}; }
};

IB_TEST(to_writer)
{
    auto buf = String{};
    ib::assert_eq(json5::to_writer(buf, 1).is_ok(), true);
    ib::assert_eq(json5::to_writer_with(buf, E{2, 3}, {.indent = 0}).is_ok(), true);
    ib::assert_eq(buf, "1{Y:3,}");
    // nothing is written if there is an error
    ib::assert_eq(*json5::to_writer(buf, Keyed{Option<i32>{}}).as_err()->code() == ErrorCode::InvalidKey, true);
    ib::assert_eq(buf, "1{Y:3,}");

    auto failing = Failing{};
    ib::assert_eq(json5::to_writer(failing, 1).as_err()->code().is_none(), true);
}

struct Unwritable
{
    void serialize(auto& ser) const { ser.serialize_error("it has no value"); }
};

IB_TEST(serialize_custom_error)
{
    ib::assert_eq(text(Tuple{1, Unwritable{}, Option<i32>{}}), "it has no value");
}

}  // namespace ib::json5::test
