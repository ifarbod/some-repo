// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' tests/de.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "json5/test_types.hpp"
#include "json5/testdata.hpp"

namespace ib::json5::test
{

using enum ErrorCode;

static auto err(ErrorCode code) -> Error
{
    return Error::new_(code);
}

static auto err_at(u32 line, u32 column, ErrorCode code) -> Error
{
    return Error::new_at({line, column}, code);
}

static auto custom_err_at(u32 line, u32 column, Str msg) -> Error
{
    return Error::custom_at({line, column}, String::from(msg));
}

template <typename T>
static auto parse(Str text) -> T
{
    return json5::from_str<T>(text).unwrap();
}

static auto is_negative(f64 val) -> bool
{
    return __builtin_bit_cast(u64, val) >> 63 != 0;
}

// https://262.ecma-international.org/5.1/#sec-7.8.1
IB_TEST(parse_null)
{
    ib::assert_eq(json5::from_str<Unit>("null").is_ok(), true);
    ib::assert_eq(json5::from_str<Z>("null").is_ok(), true);
    check_err<Unit>("false", err_at(0, 0, ExpectedNull));
    check_err<Unit>("nil", err_at(0, 1, ExpectedNull));
    check_err<Unit>("0", err_at(0, 0, ExpectedNull));
    check_err<Unit>("n", err(EofParsingNull));
}

struct Newtype
{
    IB_JSON5_NEWTYPE(Newtype, bool)
};

// https://262.ecma-international.org/5.1/#sec-7.8.2
IB_TEST(parse_bool)
{
    ib::assert_eq(parse<bool>("true"), true);
    ib::assert_eq(parse<bool>("false"), false);
    ib::assert_eq(parse<Newtype>("true").val, true);
    check_err<bool>("null", err_at(0, 0, ExpectedBool));
    check_err<bool>("yes", err_at(0, 0, ExpectedBool));
    check_err<bool>("0", err_at(0, 0, ExpectedBool));
    check_err<bool>("t", err(EofParsingBool));
}

// https://spec.json5.org/#numbers
IB_TEST(parse_number)
{
    constexpr auto F64_MAX = 0x1.FFFFFFFFFFFFFp1023;
    constexpr auto F64_MAX_TEXT = Str{
        "17976931348623157081452742373170435679807056752584499659891747680315726078002853876058955863276687817154045895"
        "35143824642343213268894641827684675467035375169860499105765512820762454900903893289440758685084551339423045832"
        "36903222948165808559332123348274797826204144723168738177180919299881250404026184124858368"};

    ib::assert_eq(parse<i32>("0"), 0);
    ib::assert_eq(parse<f64>("-0.") == 0.0 && is_negative(parse<f64>("-0.")), true);
    ib::assert_eq(parse<i8>("123"), i8{123});
    ib::assert_eq(parse<u8>("123"), u8{123});
    ib::assert_eq(parse<i16>("123"), i16{123});
    ib::assert_eq(parse<u16>("123"), u16{123});
    ib::assert_eq(parse<i32>("123"), 123);
    ib::assert_eq(parse<u32>("123"), 123U);
    ib::assert_eq(parse<i64>("123"), i64{123});
    ib::assert_eq(parse<u64>("123"), u64{123});
    ib::assert_eq(parse<i32>("-123"), -123);
    ib::assert_eq(parse<f32>("123.456"), 123.456F);
    ib::assert_eq(parse<f64>("123.456"), 123.456);
    ib::assert_eq(parse<f64>("123.0"), 123.0);
    ib::assert_eq(parse<f64>("123."), 123.0);
    ib::assert_eq(parse<f64>(".456"), 0.456);
    ib::assert_eq(parse<f64>("0.456"), 0.456);
    ib::assert_eq(parse<f64>("123e-456"), 0.0);
    ib::assert_eq(parse<f64>("123E-456"), 0.0);
    ib::assert_eq(parse<u64>("18446744073709551615"), ~u64{0});
    ib::assert_eq(parse<f64>("Infinity") > F64_MAX, true);
    ib::assert_eq(parse<f64>("-Infinity") < -F64_MAX, true);
    ib::assert_eq(__builtin_isnan(parse<f64>("NaN")) && !is_negative(parse<f64>("NaN")), true);
    ib::assert_eq(__builtin_isnan(parse<f64>("-NaN")) && is_negative(parse<f64>("-NaN")), true);
    ib::assert_eq(parse<i32>("0xdecaf"), 0xdecaf);
    ib::assert_eq(parse<i32>("-0xC0FFEE"), -0xC0FFEE);
    ib::assert_eq(parse<i64>("0x7FFFFFFFFFFFFFFF"), num::Int<i64>::MAX);
    ib::assert_eq(parse<i64>("-0x8000000000000000"), num::Int<i64>::MIN);
    ib::assert_eq(parse<i32>("0x0"), 0);
    ib::assert_eq(parse<f64>("18446744073709552000"), 18446744073709552000.0);
    ib::assert_eq(parse<f64>(F64_MAX_TEXT), F64_MAX);
    ib::assert_eq(parse<f64>(string::format("-{}", F64_MAX_TEXT).as_str()), -F64_MAX);

    check_err<u32>("0x", err(EofParsingNumber));
    check_err<u32>("0x!", err_at(0, 2, ExpectedNumber));
    check_err<f64>("inf", err_at(0, 0, ExpectedNumber));
    // u64::MAX + 1
    check_err<u64>("0x10000000000000000",
        custom_err_at(0, 0, "invalid type: integer `18446744073709551616` as u128, expected u64"));
    check_err<u32>("007", err_at(0, 0, LeadingZero));
    check_err<u64>("18446744073709551616",
        custom_err_at(0, 0, "invalid type: integer `18446744073709551616` as u128, expected u64"));
    // i64::MAX + 1
    check_err<i64>(
        "0x8000000000000000", custom_err_at(0, 0, "invalid value: integer `9223372036854775808`, expected i64"));
    // i64::MIN - 1
    check_err<i64>("-0x8000000000000001",
        custom_err_at(0, 0, "invalid type: integer `-9223372036854775809` as i128, expected i64"));

    for (const auto text : ib::Array{"-0", "-0.0", "-.0", "-0x0"})
    {
        ib::assert_eq(is_negative(parse<f64>(text)), true);
    }
}

#if IB_HAS_INT128
IB_TEST(parse_wide_number)
{
    using serde::i128;
    using serde::u128;
    constexpr auto U128_MAX = ~u128{0};
    constexpr auto I128_MIN = i128(u128{1} << 127);

    ib::assert_eq(parse<i128>("123") == 123, true);
    ib::assert_eq(parse<u128>("123") == 123, true);
    ib::assert_eq(parse<u128>("340282366920938463463374607431768211455") == U128_MAX, true);
    ib::assert_eq(parse<i128>("-170141183460469231731687303715884105728") == I128_MIN, true);
    ib::assert_eq(parse<u128>("0xffffffffffffffffffffffffffffffff") == U128_MAX, true);
    ib::assert_eq(parse<i128>("-0x80000000000000000000000000000000") == I128_MIN, true);

    // u128::MAX + 1
    check_err<u128>("340282366920938463463374607431768211456",
        custom_err_at(0, 0, "invalid type: floating point `340282366920938500000000000000000000000.0`, expected u128"));
    // i128::MIN - 1
    check_err<i128>("-170141183460469231731687303715884105729",
        custom_err_at(
            0, 0, "invalid type: floating point `-170141183460469230000000000000000000000.0`, expected i128"));
    check_err<i128>("0xffffffffffffffffffffffffffffffff", custom_err_at(0, 0, "invalid value: u128, expected i128"));
    check_err<u128>("-0x80000000000000000000000000000000", custom_err_at(0, 0, "invalid value: i128, expected u128"));
}
#endif

IB_TEST(parse_wide_number_to_float)
{
    // u128::MAX + 1 and i128::MIN - 1
    check_err<u64>("0x100000000000000000000000000000000", err_at(0, 34, OverflowParsingNumber));
    check_err<i64>(
        "-0x80000000000000000000000000000001", custom_err_at(0, 0, "number too large to fit in target type"));

    // rounded once, to the nearest one
    ib::assert_eq(parse<f64>("0xffffffffffffffffffffffffffffffff"), 0x1p128);
    ib::assert_eq(parse<f64>("0x20000000000001000000000000000"), 0x1p113);
    ib::assert_eq(parse<f64>("0x20000000000001000000000000001"), 0x1.0000000000001p113);
    ib::assert_eq(parse<f64>("-0x20000000000003000000000000000"), -0x1.0000000000002p113);
    ib::assert_eq(parse<f32>("0x10000010000000000000000000"), 0x1p100F);
    ib::assert_eq(parse<f32>("0x10000010000000000000000001"), 0x1.000002p100F);
    ib::assert_eq(parse<f32>("0x1000001000000001"), 0x1.000002p60F);
    ib::assert_eq(parse<f32>("0x1000001000000000"), 0x1p60F);
    ib::assert_eq(parse<f32>("0x1000003000000000"), 0x1.000004p60F);
    ib::assert_eq(parse<f64>("0xffffffffffffffff"), 0x1p64);
    ib::assert_eq(parse<f64>("0x1"), 1.0);
}

IB_TEST(parse_invalid_number)
{
    constexpr auto INVALID = Str{"invalid float literal"};
    check_err<f64>(".", custom_err_at(0, 0, INVALID));
    check_err<f64>(" +.", custom_err_at(0, 1, INVALID));
    check_err<f64>("1e", custom_err_at(0, 0, INVALID));
    check_err<i32>("1+2", custom_err_at(0, 0, INVALID));
    check_err<f64>("1.2.3", custom_err_at(0, 0, INVALID));
    check_err<f64>("", err(EofParsingNumber));
    check_err<f64>("-", err(EofParsingNumber));
    check_err<f64>("+-1", err_at(0, 1, ExpectedNumber));
    check_err<i32>("1.5", custom_err_at(0, 0, "invalid type: floating point `1.5`, expected i32"));
    check_err<u8>("-1", custom_err_at(0, 0, "invalid value: integer `-1`, expected u8"));
    check_err<i8>("-0", custom_err_at(0, 0, "invalid type: floating point `-0.0`, expected i8"));
    ib::assert_eq(parse<i32>("+5"), 5);
    ib::assert_eq(parse<f64>("1.e2"), 100.0);
}

// https://spec.json5.org/#strings
IB_TEST(parse_string)
{
    ib::assert_eq(parse<Str>(R"("can borrow")"), "can borrow");
    ib::assert_eq(parse<Str>(R"('"quotes"')"), "\"quotes\"");
    ib::assert_eq(parse<Str>(R"("'quotes'")"), "'quotes'");
    ib::assert_eq(parse<Str>("'你好!'"), "你好!");
    ib::assert_eq(parse<Str>("'\xE2\x80\xA8\xE2\x80\xA9'"), "\xE2\x80\xA8\xE2\x80\xA9");
    ib::assert_eq(parse<char32_t>("'a'") == U'a', true);
    ib::assert_eq(parse<char32_t>("'好'") == U'好', true);
    ib::assert_eq(parse<String>(R"("two\nlines")"), "two\nlines");
    ib::assert_eq(parse<String>("'one \\\nline'"), "one line");
    ib::assert_eq(parse<String>("'one \\\r\nline'"), "one line");
    ib::assert_eq(parse<String>(R"("zero: '\0'")") == Str{"zero: '\0'", 9}, true);
    ib::assert_eq(parse<String>(R"('\u4f60\u597d\x21')"), "你好!");
    // Example 2 from https://spec.json5.org/#escapes, UTF-16 surrogate pair.
    ib::assert_eq(parse<String>(R"('\uD83C\uDFBC')"), "🎼");
    ib::assert_eq(parse<String>(R"("\uD83D\uDE00")"), "😀");

    check_err<char32_t>("'ab'", custom_err_at(0, 0, "invalid value: string \"ab\", expected a character"));
    check_err<char32_t>(R"('é\0\b\u0301\u2028')",
        custom_err_at(0, 0, R"(invalid value: string "é\0\u{8}\u{301}\u{2028}", expected a character)"));
    check_err<String>("'one\ntwo'", err_at(0, 4, LineTerminatorInString));
    check_err<String>(R"('\01')", err_at(0, 1, InvalidEscapeSequence));
    check_err<String>(R"('\42')", err_at(0, 1, InvalidEscapeSequence));
    check_err<String>(R"('\ubar')", err_at(0, 1, InvalidEscapeSequence));
    check_err<String>(R"('\9')", err_at(0, 1, InvalidEscapeSequence));
    check_err<String>("false", err_at(0, 0, ExpectedString));
    check_err<String>("'...", err(EofParsingString));
    check_err<Str>(
        R"("two\nlines")", custom_err_at(0, 0, R"(invalid type: string "two\nlines", expected a borrowed string)"));

    // UTF-16 surrogate pair error cases
    // High surrogate without low surrogate
    check_err<String>(R"("\uD83D")", err_at(0, 7, InvalidEscapeSequence));
    // High surrogate followed by non-escape character
    check_err<String>(R"("\uD83Dx")", err_at(0, 7, InvalidEscapeSequence));
    // High surrogate followed by invalid escape sequence
    check_err<String>(R"("\uD83D\x41")", err_at(0, 8, InvalidEscapeSequence));
    // High surrogate followed by non-unicode escape
    check_err<String>(R"("\uD83D\n")", err_at(0, 8, InvalidEscapeSequence));
    // High surrogate followed by invalid low surrogate (out of range)
    check_err<String>(R"("\uD83D\uD800")", custom_err_at(0, 1, "unpaired surrogate found: d83d"));
    // High surrogate followed by value outside surrogate range
    check_err<String>(R"("\uD83D\u0041")", custom_err_at(0, 1, "unpaired surrogate found: d83d"));
    // Low surrogate appearing alone (not after high surrogate)
    check_err<String>(R"("\uDE00")", err_at(0, 7, InvalidEscapeSequence));
    // Multiple high surrogates without low surrogates
    check_err<String>(R"("\uD83D\uD83D")", custom_err_at(0, 1, "unpaired surrogate found: d83d"));
}

IB_TEST(parse_escapes)
{
    ib::assert_eq(parse<String>(R"('\b\t\v\f\r\'\"\\\a\/')"), "\b\t\v\f\r'\"\\a/");
    // any other char stands for itself, and U+2028 continues the line
    ib::assert_eq(parse<String>("'\\é\\\xE2\x80\xA8|'"), "é|");
    check_err<String>("'\\", err(EofParsingEscapeSequence));
    check_err<String>("'\\x4", err(EofParsingEscapeSequence));
    check_err<String>("'\\uD83C\\u", err(EofParsingEscapeSequence));
}

struct TupleStruct
{
    IB_JSON5_NEWTYPE(TupleStruct, Tuple<char32_t, i32, bool>)
};

// https://spec.json5.org/#arrays
IB_TEST(parse_array)
{
    ib::assert_eq(parse<Vec<Unit>>("[]").len(), 0U);
    ib::assert_eq(parse<Vec<Unit>>("[null]").len(), 1U);
    check_ok<Vec<i32>>("[1, 2, 3]", "[1, 2, 3]");
    check_ok<Tuple<char32_t, i32, Str>>("['a', 4, 'three']", R"(["a", 4, "three"])");
    check_ok<TupleStruct>("['b', 5, false]", R"(["b", 5, false])");
    check_ok<Vec<Vec<i32>>>("[[1, 2], [3, 4]]", "[[1, 2], [3, 4]]");
    check_ok<Vec<char32_t>>(R"(
            [
                'a',
                'b',
                'c', // Trailing comma!
            ]
            )",
        R"(["a", "b", "c"])");

