// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_writer/tests/string.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_writer.hpp"

namespace ib::toml_writer::test
{

struct StringResults
{
    Str decoded;
    Str key_default;
    Option<Str> key_unquoted;
    Option<Str> key_literal;
    Option<Str> key_basic_pretty;
    Str key_basic;
    Str string_default;
    Option<Str> string_literal;
    Option<Str> string_ml_literal;
    Option<Str> string_basic_pretty;
    Option<Str> string_ml_basic_pretty;
    Str string_basic;
    Str string_ml_basic;
};

static void check_opt(const Option<String>& actual, const Option<Str>& expected)
{
    ib::assert_eq(actual.is_some(), expected.is_some());
    if (actual)
    {
        ib::assert_eq(*actual, *expected);
    }
}

static void check(const StringResults& expected)
{
    const auto to_key = [](TomlKey k) { return toml_writer::to_toml_key(k); };
    const auto to_value = [](TomlString s) { return toml_writer::to_toml_value(s); };

    const auto key = TomlKeyBuilder{expected.decoded};
    ib::assert_eq(to_key(key.as_default()), expected.key_default);
    check_opt(key.as_unquoted().map(to_key), expected.key_unquoted);
    check_opt(key.as_literal().map(to_key), expected.key_literal);
    check_opt(key.as_basic_pretty().map(to_key), expected.key_basic_pretty);
    ib::assert_eq(to_key(key.as_basic()), expected.key_basic);

    const auto string = TomlStringBuilder{expected.decoded};
    ib::assert_eq(to_value(string.as_default()), expected.string_default);
    check_opt(string.as_literal().map(to_value), expected.string_literal);
    check_opt(string.as_ml_literal().map(to_value), expected.string_ml_literal);
    check_opt(string.as_basic_pretty().map(to_value), expected.string_basic_pretty);
    check_opt(string.as_ml_basic_pretty().map(to_value), expected.string_ml_basic_pretty);
    ib::assert_eq(to_value(string.as_basic()), expected.string_basic);
    ib::assert_eq(to_value(string.as_ml_basic()), expected.string_ml_basic);
}

IB_TEST(string_empty)
{
    check({
        .decoded = "",
        .key_default = "\"\"",
        .key_unquoted = {},
        .key_literal = Str{"''"},
        .key_basic_pretty = Str{"\"\""},
        .key_basic = "\"\"",
        .string_default = "\"\"",
        .string_literal = Str{"''"},
        .string_ml_literal = Str{"''''''"},
        .string_basic_pretty = Str{"\"\""},
        .string_ml_basic_pretty = Str{"\"\"\"\"\"\""},
        .string_basic = "\"\"",
        .string_ml_basic = "\"\"\"\"\"\"",
    });
}

IB_TEST(string_alpha)
{
    check({
        .decoded = "helloworld",
        .key_default = "helloworld",
        .key_unquoted = Str{"helloworld"},
        .key_literal = Str{"'helloworld'"},
        .key_basic_pretty = Str{"\"helloworld\""},
        .key_basic = "\"helloworld\"",
        .string_default = "\"helloworld\"",
        .string_literal = Str{"'helloworld'"},
        .string_ml_literal = Str{"'''helloworld'''"},
        .string_basic_pretty = Str{"\"helloworld\""},
        .string_ml_basic_pretty = Str{"\"\"\"helloworld\"\"\""},
        .string_basic = "\"helloworld\"",
        .string_ml_basic = "\"\"\"helloworld\"\"\"",
    });
}

IB_TEST(string_ident)
{
    check({
        .decoded = "_hello-world_",
        .key_default = "_hello-world_",
        .key_unquoted = Str{"_hello-world_"},
        .key_literal = Str{"'_hello-world_'"},
        .key_basic_pretty = Str{"\"_hello-world_\""},
        .key_basic = "\"_hello-world_\"",
        .string_default = "\"_hello-world_\"",
        .string_literal = Str{"'_hello-world_'"},
        .string_ml_literal = Str{"'''_hello-world_'''"},
        .string_basic_pretty = Str{"\"_hello-world_\""},
        .string_ml_basic_pretty = Str{"\"\"\"_hello-world_\"\"\""},
        .string_basic = "\"_hello-world_\"",
        .string_ml_basic = "\"\"\"_hello-world_\"\"\"",
    });
}

IB_TEST(string_one_single_quote)
{
    check({
        .decoded = "'hello'world'",
        .key_default = "\"'hello'world'\"",
        .key_unquoted = {},
        .key_literal = {},
        .key_basic_pretty = Str{"\"'hello'world'\""},
        .key_basic = "\"'hello'world'\"",
        .string_default = "\"'hello'world'\"",
        .string_literal = {},
        .string_ml_literal = Str{"''''hello'world''''"},
        .string_basic_pretty = Str{"\"'hello'world'\""},
        .string_ml_basic_pretty = Str{"\"\"\"'hello'world'\"\"\""},
        .string_basic = "\"'hello'world'\"",
        .string_ml_basic = "\"\"\"'hello'world'\"\"\"",
    });
}

IB_TEST(string_two_single_quote)
{
    check({
        .decoded = "''hello''world''",
        .key_default = "\"''hello''world''\"",
        .key_unquoted = {},
        .key_literal = {},
        .key_basic_pretty = Str{"\"''hello''world''\""},
        .key_basic = "\"''hello''world''\"",
        .string_default = "\"''hello''world''\"",
        .string_literal = {},
        .string_ml_literal = Str{"'''''hello''world'''''"},
        .string_basic_pretty = Str{"\"''hello''world''\""},
        .string_ml_basic_pretty = Str{"\"\"\"''hello''world''\"\"\""},
        .string_basic = "\"''hello''world''\"",
        .string_ml_basic = "\"\"\"''hello''world''\"\"\"",
    });
}

IB_TEST(string_three_single_quote)
{
    check({
        .decoded = "'''hello'''world'''",
        .key_default = "\"'''hello'''world'''\"",
        .key_unquoted = {},
        .key_literal = {},
        .key_basic_pretty = Str{"\"'''hello'''world'''\""},
        .key_basic = "\"'''hello'''world'''\"",
        .string_default = "\"'''hello'''world'''\"",
        .string_literal = {},
        .string_ml_literal = {},
        .string_basic_pretty = Str{"\"'''hello'''world'''\""},
        .string_ml_basic_pretty = Str{"\"\"\"'''hello'''world'''\"\"\""},
        .string_basic = "\"'''hello'''world'''\"",
        .string_ml_basic = "\"\"\"'''hello'''world'''\"\"\"",
    });
}

IB_TEST(string_one_double_quote)
{
    check({
        .decoded = "\"hello\"world\"",
        .key_default = "'\"hello\"world\"'",
        .key_unquoted = {},
        .key_literal = Str{"'\"hello\"world\"'"},
        .key_basic_pretty = {},
        .key_basic = "\"\\\"hello\\\"world\\\"\"",
        .string_default = "'\"hello\"world\"'",
        .string_literal = Str{"'\"hello\"world\"'"},
        .string_ml_literal = Str{"'''\"hello\"world\"'''"},
        .string_basic_pretty = {},
        .string_ml_basic_pretty = Str{"\"\"\"\"hello\"world\"\"\"\""},
        .string_basic = "\"\\\"hello\\\"world\\\"\"",
        .string_ml_basic = "\"\"\"\"hello\"world\"\"\"\"",
    });
}

IB_TEST(string_two_double_quote)
{
    check({
        .decoded = "\"\"hello\"\"world\"\"",
        .key_default = "'\"\"hello\"\"world\"\"'",
        .key_unquoted = {},
        .key_literal = Str{"'\"\"hello\"\"world\"\"'"},
        .key_basic_pretty = {},
        .key_basic = "\"\\\"\\\"hello\\\"\\\"world\\\"\\\"\"",
        .string_default = "'\"\"hello\"\"world\"\"'",
        .string_literal = Str{"'\"\"hello\"\"world\"\"'"},
        .string_ml_literal = Str{"'''\"\"hello\"\"world\"\"'''"},
        .string_basic_pretty = {},
        .string_ml_basic_pretty = Str{"\"\"\"\"\"hello\"\"world\"\"\"\"\""},
        .string_basic = "\"\\\"\\\"hello\\\"\\\"world\\\"\\\"\"",
        .string_ml_basic = "\"\"\"\"\"hello\"\"world\"\"\"\"\"",
    });
}

IB_TEST(string_three_double_quote)
{
    check({
        .decoded = "\"\"\"hello\"\"\"world\"\"\"",
        .key_default = "'\"\"\"hello\"\"\"world\"\"\"'",
        .key_unquoted = {},
        .key_literal = Str{"'\"\"\"hello\"\"\"world\"\"\"'"},
        .key_basic_pretty = {},
        .key_basic = "\"\\\"\\\"\\\"hello\\\"\\\"\\\"world\\\"\\\"\\\"\"",
        .string_default = "'\"\"\"hello\"\"\"world\"\"\"'",
        .string_literal = Str{"'\"\"\"hello\"\"\"world\"\"\"'"},
        .string_ml_literal = Str{"'''\"\"\"hello\"\"\"world\"\"\"'''"},
        .string_basic_pretty = {},
        .string_ml_basic_pretty = {},
        .string_basic = "\"\\\"\\\"\\\"hello\\\"\\\"\\\"world\\\"\\\"\\\"\"",
        .string_ml_basic = "\"\"\"\"\"\\\"hello\"\"\\\"world\"\"\\\"\"\"\"",
    });
}

IB_TEST(string_mixed_quote_1)
{
    check({
        .decoded = "\"'",
        .key_default = "\"\\\"'\"",
        .key_unquoted = {},
        .key_literal = {},
        .key_basic_pretty = {},
        .key_basic = "\"\\\"'\"",
        .string_default = "\"\"\"\"'\"\"\"",
        .string_literal = {},
        .string_ml_literal = Str{"'''\"''''"},
        .string_basic_pretty = {},
        .string_ml_basic_pretty = Str{"\"\"\"\"'\"\"\""},
        .string_basic = "\"\\\"'\"",
        .string_ml_basic = "\"\"\"\"'\"\"\"",
    });
}

IB_TEST(string_mixed_quote_2)
{
    check({
        .decoded = "mixed quoted \\\"start\\\" 'end'' mixed quote",
        .key_default = "\"mixed quoted \\\\\\\"start\\\\\\\" 'end'' mixed quote\"",
        .key_unquoted = {},
        .key_literal = {},
        .key_basic_pretty = {},
        .key_basic = "\"mixed quoted \\\\\\\"start\\\\\\\" 'end'' mixed quote\"",
        .string_default = "'''mixed quoted \\\"start\\\" 'end'' mixed quote'''",
        .string_literal = {},
        .string_ml_literal = Str{"'''mixed quoted \\\"start\\\" 'end'' mixed quote'''"},
        .string_basic_pretty = {},
        .string_ml_basic_pretty = {},
        .string_basic = "\"mixed quoted \\\\\\\"start\\\\\\\" 'end'' mixed quote\"",
        .string_ml_basic = "\"\"\"mixed quoted \\\\\"start\\\\\" 'end'' mixed quote\"\"\"",
    });
}

IB_TEST(string_escape)
{
    check({
        .decoded = "\\windows\\system32\\",
        .key_default = "'\\windows\\system32\\'",
        .key_unquoted = {},
        .key_literal = Str{"'\\windows\\system32\\'"},
        .key_basic_pretty = {},
        .key_basic = "\"\\\\windows\\\\system32\\\\\"",
        .string_default = "'\\windows\\system32\\'",
        .string_literal = Str{"'\\windows\\system32\\'"},
        .string_ml_literal = Str{"'''\\windows\\system32\\'''"},
        .string_basic_pretty = {},
        .string_ml_basic_pretty = {},
        .string_basic = "\"\\\\windows\\\\system32\\\\\"",
        .string_ml_basic = "\"\"\"\\\\windows\\\\system32\\\\\"\"\"",
    });
}

IB_TEST(string_cr)
{
    check({
        .decoded = "\rhello\rworld\r",
        .key_default = "\"\\rhello\\rworld\\r\"",
        .key_unquoted = {},
        .key_literal = {},
        .key_basic_pretty = {},
        .key_basic = "\"\\rhello\\rworld\\r\"",
        .string_default = "\"\\rhello\\rworld\\r\"",
        .string_literal = {},
        .string_ml_literal = {},
        .string_basic_pretty = {},
        .string_ml_basic_pretty = {},
        .string_basic = "\"\\rhello\\rworld\\r\"",
        .string_ml_basic = "\"\"\"\\rhello\\rworld\\r\"\"\"",
    });
}

IB_TEST(string_lf)
{
    check({
        .decoded = "\nhello\nworld\n",
        .key_default = "\"\\nhello\\nworld\\n\"",
        .key_unquoted = {},
        .key_literal = {},
        .key_basic_pretty = {},
        .key_basic = "\"\\nhello\\nworld\\n\"",
        .string_default = "\"\"\"\n\nhello\nworld\n\"\"\"",
        .string_literal = {},
        .string_ml_literal = Str{"'''\n\nhello\nworld\n'''"},
        .string_basic_pretty = {},
        .string_ml_basic_pretty = Str{"\"\"\"\n\nhello\nworld\n\"\"\""},
        .string_basic = "\"\\nhello\\nworld\\n\"",
        .string_ml_basic = "\"\"\"\n\nhello\nworld\n\"\"\"",
    });
}

IB_TEST(string_crlf)
{
    check({
        .decoded = "\r\nhello\r\nworld\r\n",
        .key_default = "\"\\r\\nhello\\r\\nworld\\r\\n\"",
        .key_unquoted = {},
        .key_literal = {},
        .key_basic_pretty = {},
        .key_basic = "\"\\r\\nhello\\r\\nworld\\r\\n\"",
        .string_default = "\"\"\"\n\\r\nhello\\r\nworld\\r\n\"\"\"",
        .string_literal = {},
        .string_ml_literal = {},
        .string_basic_pretty = {},
        .string_ml_basic_pretty = {},
        .string_basic = "\"\\r\\nhello\\r\\nworld\\r\\n\"",
        .string_ml_basic = "\"\"\"\n\\r\nhello\\r\nworld\\r\n\"\"\"",
    });
}

IB_TEST(string_tab)
{
    check({
        .decoded = "\thello\tworld\t",
        .key_default = "\"\\thello\\tworld\\t\"",
        .key_unquoted = {},
        .key_literal = Str{"'\thello\tworld\t'"},
        .key_basic_pretty = Str{"\"\\thello\\tworld\\t\""},
        .key_basic = "\"\\thello\\tworld\\t\"",
        .string_default = "\"\\thello\\tworld\\t\"",
        .string_literal = Str{"'\thello\tworld\t'"},
        .string_ml_literal = Str{"'''\thello\tworld\t'''"},
        .string_basic_pretty = Str{"\"\\thello\\tworld\\t\""},
        .string_ml_basic_pretty = Str{"\"\"\"\\thello\\tworld\\t\"\"\""},
        .string_basic = "\"\\thello\\tworld\\t\"",
        .string_ml_basic = "\"\"\"\\thello\\tworld\\t\"\"\"",
    });
}

IB_TEST(string_rust_attribute)
{
    check({
        .decoded = "cfg(target_os = \"linux\")",
        .key_default = "'cfg(target_os = \"linux\")'",
        .key_unquoted = {},
        .key_literal = Str{"'cfg(target_os = \"linux\")'"},
        .key_basic_pretty = {},
        .key_basic = "\"cfg(target_os = \\\"linux\\\")\"",
        .string_default = "'cfg(target_os = \"linux\")'",
        .string_literal = Str{"'cfg(target_os = \"linux\")'"},
        .string_ml_literal = Str{"'''cfg(target_os = \"linux\")'''"},
        .string_basic_pretty = {},
        .string_ml_basic_pretty = Str{"\"\"\"cfg(target_os = \"linux\")\"\"\""},
        .string_basic = "\"cfg(target_os = \\\"linux\\\")\"",
        .string_ml_basic = "\"\"\"cfg(target_os = \"linux\")\"\"\"",
    });
}

IB_TEST(string_dotted_path)
{
    check({
        .decoded = "io.containerd.grpc.v1.cri",
        .key_default = "\"io.containerd.grpc.v1.cri\"",
        .key_unquoted = {},
        .key_literal = Str{"'io.containerd.grpc.v1.cri'"},
        .key_basic_pretty = Str{"\"io.containerd.grpc.v1.cri\""},
        .key_basic = "\"io.containerd.grpc.v1.cri\"",
        .string_default = "\"io.containerd.grpc.v1.cri\"",
        .string_literal = Str{"'io.containerd.grpc.v1.cri'"},
        .string_ml_literal = Str{"'''io.containerd.grpc.v1.cri'''"},
        .string_basic_pretty = Str{"\"io.containerd.grpc.v1.cri\""},
        .string_ml_basic_pretty = Str{"\"\"\"io.containerd.grpc.v1.cri\"\"\""},
        .string_basic = "\"io.containerd.grpc.v1.cri\"",
        .string_ml_basic = "\"\"\"io.containerd.grpc.v1.cri\"\"\"",
    });
}

IB_TEST(string_many_quotes)
{
    // the number of quotes in a row does not fit into the counter
    auto quotes = String{};
    auto basic = String::from("\"");
    auto ml_basic = String::from("\"\"\"");
    for (auto i = 0; i < 256; ++i)
    {
        quotes.push_str("\"");
        basic.push_str("\\\"");
        ml_basic.push_str(i % 3 == 2 ? "\\\"" : "\"");
    }
    basic.push_str("\"");
    ml_basic.push_str("\"\"\"");
    const auto literal = string::format("'{}'", quotes);
    const auto ml_literal = string::format("'''{}'''", quotes);

    check({
        .decoded = quotes.as_str(),
        .key_default = literal.as_str(),
        .key_unquoted = {},
        .key_literal = literal.as_str(),
        .key_basic_pretty = {},
        .key_basic = basic.as_str(),
        .string_default = literal.as_str(),
        .string_literal = literal.as_str(),
        .string_ml_literal = ml_literal.as_str(),
        .string_basic_pretty = {},
        .string_ml_basic_pretty = {},
        .string_basic = basic.as_str(),
        .string_ml_basic = ml_basic.as_str(),
    });
}

IB_TEST(string_control)
{
    ib::assert_eq(to_toml_value(Str{"a\0\x01\x1F\x7F\b\f", 7}), "\"a\\u0000\\u0001\\u001F\\u007F\\b\\f\"");
}

}  // namespace ib::toml_writer::test
