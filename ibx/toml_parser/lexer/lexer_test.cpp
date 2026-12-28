// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/lexer/test.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_parser/rust_debug.hpp"

namespace ib::toml_parser::test
{

struct LexCase
{
    Str stream;
    Str expected_token;
    Str expected_stream;
};

static void check(Slice<const LexCase> cases)
{
    for (const auto& c : cases)
    {
        const auto lexed = detail::lex_token(c.stream);
        ib::assert_eq(rust_debug::to_string(Token{lexed.kind, Span{0, lexed.len}}), c.expected_token);
        ib::assert_eq(detail::skip(c.stream, lexed.len), c.expected_stream);
    }
}

static void t(Str input, Str expected)
{
    const auto actual = Source{input}.lex().into_vec();
    ib::assert_eq(rust_debug::to_string(actual), expected);

    auto end = usize{0};
    for (const auto& token : actual)
    {
        ib::assert_eq(token.span().start(), end);
        end = token.span().end();
    }
    ib::assert_eq(end, input.len());
}

IB_TEST(test_lex_ascii_char)
{
    static constexpr LexCase CASES[] = {
        {".trailing",

            "Token {\n"
            "    kind: Dot,\n"
            "    span: 0..1,\n"
            "}\n",
            "trailing"},
    };
    check(CASES);
}

IB_TEST(test_lex_whitespace)
{
    static constexpr LexCase CASES[] = {
        {" ",

            "Token {\n"
            "    kind: Whitespace,\n"
            "    span: 0..1,\n"
            "}\n",
            ""},
        {" \t  \t  \t ",

            "Token {\n"
            "    kind: Whitespace,\n"
            "    span: 0..9,\n"
            "}\n",
            ""},
        {" \n",

            "Token {\n"
            "    kind: Whitespace,\n"
            "    span: 0..1,\n"
            "}\n",
            "\n"},
        {" #",

            "Token {\n"
            "    kind: Whitespace,\n"
            "    span: 0..1,\n"
            "}\n",
            "#"},
        {" a",

            "Token {\n"
            "    kind: Whitespace,\n"
            "    span: 0..1,\n"
            "}\n",
            "a"},
    };
    check(CASES);
}

IB_TEST(test_lex_comment)
{
    static constexpr LexCase CASES[] = {
        {"#",

            "Token {\n"
            "    kind: Comment,\n"
            "    span: 0..1,\n"
            "}\n",
            ""},
        {"# content",

            "Token {\n"
            "    kind: Comment,\n"
            "    span: 0..9,\n"
            "}\n",
            ""},
        {"# content \n"
         "trailing",

            "Token {\n"
            "    kind: Comment,\n"
            "    span: 0..10,\n"
            "}\n",

            "\n"
            "trailing"},
        {"# content \r\n"
         "trailing",

            "Token {\n"
            "    kind: Comment,\n"
            "    span: 0..10,\n"
            "}\n",

            "\r\n"
            "trailing"},
        {Str{"# content \000continue", 19},

            "Token {\n"
            "    kind: Comment,\n"
            "    span: 0..19,\n"
            "}\n",
            ""},
    };
    check(CASES);
}

IB_TEST(test_lex_crlf)
{
    static constexpr LexCase CASES[] = {
        {"\r\n"
         "trailing",

            "Token {\n"
            "    kind: Newline,\n"
            "    span: 0..2,\n"
            "}\n",
            "trailing"},
        {"\rtrailing",

            "Token {\n"
            "    kind: Newline,\n"
            "    span: 0..1,\n"
            "}\n",
            "trailing"},
    };
    check(CASES);
}

IB_TEST(test_lex_literal_string)
{
    static constexpr LexCase CASES[] = {
        {"''",

            "Token {\n"
            "    kind: LiteralString,\n"
            "    span: 0..2,\n"
            "}\n",
            ""},
        {"''trailing",

            "Token {\n"
            "    kind: LiteralString,\n"
            "    span: 0..2,\n"
            "}\n",
            "trailing"},
        {"'content'trailing",

            "Token {\n"
            "    kind: LiteralString,\n"
            "    span: 0..9,\n"
            "}\n",
            "trailing"},
        {"'content",

            "Token {\n"
            "    kind: LiteralString,\n"
            "    span: 0..8,\n"
            "}\n",
            ""},
        {"'content\n"
         "trailing",

            "Token {\n"
            "    kind: LiteralString,\n"
            "    span: 0..8,\n"
            "}\n",

            "\n"
            "trailing"},
    };
    check(CASES);
}

IB_TEST(test_lex_ml_literal_string)
{
    static constexpr LexCase CASES[] = {
        {"''''''",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..6,\n"
            "}\n",
            ""},
        {"''''''trailing",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..6,\n"
            "}\n",
            "trailing"},
        {"'''content'''trailing",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..13,\n"
            "}\n",
            "trailing"},
        {"'''content",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..10,\n"
            "}\n",
            ""},
        {"'''content'",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..11,\n"
            "}\n",
            ""},
        {"'''content''",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..12,\n"
            "}\n",
            ""},
        {"'''content\n"
         "trailing",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..19,\n"
            "}\n",
            ""},
        {"'''''''trailing",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..7,\n"
            "}\n",
            "trailing"},
        {"''''''''trailing",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..8,\n"
            "}\n",
            "trailing"},
        {"'''''''''trailing",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..8,\n"
            "}\n",
            "'trailing"},
        {"'''''content''''trailing",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..16,\n"
            "}\n",
            "trailing"},
        {"'''''content'''''trailing",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..17,\n"
            "}\n",
            "trailing"},
        {"'''''content''''''trailing",

            "Token {\n"
            "    kind: MlLiteralString,\n"
            "    span: 0..17,\n"
            "}\n",
            "'trailing"},
    };
    check(CASES);
}

IB_TEST(test_lex_basic_string)
{
    static constexpr LexCase CASES[] = {
        {"\"\"",

            "Token {\n"
            "    kind: BasicString,\n"
            "    span: 0..2,\n"
            "}\n",
            ""},
        {"\"\"trailing",

            "Token {\n"
            "    kind: BasicString,\n"
            "    span: 0..2,\n"
            "}\n",
            "trailing"},
        {"\"content\"trailing",

            "Token {\n"
            "    kind: BasicString,\n"
            "    span: 0..9,\n"
            "}\n",
            "trailing"},
        {"\"content",

            "Token {\n"
            "    kind: BasicString,\n"
            "    span: 0..8,\n"
            "}\n",
            ""},
        {"\"content\\ntrailing",

            "Token {\n"
            "    kind: BasicString,\n"
            "    span: 0..18,\n"
            "}\n",
            ""},
    };
    check(CASES);
}

IB_TEST(test_lex_atom)
{
    static constexpr LexCase CASES[] = {
        {"hello",

            "Token {\n"
            "    kind: Atom,\n"
            "    span: 0..5,\n"
            "}\n",
            ""},
        {"hello = world",

            "Token {\n"
            "    kind: Atom,\n"
            "    span: 0..5,\n"
            "}\n",
            " = world"},
        {"1.100e100 ]",

            "Token {\n"
            "    kind: Atom,\n"
            "    span: 0..1,\n"
            "}\n",
            ".100e100 ]"},
        {"a.b.c = 5",

            "Token {\n"
            "    kind: Atom,\n"
            "    span: 0..1,\n"
            "}\n",
            ".b.c = 5"},
        {"true ]",

            "Token {\n"
            "    kind: Atom,\n"
            "    span: 0..4,\n"
            "}\n",
            " ]"},
    };
    check(CASES);
}

IB_TEST(literal_strings)
{
    t("''",

        "[\n"
        "    Token {\n"
        "        kind: LiteralString,\n"
        "        span: 0..2,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 2..2,\n"
        "    },\n"
        "]\n");
    t("''''''",

        "[\n"
        "    Token {\n"
        "        kind: MlLiteralString,\n"
        "        span: 0..6,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 6..6,\n"
        "    },\n"
        "]\n");
    t("'''\n"
      "'''",

        "[\n"
        "    Token {\n"
        "        kind: MlLiteralString,\n"
        "        span: 0..7,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 7..7,\n"
        "    },\n"
        "]\n");
    t("'a'",

        "[\n"
        "    Token {\n"
        "        kind: LiteralString,\n"
        "        span: 0..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 3..3,\n"
        "    },\n"
        "]\n");
    t("'\"a'",

        "[\n"
        "    Token {\n"
        "        kind: LiteralString,\n"
        "        span: 0..4,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 4..4,\n"
        "    },\n"
        "]\n");
    t("''''a'''",

        "[\n"
        "    Token {\n"
        "        kind: MlLiteralString,\n"
        "        span: 0..8,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 8..8,\n"
        "    },\n"
        "]\n");
    t("'''\n"
      "'a\n"
      "'''",

        "[\n"
        "    Token {\n"
        "        kind: MlLiteralString,\n"
        "        span: 0..10,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 10..10,\n"
        "    },\n"
        "]\n");
    t("'''a\n"
      "'a\r\n"
      "'''",

        "[\n"
        "    Token {\n"
        "        kind: MlLiteralString,\n"
        "        span: 0..12,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 12..12,\n"
        "    },\n"
        "]\n");
}

IB_TEST(basic_strings)
{
    t("\"\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..2,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 2..2,\n"
        "    },\n"
        "]\n");
    t("\"\"\"\"\"\"",

        "[\n"
        "    Token {\n"
        "        kind: MlBasicString,\n"
        "        span: 0..6,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 6..6,\n"
        "    },\n"
        "]\n");
    t("\"a\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 3..3,\n"
        "    },\n"
        "]\n");
    t("\"\"\"a\"\"\"",

        "[\n"
        "    Token {\n"
        "        kind: MlBasicString,\n"
        "        span: 0..7,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 7..7,\n"
        "    },\n"
        "]\n");
    t("\"\\t\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..4,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 4..4,\n"
        "    },\n"
        "]\n");
    t("\"\\u0000\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..8,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 8..8,\n"
        "    },\n"
        "]\n");
    t("\"\\U00000000\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..12,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 12..12,\n"
        "    },\n"
        "]\n");
    t("\"\\U000A0000\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..12,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 12..12,\n"
        "    },\n"
        "]\n");
    t("\"\\\\t\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..5,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 5..5,\n"
        "    },\n"
        "]\n");
    t("\"\t\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 3..3,\n"
        "    },\n"
        "]\n");
    t("\"\"\"\n"
      "\t\"\"\"",

        "[\n"
        "    Token {\n"
        "        kind: MlBasicString,\n"
        "        span: 0..8,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 8..8,\n"
        "    },\n"
        "]\n");
    t("\"\"\"\\\n"
      "\"\"\"",

        "[\n"
        "    Token {\n"
        "        kind: MlBasicString,\n"
        "        span: 0..8,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 8..8,\n"
        "    },\n"
        "]\n");
    t("\"\"\"\\\n"
      "     \t   \t  \\\r\n"
      "  \t \n"
      "  \t \r\n"
      "\"\"\"",

        "[\n"
        "    Token {\n"
        "        kind: MlBasicString,\n"
        "        span: 0..34,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 34..34,\n"
        "    },\n"
        "]\n");
    t("\"\\r\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..4,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 4..4,\n"
        "    },\n"
        "]\n");
    t("\"\\n\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..4,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 4..4,\n"
        "    },\n"
        "]\n");
    t("\"\\b\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..4,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 4..4,\n"
        "    },\n"
        "]\n");
    t("\"a\\fa\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..6,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 6..6,\n"
        "    },\n"
        "]\n");
    t("\"\\\"a\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..5,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 5..5,\n"
        "    },\n"
        "]\n");
    t("\"\"\"\n"
      "a\"\"\"",

        "[\n"
        "    Token {\n"
        "        kind: MlBasicString,\n"
        "        span: 0..8,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 8..8,\n"
        "    },\n"
        "]\n");
    t("\"\"\"\n"
      "\"\"\"",

        "[\n"
        "    Token {\n"
        "        kind: MlBasicString,\n"
        "        span: 0..7,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 7..7,\n"
        "    },\n"
        "]\n");
    t("\"\"\"a\\\"\"\"b\"\"\"",

        "[\n"
        "    Token {\n"
        "        kind: MlBasicString,\n"
        "        span: 0..12,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 12..12,\n"
        "    },\n"
        "]\n");
    t("\"\\a",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 3..3,\n"
        "    },\n"
        "]\n");
    t("\"\\\n",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..2,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Newline,\n"
        "        span: 2..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 3..3,\n"
        "    },\n"
        "]\n");
    t("\"\\\r\n",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Newline,\n"
        "        span: 3..4,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 4..4,\n"
        "    },\n"
        "]\n");
    t("\"\\",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..2,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 2..2,\n"
        "    },\n"
        "]\n");
    t(Str{"\"\000", 2},

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..2,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 2..2,\n"
        "    },\n"
        "]\n");
    t("\"\\U00\"",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..6,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 6..6,\n"
        "    },\n"
        "]\n");
    t("\"\\U00",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..5,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 5..5,\n"
        "    },\n"
        "]\n");
    t("\"\\uD800",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..7,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 7..7,\n"
        "    },\n"
        "]\n");
    t("\"\\UFFFFFFFF",

        "[\n"
        "    Token {\n"
        "        kind: BasicString,\n"
        "        span: 0..11,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 11..11,\n"
        "    },\n"
        "]\n");
}

IB_TEST(keylike)
{
    t("foo",

        "[\n"
        "    Token {\n"
        "        kind: Atom,\n"
        "        span: 0..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 3..3,\n"
        "    },\n"
        "]\n");
    t("0bar",

        "[\n"
        "    Token {\n"
        "        kind: Atom,\n"
        "        span: 0..4,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 4..4,\n"
        "    },\n"
        "]\n");
    t("bar0",

        "[\n"
        "    Token {\n"
        "        kind: Atom,\n"
        "        span: 0..4,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 4..4,\n"
        "    },\n"
        "]\n");
    t("1234",

        "[\n"
        "    Token {\n"
        "        kind: Atom,\n"
        "        span: 0..4,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 4..4,\n"
        "    },\n"
        "]\n");
    t("a-b",

        "[\n"
        "    Token {\n"
        "        kind: Atom,\n"
        "        span: 0..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 3..3,\n"
        "    },\n"
        "]\n");
    t("a_B",

        "[\n"
        "    Token {\n"
        "        kind: Atom,\n"
        "        span: 0..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 3..3,\n"
        "    },\n"
        "]\n");
    t("-_-",

        "[\n"
        "    Token {\n"
        "        kind: Atom,\n"
        "        span: 0..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 3..3,\n"
        "    },\n"
        "]\n");
    t("___",

        "[\n"
        "    Token {\n"
        "        kind: Atom,\n"
        "        span: 0..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 3..3,\n"
        "    },\n"
        "]\n");
}

IB_TEST(all)
{
    t(" a ",

        "[\n"
        "    Token {\n"
        "        kind: Whitespace,\n"
        "        span: 0..1,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Atom,\n"
        "        span: 1..2,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Whitespace,\n"
        "        span: 2..3,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 3..3,\n"
        "    },\n"
        "]\n");
    t(" a\t [[]] \t [] {} , . =\n"
      "# foo \r\n"
      "#foo \n"
      " ",

        "[\n"
        "    Token {\n"
        "        kind: Whitespace,\n"
        "        span: 0..1,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Atom,\n"
        "        span: 1..2,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Whitespace,\n"
        "        span: 2..4,\n"
        "    },\n"
        "    Token {\n"
        "        kind: LeftSquareBracket,\n"
        "        span: 4..5,\n"
        "    },\n"
        "    Token {\n"
        "        kind: LeftSquareBracket,\n"
        "        span: 5..6,\n"
        "    },\n"
        "    Token {\n"
        "        kind: RightSquareBracket,\n"
        "        span: 6..7,\n"
        "    },\n"
        "    Token {\n"
        "        kind: RightSquareBracket,\n"
        "        span: 7..8,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Whitespace,\n"
        "        span: 8..11,\n"
        "    },\n"
        "    Token {\n"
        "        kind: LeftSquareBracket,\n"
        "        span: 11..12,\n"
        "    },\n"
        "    Token {\n"
        "        kind: RightSquareBracket,\n"
        "        span: 12..13,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Whitespace,\n"
        "        span: 13..14,\n"
        "    },\n"
        "    Token {\n"
        "        kind: LeftCurlyBracket,\n"
        "        span: 14..15,\n"
        "    },\n"
        "    Token {\n"
        "        kind: RightCurlyBracket,\n"
        "        span: 15..16,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Whitespace,\n"
        "        span: 16..17,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Comma,\n"
        "        span: 17..18,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Whitespace,\n"
        "        span: 18..19,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Dot,\n"
        "        span: 19..20,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Whitespace,\n"
        "        span: 20..21,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Equals,\n"
        "        span: 21..22,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Newline,\n"
        "        span: 22..23,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Comment,\n"
        "        span: 23..29,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Newline,\n"
        "        span: 29..31,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Comment,\n"
        "        span: 31..36,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Newline,\n"
        "        span: 36..37,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Whitespace,\n"
        "        span: 37..38,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 38..38,\n"
        "    },\n"
        "]\n");
}

IB_TEST(bare_cr_bad)
{
    t("\r",

        "[\n"
        "    Token {\n"
        "        kind: Newline,\n"
        "        span: 0..1,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 1..1,\n"
        "    },\n"
        "]\n");
    t("'\n",

        "[\n"
        "    Token {\n"
        "        kind: LiteralString,\n"
        "        span: 0..1,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Newline,\n"
        "        span: 1..2,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 2..2,\n"
        "    },\n"
        "]\n");
    t(Str{"'\000", 2},

        "[\n"
        "    Token {\n"
        "        kind: LiteralString,\n"
        "        span: 0..2,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 2..2,\n"
        "    },\n"
        "]\n");
    t("'",

        "[\n"
        "    Token {\n"
        "        kind: LiteralString,\n"
        "        span: 0..1,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 1..1,\n"
        "    },\n"
        "]\n");
    t(Str{"\000", 1},

        "[\n"
        "    Token {\n"
        "        kind: Atom,\n"
        "        span: 0..1,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 1..1,\n"
        "    },\n"
        "]\n");
}

IB_TEST(bad_comment)
{
    t(Str{"#\000", 2},

        "[\n"
        "    Token {\n"
        "        kind: Comment,\n"
        "        span: 0..2,\n"
        "    },\n"
        "    Token {\n"
        "        kind: Eof,\n"
        "        span: 2..2,\n"
        "    },\n"
        "]\n");
}

}  // namespace ib::toml_parser::test