    check_err<Vec<i32>>("null", err_at(0, 0, ExpectedOpeningBracket));
    check_err<Tuple<i32, i32>>("[1, 2, 3]", err_at(0, 7, ExpectedClosingBracket));
    check_err<Vec<i32>>("[1, 2", err_at(0, 0, EofParsingArray));
    check_err<Vec<i32>>("[1 2]", err_at(0, 3, ExpectedComma));
    check_err<Vec<i32>>("[ , ]", err_at(0, 2, ExpectedNumber));
}

IB_TEST(parse_fixed_array)
{
    check_ok<Array<i32, 2>>("[1, 2,]", "[1, 2]");
    check_err<Array<i32, 2>>("[1, 2, 3]", err_at(0, 7, ExpectedClosingBracket));
    check_err<Array<i32, 2>>(" [1]", custom_err_at(0, 1, "invalid length 1, expected an array of length 2"));
    check_err<Tuple<i32, i32>>(" [1]", custom_err_at(0, 1, "invalid length 1, expected a tuple of size 2"));
    // the input ends after the elements, upstream does not know where the array was then
    check_err<Tuple<i32, i32>>("[1, 2", err(EofParsingArray));
    check_err<Vec<Tuple<i32, i32>>>(" [[1, 2", err_at(0, 1, EofParsingArray));
}

