// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_writer/{src/lib.rs,tests/float.rs,tests/integer.rs} to the ib standard
// library (no STL). See docs/THIRD_PARTY.md.

#include "ib/collections.hpp"
#include "ib/test/test.hpp"
#include "toml_writer.hpp"

namespace ib::toml_writer::test
{

// MARK: float.rs

IB_TEST(float_zero)
{
    ib::assert_eq(to_toml_value(0.0), "0.0");
}

IB_TEST(float_neg_zero)
{
    ib::assert_eq(to_toml_value(-0.0), "-0.0");
}

IB_TEST(float_inf)
{
    ib::assert_eq(to_toml_value(__builtin_inf()), "inf");
}

IB_TEST(float_neg_inf)
{
    ib::assert_eq(to_toml_value(-__builtin_inf()), "-inf");
}

IB_TEST(float_nan)
{
    ib::assert_eq(to_toml_value(__builtin_copysign(__builtin_nan(""), 1.0)), "nan");
}

IB_TEST(float_neg_nan)
{
    ib::assert_eq(to_toml_value(__builtin_copysign(__builtin_nan(""), -1.0)), "-nan");
}

IB_TEST(float_finite)
{
    ib::assert_eq(to_toml_value(1.0), "1.0");
    ib::assert_eq(to_toml_value(-1.5), "-1.5");
    ib::assert_eq(to_toml_value(0.1F), "0.1");
    ib::assert_eq(to_toml_value(1e21), "1000000000000000000000.0");
    ib::assert_eq(to_toml_value(1e-7), "0.0000001");
}

// MARK: integer.rs

static auto format_opt(TomlIntegerFormat format, i32 value) -> String
{
    const auto res = format.format(value);
    return res ? to_toml_value(*res) : String::from("None");
}

IB_TEST(integer_positive)
{
    const auto format = TomlIntegerFormat{};
    ib::assert_eq(format_opt(format.as_decimal(), 42), "42");
    ib::assert_eq(format_opt(format.as_hex_upper(), 42), "0x2A");
    ib::assert_eq(format_opt(format.as_hex_lower(), 42), "0x2a");
    ib::assert_eq(format_opt(format.as_octal(), 42), "0o52");
    ib::assert_eq(format_opt(format.as_binary(), 42), "0b101010");
}

IB_TEST(integer_negative)
{
    const auto format = TomlIntegerFormat{};
    ib::assert_eq(format_opt(format.as_decimal(), -42), "-42");
    ib::assert_eq(format_opt(format.as_hex_upper(), -42), "None");
    ib::assert_eq(format_opt(format.as_hex_lower(), -42), "None");
    ib::assert_eq(format_opt(format.as_octal(), -42), "None");
    ib::assert_eq(format_opt(format.as_binary(), -42), "None");
}

IB_TEST(integer_limits)
{
    ib::assert_eq(to_toml_value(I64::MIN), "-9223372036854775808");
    ib::assert_eq(to_toml_value(U64::MAX), "18446744073709551615");
    ib::assert_eq(to_toml_value(I8::MIN), "-128");
    ib::assert_eq(to_toml_value(0), "0");
    ib::assert_eq(to_toml_value(*TomlIntegerFormat{}.as_binary().format(U64::MAX)).len(), 66U);
}

// MARK: lib.rs

IB_TEST(write_document)
{
    auto output = String{};
    auto w = TomlWrite{output};
    w.newline();
    w.open_table_header();
    w.key("table");
    w.close_table_header();
    w.newline();

    w.key("key");
    w.space();
    w.keyval_sep();
    w.space();
    w.value("value");
    w.newline();

    ib::assert_eq(output, "\n[table]\nkey = \"value\"\n");
}

// MARK: ib

IB_TEST(value_other)
{
    ib::assert_eq(to_toml_value(true), "true");
    ib::assert_eq(to_toml_value(U'\u00E4'), "\"\u00E4\"");
    ib::assert_eq(to_toml_value(String::from("x")), "\"x\"");

    auto v = Vec<Vec<i32>>{};
    v.push({});
    v.push({}).push(1);
    v[1].push(2);
    ib::assert_eq(to_toml_value(v), "[[], [1, 2]]");

    auto m = collections::BTreeMap<String, i32>{};
    ib::assert_eq(to_toml_value(m), "{}");
    m.insert(String::from("b c"), 1);
    m.insert(String::from("a"), 2);
    ib::assert_eq(to_toml_value(m), "{ a = 2, \"b c\" = 1 }");
}

IB_TEST(value_to_buffer)
{
    // nothing has to be allocated
    char raw[32];
    auto buf = fmt::Buf{raw};
    auto w = TomlWrite{buf};
    w.key("a.b");
    w.keyval_sep();
    w.value(1.5);
    ib::assert_eq(buf.as_str(), "\"a.b\"=1.5");
}

}  // namespace ib::toml_writer::test
