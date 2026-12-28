// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/tests/compliance/parse.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_edit.hpp"

namespace ib::toml_edit::test
{

struct RoundTrip
{
    Str input;
    Str expected;
};

static auto parse_value(Str input) -> Value
{
    return Value::from_str(input).unwrap();
}

static auto repeat(Str s, usize count) -> String
{
    auto res = String{};
    for (auto i = usize{0}; i < count; ++i)
    {
        res.push_str(s);
    }
    return res;
}

static void check_depths(auto&& input_of)
{
    ib::assert_eq(DocumentMut::from_str(input_of(usize{1}).as_str()).is_ok(), true);
    ib::assert_eq(DocumentMut::from_str(input_of(usize{20}).as_str()).is_ok(), true);
    ib::assert_eq(DocumentMut::from_str(input_of(usize{300}).as_str()).is_ok(), false);
}

static void check_error(Str input, Str expected)
{
    ib::assert_eq(string::format("{}", DocumentMut::from_str(input).unwrap_err()), expected);
}

IB_TEST(test_value_from_str)
{
    ib::assert_eq(parse_value("1979-05-27T00:32:00.999999-07:00").is_datetime(), true);
    ib::assert_eq(parse_value("1979-05-27T00:32:00.999999Z").is_datetime(), true);
    ib::assert_eq(parse_value("1979-05-27T00:32:00.999999").is_datetime(), true);
    ib::assert_eq(parse_value("1979-05-27T00:32:00").is_datetime(), true);
    ib::assert_eq(parse_value("1979-05-27").is_datetime(), true);
    ib::assert_eq(parse_value("00:32:00").is_datetime(), true);
    ib::assert_eq(parse_value("-239").is_integer(), true);
    ib::assert_eq(parse_value("1e200").is_float(), true);
    ib::assert_eq(parse_value("9_224_617.445_991_228_313").is_float(), true);
    ib::assert_eq(parse_value(R"("basic string\nJos\u00E9\n")").is_str(), true);
    ib::assert_eq(parse_value("\"\"\"\nmultiline basic string\n\"\"\"").is_str(), true);
    ib::assert_eq(parse_value(R"('literal string\ \')").is_str(), true);
    ib::assert_eq(parse_value("'''multiline\nliteral \\ \\\nstring'''").is_str(), true);
    ib::assert_eq(parse_value(R"({ hello = "world", a = 1})").is_inline_table(), true);
    ib::assert_eq(parse_value(R"([ { x = 1, a = "2" }, {a = "a",b = "b",     c =    "c"} ])").is_array(), true);
    const auto wp = Str{R"(C:\Users\appveyor\AppData\Local\Temp\1\cargo-edit-test.YizxPxxElXn9)"};
    ib::assert_eq(parse_value(string::format("'{}'", wp).as_str()).as_str(), Option<Str>{wp});
    ib::assert_eq(parse_value(R"("\\\"\b\f\n\r\t\u00E9\U000A0000")").is_str(), true);
}

IB_TEST(test_key_unification)
{
    ib::assert_eq(DocumentMut::from_str("\n"
                                        "[a]\n"
                                        "[a.'b'.c]\n"
                                        "[a.\"b\".c.e]\n"
                                        "[a.b.c.d]\n")
                      .unwrap()
                      .to_string(),
        "\n"
        "[a]\n"
        "[a.'b'.c]\n"
        "[a.'b'.c.e]\n"
        "[a.'b'.c.d]\n");
}

IB_TEST(crlf)
{
    ib::assert_eq(
        DocumentMut::from_str(
            "[project]\r\n"
            "\r\n"
            "name = \"splay\"\r\n"
            "version = \"0.1.0\"\r\n"
            "authors = [\"alex@crichton.co\"]\r\n"
            "\r\n"
            "[[lib]]\r\n"
            "\r\n"
            "path = \"lib.rs\"\r\n"
            "name = \"splay\"\r\n"
            "description = \"\"\"A Rust implementation of a TAR file reader and writer. This library does not\r\n"
            "currently handle compression, but it is abstract over all I/O readers and\r\n"
            "writers. Additionally, great lengths are taken to ensure that the entire\r\n"
            "contents are never required to be entirely resident in memory all at once.\r\n"
            "\"\"\"")
            .is_ok(),
        true);
}

IB_TEST(fun_with_strings)
{
    const auto doc = DocumentMut::from_str("\n"
                                           "bar = \"\\U00000000\"\n"
                                           "key1 = \"One\\nTwo\"\n"
                                           "key2 = \"\"\"One\\nTwo\"\"\"\n"
                                           "key3 = \"\"\"\n"
                                           "One\n"
                                           "Two\"\"\"\n"
                                           "\n"
                                           "key4 = \"The quick brown fox jumps over the lazy dog.\"\n"
                                           "key5 = \"\"\"\n"
                                           "The quick brown \\\n"
                                           "\n"
                                           "\n"
                                           "fox jumps over \\\n"
                                           "the lazy dog.\"\"\"\n"
                                           "key6 = \"\"\"\\\n"
                                           "   The quick brown \\\n"
                                           "   fox jumps over \\\n"
                                           "   the lazy dog.\\\n"
                                           "   \"\"\"\n"
                                           "# What you see is what you get.\n"
                                           "winpath  = 'C:\\Users\\nodejs\\templates'\n"
                                           "winpath2 = '\\\\ServerX\\admin$\\system32\\'\n"
                                           "quoted   = 'Tom \"Dubs\" Preston-Werner'\n"
                                           "regex    = '<\\i\\c*\\s*>'\n"
                                           "\n"
                                           "regex2 = '''I [dw]on't need \\d{2} apples'''\n"
                                           "lines  = '''\n"
                                           "The first newline is\n"
                                           "trimmed in raw strings.\n"
                                           "All other whitespace\n"
                                           "is preserved.\n"
                                           "'''\n")
                         .unwrap();
    ib::assert_eq(*doc["bar"].as_str(), Str{"\0", 1});
    ib::assert_eq(*doc["key1"].as_str(), "One\nTwo");
    ib::assert_eq(*doc["key2"].as_str(), "One\nTwo");
    ib::assert_eq(*doc["key3"].as_str(), "One\nTwo");

    const auto msg = Str{"The quick brown fox jumps over the lazy dog."};
    ib::assert_eq(*doc["key4"].as_str(), msg);
    ib::assert_eq(*doc["key5"].as_str(), msg);
    ib::assert_eq(*doc["key6"].as_str(), msg);

    ib::assert_eq(*doc["winpath"].as_str(), R"(C:\Users\nodejs\templates)");
    ib::assert_eq(*doc["winpath2"].as_str(), R"(\\ServerX\admin$\system32\)");
    ib::assert_eq(*doc["quoted"].as_str(), R"(Tom "Dubs" Preston-Werner)");
    ib::assert_eq(*doc["regex"].as_str(), R"(<\i\c*\s*>)");
    ib::assert_eq(*doc["regex2"].as_str(), R"(I [dw]on't need \d{2} apples)");
    ib::assert_eq(
        *doc["lines"].as_str(), "The first newline is\ntrimmed in raw strings.\nAll other whitespace\nis preserved.\n");
}

IB_TEST(tables_in_arrays)
{
    const auto doc = DocumentMut::from_str("\n"
                                           "[[foo]]\n"
                                           "#\342\200\246\n"
                                           "[foo.bar]\n"
                                           "#\342\200\246\n"
                                           "\n"
                                           "[[foo]] # ...\n"
                                           "#\342\200\246\n"
                                           "[foo.bar]\n"
                                           "#...\n")
                         .unwrap();
    ib::assert_eq(doc["foo"][0]["bar"].is_table(), true);
    ib::assert_eq(doc["foo"][1]["bar"].is_table(), true);
}

IB_TEST(empty_table)
{
    ib::assert_eq(DocumentMut::from_str("\n"
                                        "[foo]")
                      .unwrap()["foo"]
                      .is_table(),
        true);
}

IB_TEST(mixed_table_issue_527)
{
    ib::assert_eq(DocumentMut::from_str("\n"
                                        "[package]\n"
                                        "metadata.msrv = \"1.65.0\"\n"
                                        "\n"
                                        "[package.metadata.release.pre-release-replacements]\n")
                      .unwrap()
                      .to_string(),
        "\n"
        "[package]\n"
        "metadata.msrv = \"1.65.0\"\n"
        "\n"
        "[package.metadata.release.pre-release-replacements]\n");
}

IB_TEST(fruit)
{
    const auto doc = DocumentMut::from_str("\n"
                                           "[[fruit]]\n"
                                           "name = \"apple\"\n"
                                           "\n"
                                           "[fruit.physical]\n"
                                           "color = \"red\"\n"
                                           "shape = \"round\"\n"
                                           "\n"
                                           "[[fruit.variety]]\n"
                                           "name = \"red delicious\"\n"
                                           "\n"
                                           "[[fruit.variety]]\n"
                                           "name = \"granny smith\"\n"
                                           "\n"
                                           "[[fruit]]\n"
                                           "name = \"banana\"\n"
                                           "\n"
                                           "[[fruit.variety]]\n"
                                           "name = \"plantain\"\n")
                         .unwrap();
    ib::assert_eq(*doc["fruit"][0]["name"].as_str(), "apple");
    ib::assert_eq(*doc["fruit"][0]["physical"]["color"].as_str(), "red");
    ib::assert_eq(*doc["fruit"][0]["physical"]["shape"].as_str(), "round");
    ib::assert_eq(*doc["fruit"][0]["variety"][0]["name"].as_str(), "red delicious");
    ib::assert_eq(*doc["fruit"][0]["variety"][1]["name"].as_str(), "granny smith");
    ib::assert_eq(*doc["fruit"][1]["name"].as_str(), "banana");
    ib::assert_eq(*doc["fruit"][1]["variety"][0]["name"].as_str(), "plantain");
}

IB_TEST(blank_literal_string)
{
    ib::assert_eq(*DocumentMut::from_str("foo = ''").unwrap()["foo"].as_str(), "");
}

IB_TEST(many_blank)
{
    ib::assert_eq(*DocumentMut::from_str("foo = \"\"\"\n\n\n\"\"\"").unwrap()["foo"].as_str(), "\n\n");
}

IB_TEST(literal_eats_crlf)
{
    const auto doc = DocumentMut::from_str("\n"
                                           "        foo = \"\"\"\\\r\n"
                                           "\"\"\"\n"
                                           "        bar = \"\"\"\\\r\n"
                                           "   \r\n"
                                           "   \r\n"
                                           "   a\"\"\"\n"
                                           "    ")
                         .unwrap();
    ib::assert_eq(*doc["foo"].as_str(), "");
    ib::assert_eq(*doc["bar"].as_str(), "a");
}

IB_TEST(floats)
{
    const auto t = [](Str actual, f64 expected)
    {
        const auto doc = DocumentMut::from_str(string::format("foo = {}", actual).as_str()).unwrap();
        // MSVC does not parse the cast as an argument
        const auto actual_bits = __builtin_bit_cast(u64, *doc["foo"].as_float());
        const auto expected_bits = __builtin_bit_cast(u64, expected);
        ib::assert_eq(actual_bits, expected_bits);
    };
    t("1.0", 1.0);
    t("1.0e0", 1.0);
    t("1.0e+0", 1.0);
    t("1.0e-0", 1.0);
    t("1E-0", 1.0);
    t("1.001e-0", 1.001);
    t("2e10", 2e10);
    t("2e+10", 2e10);
    t("2e-10", 2e-10);
    t("2_0.0", 20.0);
    t("2_0.0_0e1_0", 20.0e10);
    t("2_0.1_0e1_0", 20.1e10);
}

IB_TEST(bare_key_names)
{
    const auto doc = DocumentMut::from_str("\n"
                                           "        foo = 3\n"
                                           "        foo_3 = 3\n"
                                           "        foo_-2--3--r23f--4-f2-4 = 3\n"
                                           "        _ = 3\n"
                                           "        - = 3\n"
                                           "        8 = 8\n"
                                           "        \"a\" = 3\n"
                                           "        \"!\" = 3\n"
                                           "        \"a^b\" = 3\n"
                                           "        \"\\\"\" = 3\n"
                                           "        \"character encoding\" = \"value\"\n"
                                           "        '\312\216\307\235\312\236' = \"value\"\n"
                                           "    ")
                         .unwrap();
    static constexpr const char* KEYS[] = {"foo", "-", "_", "8", "foo_3", "foo_-2--3--r23f--4-f2-4", "a", "!", "a^b",
        "\"", "character encoding", "\312\216\307\235\312\236"};
    for (const auto key : KEYS)
    {
        ib::assert_(doc->contains_key(key), "{}", key);
    }
}

IB_TEST(table_names)
{
    const auto doc = DocumentMut::from_str("\n"
                                           "        [a.\"b\"]\n"
                                           "        [\"f f\"]\n"
                                           "        [\"f.f\"]\n"
                                           "        [\"\\\"\"]\n"
                                           "        ['a.a']\n"
                                           "        ['\"\"']\n"
                                           "    ")
                         .unwrap();
    ib::assert_eq(doc["a"]["b"].is_table(), true);
    ib::assert_eq(doc->contains_table("f f"), true);
    ib::assert_eq(doc->contains_table("f.f"), true);
    ib::assert_eq(doc->contains_table("\""), true);
    ib::assert_eq(doc->contains_table("a.a"), true);
    ib::assert_eq(doc->contains_table("\"\""), true);
}

IB_TEST(inline_tables)
{
    static constexpr const char* INPUTS[] = {
        "a = {}",
        "a = {b=1}",
        "a = {   b   =   1    }",
        "a = {a=1,b=2}",
        "a = {a=1,b=2,c={}}",
        "a = {a=[\n]}",
        "a = {\"a\"=[\n]}",
        "a = [\n{},\n{},\n]",
    };
    for (const auto input : INPUTS)
    {
        ib::assert_eq(DocumentMut::from_str(input).is_ok(), true);
    }
}

IB_TEST(number_underscores)
{
    const auto t = [](Str actual, i64 expected)
    {
        const auto doc = DocumentMut::from_str(string::format("foo = {}", actual).as_str()).unwrap();
        ib::assert_eq(*doc["foo"].as_integer(), expected);
    };
    t("1_0", 10);
    t("1_0_0", 100);
    t("1_000", 1000);
    t("+1_000", 1000);
    t("-1_000", -1000);
}

IB_TEST(empty_string)
{
    ib::assert_eq(*DocumentMut::from_str("foo = \"\"").unwrap()["foo"].as_str(), "");
}

IB_TEST(datetimes)
{
    const auto t = [](Str actual)
    {
        const auto doc = DocumentMut::from_str(string::format("foo = {}", actual).as_str()).unwrap();
        ib::assert_eq(string::format("{}", *doc["foo"].as_datetime()), actual);
    };
    t("2016-09-09T09:09:09Z");
    t("2016-09-09T09:09:09.1Z");
    t("2016-09-09T09:09:09.2+10:00");
    t("2016-09-09T09:09:09.123456789-02:00");
}

IB_TEST(dont_use_dotted_key_prefix_on_table_fuzz_57049)
{
    // this could write a newline between the brackets of the header
    ib::assert_eq(DocumentMut::from_str("\n"
                                        "p.a=4\n"
                                        "[p.o]\n")
                      .unwrap()
                      .to_string(),
        "\n"
        "p.a=4\n"
        "[p.o]\n");
}

IB_TEST(dotted_key_comment_roundtrip)
{
    ib::assert_eq(DocumentMut::from_str("\n"
                                        "rust.unsafe_op_in_unsafe_fn = \"deny\"\n"
                                        "\n"
                                        "rust.explicit_outlives_requirements = \"warn\"\n"
                                        "# rust.unused_crate_dependencies = \"warn\"\n"
                                        "\n"
                                        "clippy.cast_lossless = \"warn\"\n"
                                        "clippy.doc_markdown = \"warn\"\n"
                                        "clippy.exhaustive_enums = \"warn\"\n")
                      .unwrap()
                      .to_string(),
        "\n"
        "rust.unsafe_op_in_unsafe_fn = \"deny\"\n"
        "\n"
        "rust.explicit_outlives_requirements = \"warn\"\n"
        "# rust.unused_crate_dependencies = \"warn\"\n"
        "\n"
        "clippy.cast_lossless = \"warn\"\n"
        "clippy.doc_markdown = \"warn\"\n"
        "clippy.exhaustive_enums = \"warn\"\n");
}

IB_TEST(string_repr_roundtrip)
{
    static constexpr RoundTrip CASES[] = {
        {"\"\"", "\"\""},
        {"\"a\"", "\"a\""},
        {"\"tab \\t tab\"", "\"tab \\t tab\""},
        {"\"lf \\n lf\"", "\"lf \\n lf\""},
        {"\"crlf \\r\\n crlf\"", "\"crlf \\r\\n crlf\""},
        {"\"bell \\b bell\"", "\"bell \\b bell\""},
        {"\"feed \\f feed\"", "\"feed \\f feed\""},
        {"\"backslash \\\\ backslash\"", "\"backslash \\\\ backslash\""},
        {"\"squote ' squote\"", "\"squote ' squote\""},
        {"\"triple squote ''' triple squote\"", "\"triple squote ''' triple squote\""},
        {"\"end squote '\"", "\"end squote '\""},
        {"\"quote \\\" quote\"", "\"quote \\\" quote\""},
        {"\"triple quote \\\"\\\"\\\" triple quote\"", "\"triple quote \\\"\\\"\\\" triple quote\""},
        {"\"end quote \\\"\"", "\"end quote \\\"\""},
        {"\"quoted \\\"content\\\" quoted\"", "\"quoted \\\"content\\\" quoted\""},
        {"\"squoted 'content' squoted\"", "\"squoted 'content' squoted\""},
        {"\"mixed quoted \\\"start\\\" 'end'' mixed quote\"", "\"mixed quoted \\\"start\\\" 'end'' mixed quote\""},
    };
    for (const auto& c : CASES)
    {
        const auto actual = string::format("{}", parse_value(c.input));
        ib::assert_eq(actual, c.expected);
        ib::assert_eq(parse_value(actual.as_str()).is_str(), true);
    }
}

IB_TEST(string_value_roundtrip)
{
    static constexpr RoundTrip CASES[] = {
        {"\"\"", "\"\""},
        {"\"a\"", "\"a\""},
        {"\"tab \\t tab\"", "\"tab \\t tab\""},
        {"\"lf \\n lf\"", "\"\"\"\n"
                          "lf \n"
                          " lf\"\"\""},
        {"\"crlf \\r\\n crlf\"", "\"\"\"\n"
                                 "crlf \\r\n"
                                 " crlf\"\"\""},
        {"\"bell \\b bell\"", "\"bell \\b bell\""},
        {"\"feed \\f feed\"", "\"feed \\f feed\""},
        {"\"backslash \\\\ backslash\"", "'backslash \\ backslash'"},
        {"\"squote ' squote\"", "\"squote ' squote\""},
        {"\"triple squote ''' triple squote\"", "\"triple squote ''' triple squote\""},
        {"\"end squote '\"", "\"end squote '\""},
        {"\"quote \\\" quote\"", "'quote \" quote'"},
        {"\"triple quote \\\"\\\"\\\" triple quote\"", "'triple quote \"\"\" triple quote'"},
        {"\"end quote \\\"\"", "'end quote \"'"},
        {"\"quoted \\\"content\\\" quoted\"", "'quoted \"content\" quoted'"},
        {"\"squoted 'content' squoted\"", "\"squoted 'content' squoted\""},
        {"\"mixed quoted \\\"start\\\" 'end'' mixed quote\"", "\"\"\"mixed quoted \"start\" 'end'' mixed quote\"\"\""},
    };
    for (const auto& c : CASES)
    {
        // without the way it was written
        const auto val = Value{*parse_value(c.input).as_str()};
        const auto actual = string::format("{}", val);
        ib::assert_eq(actual, c.expected);
        ib::assert_eq(parse_value(actual.as_str()).as_str(), val.as_str());
    }
}

IB_TEST(array_recursion_limit)
{
    check_depths([](usize depth) { return string::format("x={}{}", repeat("[", depth), repeat("]", depth)); });
}

IB_TEST(inline_table_recursion_limit)
{
    check_depths([](usize depth) { return string::format("x={}true{}", repeat("{ x = ", depth), repeat("}", depth)); });
}

IB_TEST(table_key_recursion_limit)
{
    check_depths([](usize depth) { return string::format("[x{}]", repeat(".x", depth)); });
}

IB_TEST(dotted_key_recursion_limit)
{
    check_depths([](usize depth) { return string::format("x{} = true", repeat(".x", depth)); });
}

IB_TEST(inline_dotted_key_recursion_limit)
{
    check_depths([](usize depth) { return string::format("x = {} x{} = true {}", "{", repeat(".x", depth), "}"); });
}

IB_TEST(table_header_after_malformed_inline_dotted_key_at_recursion_limit)
{
    const auto input = string::format("x = {} a{}, b {}\n[c]\n", "{", repeat(".a", 80), "}");
    ib::assert_eq(DocumentMut::from_str(input.as_str()).is_err(), true);
}

IB_TEST(garbage1)
{
    check_error("={=<=u==", "TOML parse error at line 1, column 5\n"
                            "  |\n"
                            "1 | ={=<=u==\n"
                            "  |     ^\n"
                            "extra assignment between key-value pairs, expected `,`\n");
}

IB_TEST(garbage2)
{
    check_error("={=<=u==}", "TOML parse error at line 1, column 5\n"
                             "  |\n"
                             "1 | ={=<=u==}\n"
                             "  |     ^\n"
                             "extra assignment between key-value pairs, expected `,`\n");
}

IB_TEST(garbage3)
{
    check_error("==\n"
                "[._[._",
        "TOML parse error at line 1, column 2\n"
        "  |\n"
        "1 | ==\n"
        "  |  ^\n"
        "extra `=`, expected nothing\n");
}

IB_TEST(unbounded)
{
    const auto input = string::format("x={}{}", repeat("[", 300), repeat("]", 300));
    const auto doc = DocumentMut::from_str(input.as_str(), ParseOptions::unbounded()).unwrap();
    ib::assert_eq(doc.to_string(), string::format("{}\n", input));

    const auto key = string::format("x{}", repeat(".x", 300));
    ib::assert_eq(Key::parse(key.as_str()).is_err(), true);
    ib::assert_eq(Key::parse(key.as_str(), ParseOptions::unbounded()).unwrap().len(), 301U);
}

}  // namespace ib::toml_edit::test