struct Person
{
    String name{};
    u32 age = 0;
    IB_JSON5_FIELDS(Person, name, "name", age, "age")
};

struct Example
{
    Image image{};

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Example>
    {
        auto res = Example{};
        _TRY(serde::deserialize_struct(des, serde::StructInfo{"Example"}, serde::field("image", res.image)));
        return res;
    }

    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("image", image);
    }
};

struct OptionKey
{
    IB_JSON5_NEWTYPE(OptionKey, Option<char32_t>)

    auto operator<=>(const OptionKey& other) const -> i32 { return i32(*val) - i32(*other.val); }
    auto operator==(const OptionKey& other) const -> bool { return val == other.val; }
};

// https://spec.json5.org/#objects
IB_TEST(parse_object)
{
    check_ok<BTreeMap<Str, usize>>(R"(
            // An empty object
            {}
            )",
        "{}");
    check_ok<IndexMap<Str, usize>>(R"(
            // An object with two properties
            // and a trailing comma
            {
                width: 1920,
                height: 1080,
            }
            )",
        R"({"width": 1920, "height": 1080})");
    check_ok<Example>(R"(
            // Objects can be nested
            {
                image: {
                    width: 1920,
                    height: 1080,
                    'aspect-ratio': '16:9',
                }
            }
            )",
        R"({"image": {"width": 1920, "height": 1080, "aspect-ratio": "16:9"}})");
    check_ok<Vec<Person>>(R"(
            // An array of objects
            [
                { name: 'Joe', age: 27 },
                { name: 'Jane', age: 32 },
            ]
            )",
        R"([{"name": "Joe", "age": 27}, {"name": "Jane", "age": 32}])");
    check_ok<IndexMap<Str, i32>>("{ _123 : 42 }", R"({"_123": 42})");
    check_ok<IndexMap<String, i32>>(R"({ \u4f60\u597d: 42 })", R"({"你好": 42})");
    check_ok<BTreeMap<i32, Str>>("{ '0': 'zero', '1': 'one' }", R"({"0": "zero", "1": "one"})");
    ib::assert_eq(*parse<BTreeMap<bool, Str>>("{ true: 'yes', false: 'no' }").get(true), "yes");
    ib::assert_eq(*parse<BTreeMap<OptionKey, i32>>("{ a: 0, b: 1 }").get(OptionKey{Option<char32_t>{U'b'}}), 1);
    ib::assert_eq(*parse<BTreeMap<KeyEnum, i32>>("{ A: 0, B: 1 }").get(KeyEnum{1}), 1);

    check_err<BTreeMap<String, u32>>(R"({ foo\nbar: 42 })", err_at(0, 6, InvalidEscapeSequence));
    check_err<BTreeMap<String, u32>>(R"({ \u4f60\u597d\u0021: 42 })", err_at(0, 14, ExpectedIdentifier));
    check_err<BTreeMap<String, u32>>("{ 123: 42 }", err_at(0, 2, ExpectedIdentifier));
    check_err<Person>("{ name 'Joe', age 27 }", err_at(0, 7, ExpectedColon));
    check_err<Person>("{ name: 'Joe' age: 27 }", err_at(0, 14, ExpectedComma));
    check_err<Person>("{ name: 'Joe', age: 27", err_at(0, 0, EofParsingObject));
    check_err<Person>("[ name: 'Joe', age: 27 ]", err_at(0, 0, ExpectedOpeningBrace));
    check_err<BTreeMap<KeyEnum, i32>>(
        "{ A: 0, B: 1, C: 2 }", custom_err_at(0, 14, "invalid type: unit variant, expected newtype variant"));
    check_err<BTreeMap<KeyEnum, i32>>("{ A: 0, B: 1, { C: null }: 2 }", err_at(0, 14, ExpectedIdentifier));
    check_err<BTreeMap<KeyEnum, i32>>(
        "{ A: 0, B: 1, D: 2 }", custom_err_at(0, 14, "unknown variant `D`, expected one of `A`, `B`, `C`"));
}

