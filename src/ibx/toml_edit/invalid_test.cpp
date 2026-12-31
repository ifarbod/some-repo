// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/tests/compliance/invalid.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_edit.hpp"

namespace ib::toml_edit::test
{

static void t(Str input, Str expected)
{
    // every line ending is a `\n` in the expected text, a lone `\r` as well
    const auto error = string::format("{}", DocumentMut::from_str(input).unwrap_err());
    auto actual = String{};
    for (auto i = usize{0}; i < error.len(); ++i)
    {
        const auto c = error.as_str()[i];
        if (c != '\r' || i + 1 == error.len() || error.as_str()[i + 1] != '\n')
        {
            actual.as_mut_vec().push(c == '\r' ? u8('\n') : u8(c));
        }
    }
    ib::assert_eq(actual, expected);
}

IB_TEST(basic_string_escape)
{
    t("a = \"\177\"", "TOML parse error at line 1, column 6\n"
                      "  |\n"
                      "1 | a = \"\177\"\n"
                      "  |      ^\n"
                      "invalid basic string, expected non-double-quote visible characters, `\\`\n");
}

IB_TEST(literal_escape)
{
    t("a = '\177'", "TOML parse error at line 1, column 6\n"
                    "  |\n"
                    "1 | a = '\177'\n"
                    "  |      ^\n"
                    "invalid literal string, expected non-single-quote visible characters\n");
}

IB_TEST(stray_cr)
{
    t("\r", "TOML parse error at line 1, column 2\n"
            "  |\n"
            "1 | \n"
            "  |  ^\n"
            "carriage return must be followed by newline, expected newline\n");
    t("a = [ \r ]", "TOML parse error at line 1, column 8\n"
                    "  |\n"
                    "1 | a = [ \n"
                    " ]\n"
                    "  |        ^\n"
                    "carriage return must be followed by newline, expected newline\n");
    t("a = \"\"\"\r\"\"\"", "TOML parse error at line 1, column 9\n"
                            "  |\n"
                            "1 | a = \"\"\"\n"
                            "\"\"\"\n"
                            "  |         ^\n"
                            "carriage return must be followed by newline, expected newline\n");
    t("a = \"\"\"\\  \r  \"\"\"", "TOML parse error at line 1, column 12\n"
                                  "  |\n"
                                  "1 | a = \"\"\"\\  \n"
                                  "  \"\"\"\n"
                                  "  |            ^\n"
                                  "carriage return must be followed by newline, expected newline\n");
    t("a = '''\r'''", "TOML parse error at line 1, column 9\n"
                      "  |\n"
                      "1 | a = '''\n"
                      "'''\n"
                      "  |         ^\n"
                      "carriage return must be followed by newline, expected newline\n");
    t("a = '\r'", "TOML parse error at line 1, column 6\n"
                  "  |\n"
                  "1 | a = '\n"
                  "'\n"
                  "  |      ^\n"
                  "invalid literal string, expected non-single-quote visible characters\n");
    t("a = \"\r\"", "TOML parse error at line 1, column 6\n"
                    "  |\n"
                    "1 | a = \"\n"
                    "\"\n"
                    "  |      ^\n"
                    "invalid basic string, expected non-double-quote visible characters, `\\`\n");
}

IB_TEST(duplicate_key_with_crlf)
{
    t("\r\n"
      "[t1]\r\n"
      "[t2]\r\n"
      "a = 1\r\n"
      "a = 2\r\n",
        "TOML parse error at line 5, column 1\n"
        "  |\n"
        "5 | a = 2\n"
        "  | ^\n"
        "duplicate key\n");
}

IB_TEST(inline_table_missing_key)
{
    t("={[]\r].", "TOML parse error at line 1, column 3\n"
                  "  |\n"
                  "1 | ={[]\n"
                  "].\n"
                  "  |   ^\n"
                  "missing key for inline table element, expected key\n");
}

IB_TEST(inline_table_missing_key_in_array)
{
    t("a=[{[]-]{\n"
      "a.",
        "TOML parse error at line 1, column 5\n"
        "  |\n"
        "1 | a=[{[]-]{\n"
        "  |     ^\n"
        "missing key for inline table element, expected key\n");
}

IB_TEST(emoji_error_span)
{
    const auto input = Str{"key = \360\237\230\200"};
    const auto error = DocumentMut::from_str(input).unwrap_err();
    ib::assert_eq(input[*error.span()], "\360\237\230\200");
}

IB_TEST(text_error_span)
{
    const auto input = Str{"key = asdf"};
    const auto error = DocumentMut::from_str(input).unwrap_err();
    ib::assert_eq(input[*error.span()], "asdf");
}

IB_TEST(fuzzed_68144_error_span)
{
    const auto input = Str{"key = \"\\\341\276\202r\""};
    const auto error = DocumentMut::from_str(input).unwrap_err();
    ib::assert_eq(input[*error.span()], "");
}

}  // namespace ib::toml_edit::test