struct Strict
{
    i32 a = 0;

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Strict>
    {
        auto res = Strict{};
        _TRY(serde::deserialize_struct(des, serde::StructInfo{"Strict", true}, serde::field("a", res.a)));
        return res;
    }
};

IB_TEST(parse_fields)
{
    // the other fields are skipped, but they have to be JSON5
    check_ok<Person>("{ x: [1, { y: [] , 'z': +.5 }, null], name: 'a', age: 1 }", R"({"name": "a", "age": 1})");
    check_err<Person>("{ x: [1, { y: [ }] }", err_at(0, 16, ExpectedValue));
    check_err<Person>("{ x: [1, { y: [2", err_at(0, 14, EofParsingArray));
    check_err<Person>("{ x: [1, { y", err_at(0, 9, EofParsingIdentifier));

    check_err<Person>(" { name: 'a' }", custom_err_at(0, 1, "missing field `age`"));
    check_err<Person>(" { name: 'a', name: 'b' }", custom_err_at(0, 1, "duplicate field `name`"));
    check_err<Strict>(" { a: 1, b: 2 }", custom_err_at(0, 9, "unknown field `b`, expected `a`"));
}

IB_TEST(parse_keys)
{
    // the positions are the ones in the key
    check_err<BTreeMap<u8, i32>>(
        "\n{ '1': 1, '256': 2 }", custom_err_at(0, 0, "invalid value: integer `256`, expected u8"));
    check_err<BTreeMap<bool, i32>>("\n{ yes: 1 }", err_at(0, 0, ExpectedBool));
    // the ones without a position get the one of the object
    check_err<BTreeMap<bool, i32>>("\n{ t: 1 }", err_at(1, 0, EofParsingBool));
    check_err<BTreeMap<char32_t, i32>>(
        "{ ab: 1 }", custom_err_at(0, 2, "invalid value: string \"ab\", expected a character"));
    check_err<BTreeMap<Str, i32>>(
        R"({ \u0061: 1 })", custom_err_at(0, 2, "invalid type: string \"a\", expected a borrowed string"));
    check_err<IndexMap<String, i32>>("{ a", err_at(0, 0, EofParsingIdentifier));
    check_err<BTreeMap<KeyEnum, i32>>("{ ", err_at(0, 0, EofParsingObject));
    check_err<BTreeMap<KeyEnum, i32>>("{ A", err_at(0, 2, EofParsingIdentifier));
}

IB_TEST(deserialize_option)
{
    ib::assert_eq(parse<Option<bool>>("null").is_none(), true);
    ib::assert_eq(*parse<Option<bool>>("true"), true);
    check_err<Option<bool>>("", err(EofParsingValue));
    check_err<Option<bool>>("n", err(EofParsingNull));
    check_err<Option<bool>>(" t", err_at(0, 1, EofParsingBool));
}

// Examples from https://serde.rs/json.html
IB_TEST(deserialize_structs_and_enums)
{
    check_ok<W>("{ a: 0, b: 0 }", R"({"a": 0, "b": 0})");
    check_ok<X>("[0, 0]", "[0, 0]");
    check_ok<Y>("0", "0");
    check_ok<Z>("null", "null");
    check_ok<E>("{ W: { a: 0, b: 0 } }", R"({"W": {"a": 0, "b": 0}})");
    check_ok<E>("{ X: [0, 0] }", R"({"X": [0, 0]})");
    check_ok<E>("{ Y: 0 }", R"({"Y": 0})");
    check_ok<E>("'Z'", R"("Z")");
    check_ok<E>("{ Z: null, }", R"("Z")");

    check_err<E>("'A'", custom_err_at(0, 0, "unknown variant `A`, expected one of `W`, `X`, `Y`, `Z`"));
    check_err<E>("'W'", custom_err_at(0, 0, "invalid type: unit variant, expected struct variant"));
    check_err<E>("{ W: 0 }", err_at(0, 5, ExpectedOpeningBrace));
    check_err<E>("0", err_at(0, 0, ExpectedStringOrObject));
    check_err<E>("'Z", err_at(0, 0, EofParsingString));
    check_err<E>("{ A: 0 }", custom_err_at(0, 2, "unknown variant `A`, expected one of `W`, `X`, `Y`, `Z`"));
    check_err<E>("{ X: [0] }", custom_err_at(0, 5, "invalid length 1, expected tuple variant E::X with 2 elements"));
    check_err<E>("{ X: [0, 1", err_at(0, 0, EofParsingArray));
    check_err<E>("{ Y: 0, Z: null }", err_at(0, 8, ExpectedClosingBrace));
    check_err<E>("{ Y: 0", err(EofParsingObject));
}

IB_TEST(comments)
{
    ib::assert_eq(json5::from_str<Unit>(R"(
            // Single line comment
            /* Multi
               line
               comment */
            null
            )")
                      .is_ok(),
        true);
    check_err<Unit>("null /*", err(EofParsingComment));
    check_err<Unit>("null /* *", err(EofParsingComment));
    check_err<Unit>("null /", err(EofParsingComment));
    check_err<Unit>("null /x", err_at(0, 6, ExpectedComment));
    ib::assert_eq(json5::from_str<Unit>("/***/null//").is_ok(), true);
    // U+2028 ends a comment, and so do NBSP and a BOM not
    ib::assert_eq(json5::from_str<Unit>("// \xC2\xA0\xEF\xBB\xBF \xE2\x80\xA8null").is_ok(), true);
}

IB_TEST(bytes)
{
    ib::assert_eq(parse<ByteBuf>("'4a534f4e35'").as_str(), "JSON5");
    ib::assert_eq(parse<ByteBuf>("'4A534F4E35'").as_str(), "JSON5");
    ib::assert_eq(*parse<BTreeMap<ByteBuf, bool>>("{ '4a534f4e35': true }").get(ByteBuf::from("JSON5")), true);
    ib::assert_eq(*parse<BTreeMap<ByteBuf, bool>>("{ '4A534F4E35': true }").get(ByteBuf::from("JSON5")), true);

    check_err<ByteBuf>("'4a534f4e3'", err_at(0, 0, InvalidBytes));
    check_err<BTreeMap<ByteBuf, bool>>("{ '4a534f4e3g': true }", err_at(0, 2, InvalidBytes));
}

IB_TEST(trailing_characters)
{
    check_err<bool>("true false", err_at(0, 5, TrailingCharacters));
}

IB_TEST(positions)
{
    // \r\n is one line break, and the columns count chars
    check_err<Vec<i32>>("[1,\r\n2,\r3,\xE2\x80\xA8 /* 你好 */ x]", err_at(3, 10, ExpectedNumber));
    ib::assert_eq(string::format("{}", err_at(3, 10, ExpectedNumber)), "expected number at line 4 column 11");
    ib::assert_eq(string::format("{}", err(EofParsingNull)), "EOF parsing null");
    ib::assert_eq(string::format("{}", custom_err_at(0, 0, "abc")), "abc at line 1 column 1");
    ib::assert_eq(*err_at(1, 2, ExpectedBool).code() == ExpectedBool, true);
    ib::assert_eq(custom_err_at(1, 2, "abc").code().is_none(), true);
    ib::assert_eq(custom_err_at(1, 2, "abc").position()->column, 2U);
    ib::assert_eq(custom_err_at(1, 2, "abc").with_position({5, 6}).position()->column, 2U);
    ib::assert_eq(custom_err_at(1, 2, "abc").clone() == custom_err_at(1, 2, "abc"), true);
}

IB_TEST(invalid_utf8)
{
    // there is no such `str` in Rust. a string is taken as it is, anywhere else it is an error
    ib::assert_eq(parse<Str>("'\xFF\xE2\x80'"), "\xFF\xE2\x80");
    check_err<Unit>("\xE2\x80", err_at(0, 0, ExpectedNull));
    check_err<BTreeMap<String, i32>>("{ a\xF0\x9F: 1 }", err_at(0, 3, ExpectedColon));
    check_err<Unit>("null \xFF", err_at(0, 5, TrailingCharacters));
}

// a type that rejects a value after it was read
struct Even
{
    i32 val = 0;

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Even>
    {
        auto res = des.template deserialize_any<i32>();
        _TRY(res);
        const auto val = res.unwrap_unchecked();
        if (val % 2 != 0)
        {
            return D::custom_error("it is odd");
        }
        return Even{val};
    }
};

IB_TEST(custom_errors)
{
    ib::assert_eq(parse<Even>("2").val, 2);
    check_err<Even>(" 3", Error::custom(String::from("it is odd")));
    check_err<Vec<Even>>(" [2, 3]", custom_err_at(0, 1, "it is odd"));
}

IB_TEST(deep_nesting)
{
    // what is skipped is not limited by the stack
    constexpr auto DEPTH = usize{200000};
    auto text = String{};
    for (auto i = usize{0}; i < DEPTH; ++i)
    {
        text.push_str(i % 2 == 0 ? "[" : "{a:");
    }
    check_err<serde::IgnoredAny>(text.as_str(), err_at(0, 2 * DEPTH - 3, EofParsingValue));
    text.push_str("1");
    for (auto i = DEPTH; i > 0; --i)
    {
        text.push_str(i % 2 == 0 ? "}" : "]");
    }
    ib::assert_eq(json5::from_str<serde::IgnoredAny>(text.as_str()).is_ok(), true);
}

// "Kitchen-sink example" from https://json5.org/
IB_TEST(json5_org_example)
{
    const auto res = parse<Content>(R"(
            {
                // comments
                unquoted: 'and you can quote me on that',
                singleQuotes: 'I can use "double quotes" here',
                lineBreaks: "Look, Mom! \
No \\n's!",
                hexadecimal: 0xdecaf,
                leadingDecimalPoint: .8675309, andTrailing: 8675309.,
                positiveSign: +1,
                trailingComma: 'in objects', andIn: ['arrays',],
                "backwardsCompatible": "with JSON",
            }
            )");
    const auto entries = res.map();
    ib::assert_eq(entries.len(), 10U);
    ib::assert_eq(entries[0].key, "unquoted");
    ib::assert_eq(entries[0].val.as_str(), "and you can quote me on that");
    ib::assert_eq(entries[1].val.as_str(), "I can use \"double quotes\" here");
    ib::assert_eq(entries[2].val.as_str(), "Look, Mom! No \\n's!");
    ib::assert_eq(entries[3].val.as_int().to<i32>().unwrap(), 0xdecaf);
    ib::assert_eq(entries[4].val.as_float(), 0.8675309);
    ib::assert_eq(entries[5].val.as_float(), 8675309.0);
    ib::assert_eq(entries[6].val.as_int().to<i32>().unwrap(), 1);
    ib::assert_eq(entries[7].val.as_str(), "in objects");
    ib::assert_eq(entries[8].val.seq()[0].as_str(), "arrays");
    ib::assert_eq(entries[9].key, "backwardsCompatible");
    ib::assert_eq(entries[9].val.as_str(), "with JSON");
}

// Example from
// https://github.com/chromium/chromium/blob/d1987ba98386e8a455c0b983650dfd9687d14636/third_party/blink/renderer/platform/runtime_enabled_features.json5.
// Suggested as a "more real-world example" on https://json5.org/.
IB_TEST(chromium_example)
{
    // Just pull out the first value as a sanity check.
    auto text = String{};
    for (const auto& part : testdata::upstream())
    {
        text.push_str(part.data);
    }
    auto config = parse<Content>(text.as_str());
    const auto status = config.take("parameters").unwrap().take("status").unwrap();
    ib::assert_eq(status.map()[0].key, "valid_values");
    ib::assert_eq(status.map()[0].val.seq()[0].as_str(), "stable");
}

// MARK: https://serde.rs/enum-representations.html

/// `enum Message { req { id, method }, res { id, result: () } }`, in all its representations
template <typename Id>
struct Message
{
    bool is_request = false;
    Id id{};
    String method{};

    static constexpr Str VARIANTS[] = {"req", "res"};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_struct_variant(is_request ? "req" : "res");
        obj.serialize_entry("id", id);
        is_request ? obj.serialize_entry("method", method) : obj.serialize_entry("result", Unit{});
    }

    // the two structs, without the names of the variants

    template <typename D>
    static auto read_request(D& des) -> D::template Result<Message>
    {
        auto res = Message{true};
        _TRY(serde::deserialize_struct(
            des, serde::StructInfo{"req"}, serde::field("id", res.id), serde::field("method", res.method)));
        return res;
    }

    template <typename D>
    static auto read_response(D& des) -> D::template Result<Message>
    {
        auto res = Message{};
        auto unit = Unit{};
        _TRY(serde::deserialize_struct(
            des, serde::StructInfo{"res"}, serde::field("id", res.id), serde::field("result", unit)));
        return res;
    }

    template <typename D>
    static auto from_content(const Content& content, Str tag) -> D::template Result<Message>
    {
        using Node = serde::ContentNode<D>;
        auto des = serde::NodeDeserializer<Node>{Node{content}};
        return tag == "req" ? Message::read_request(des) : Message::read_response(des);
    }
};

// https://serde.rs/enum-representations.html#externally-tagged
template <typename Id>
struct External : Message<Id>
{
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<External>
    {
        auto access_res = des.deserialize_enum("Message", Message<Id>::VARIANTS);
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        auto res = External{{access.index() == 0}};
        auto unit = Unit{};
        if (res.is_request)
        {
            _TRY(access.struct_variant({"req"}, serde::field("id", res.id), serde::field("method", res.method)));
        }
        else
        {
            _TRY(access.struct_variant({"res"}, serde::field("id", res.id), serde::field("result", unit)));
        }
        return res;
    }
};

// https://serde.rs/enum-representations.html#internally-tagged
template <typename Id>
struct Internal : Message<Id>
{
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Internal>
    {
        auto content_res = des.template deserialize_any<Content>();
        _TRY(content_res);
        auto content = content_res.unwrap_unchecked();
        const auto tag = content.take("type").unwrap();
        auto res = Message<Id>::template from_content<D>(content, tag.as_str());
        _TRY(res);
        return Internal{res.unwrap_unchecked()};
    }
};

// https://serde.rs/enum-representations.html#adjacently-tagged
template <typename Id>
struct Adjacent : Message<Id>
{
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Adjacent>
    {
        auto content_res = des.template deserialize_any<Content>();
        _TRY(content_res);
        auto content = content_res.unwrap_unchecked();
        const auto tag = content.take("type").unwrap();
        auto res = Message<Id>::template from_content<D>(content.take("value").unwrap(), tag.as_str());
        _TRY(res);
        return Adjacent{res.unwrap_unchecked()};
    }
};

// https://serde.rs/enum-representations.html#untagged
template <typename Id>
struct Untagged : Message<Id>
{
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Untagged>
    {
        auto content_res = des.template deserialize_any<Content>();
        _TRY(content_res);
        const auto content = content_res.unwrap_unchecked();
        auto request = Message<Id>::template from_content<D>(content, "req");
        if (request.is_ok())
        {
            return Untagged{request.unwrap_unchecked()};
        }
        auto res = Message<Id>::template from_content<D>(content, "res");
        _TRY(res);
        return Untagged{res.unwrap_unchecked()};
    }
};

struct WrappedF64
{
    f64 value = 0;

public:
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<WrappedF64>
    {
        auto res = WrappedF64{};
        _TRY(serde::deserialize_struct(des, serde::StructInfo{"WrappedF64"}, serde::field("value", res.value)));
        return res;
    }
};

IB_TEST(enum_representations)
{
    constexpr auto REQUEST = Str{R"({"req": {"id": "0", "method": "post"}})"};
    constexpr auto RESPONSE = Str{R"({"res": {"id": "0", "result": null}})"};

    check_ok<External<String>>("{ req: { id: \"0\", method: \"post\" } }", REQUEST);
    check_ok<External<String>>("{ res: { id: \"0\", result: null, } }", RESPONSE);
    check_ok<Internal<String>>("{ type: \"req\", id: \"0\", method: \"post\" }", REQUEST);
    check_ok<Internal<String>>("{ type: \"res\", id: \"0\", result: null }", RESPONSE);
    check_ok<Adjacent<String>>("{ type: \"req\", value: { id: \"0\", method: \"post\" } }", REQUEST);
    check_ok<Adjacent<String>>("{ type: \"res\", value: { id: \"0\", result: null } }", RESPONSE);
    check_ok<Untagged<String>>("{ id: \"0\", method: \"post\" }", REQUEST);
    check_ok<Untagged<String>>("{ id: \"0\", result: null }", RESPONSE);

    // Regression test for https://github.com/callum-oakley/json5-rs/issues/63
    const auto res =
        parse<Internal<WrappedF64>>("{ type: \"req\", id: { value: 18446744073709552000 }, method: \"post\" }");
    ib::assert_eq(res.id.value, 18446744073709552000.0);
}

IB_TEST(char_classes)
{
    for (const auto c :
        ib::Array{U'\t', U'\n', U'\v', U'\f', U'\r', U' ', U'\u00A0', U'\u2028', U'\u2029', U'\uFEFF', U'\u3000'})
    {
        ib::assert_eq(json5::is_json5_whitespace(c), true);
    }
    // this is not the same as the property White_Space
    ib::assert_eq(json5::is_json5_whitespace(char32_t{0x85}), false);
    ib::assert_eq(json5::is_json5_whitespace(U'\u200B'), false);

    for (const auto c : ib::Array{U'$', U'_', U'a', U'Z', U'é', U'ǅ', U'ʰ', U'好', U'Ⅷ', U'\U0001D7CB', U'\U00020000'})
    {
        ib::assert_eq(json5::is_json5_identifier_start(c), c != U'\U0001D7CB' || json5::is_json5_identifier(c));
    }
    for (const auto c : ib::Array{U'0', U'\u200C', U'\u200D', U'\u0301', U'\u0903', U'٣', U'‿'})
    {
        ib::assert_eq(json5::is_json5_identifier_start(c), false);
        ib::assert_eq(json5::is_json5_identifier(c), true);
    }
    for (const auto c : ib::Array{U'-', U' ', U'\0', U'∞', U'😀', U'\u00A0', char32_t{0x10FFFF}, char32_t{0xFFFFFFFF}})
    {
        ib::assert_eq(json5::is_json5_identifier(c), false);
    }
}

}  // namespace ib::json5::test
