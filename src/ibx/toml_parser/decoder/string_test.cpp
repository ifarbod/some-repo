// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/decoder/string.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_parser/decoder/decode.hpp"
#include "toml_parser/rust_debug.hpp"

namespace ib::toml_parser::test
{

struct DecodeCase
{
    Str input;
    Str expected;
    Str expected_error;
};

static void check(void (*decode)(const Raw&, Dyn<StringBuilder>, Dyn<ErrorSink>), Option<Encoding> encoding,
    Slice<const DecodeCase> cases)
{
    for (const auto& c : cases)
    {
        auto error = Vec<ParseError>{};
        auto actual = CowStr{};
        decode(Raw{c.input, encoding, {}}, actual, error);
        ib::assert_eq(actual.as_str(), c.expected);
        ib::assert_eq(rust_debug::to_string(error), c.expected_error);
    }
}

IB_TEST(literal_string)
{
    static constexpr DecodeCase CASES[] = {
        {"'C:\\Users\\nodejs\\templates'", "C:\\Users\\nodejs\\templates", "[]\n"},
        {"'\\\\ServerX\\admin$\\system32\\'", "\\\\ServerX\\admin$\\system32\\", "[]\n"},
        {"'Tom \"Dubs\" Preston-Werner'", "Tom \"Dubs\" Preston-Werner", "[]\n"},
        {"'<\\i\\c*\\s*>'", "<\\i\\c*\\s*>", "[]\n"},
    };
    check(detail::decode_literal_string, Encoding::LiteralString, CASES);
}

IB_TEST(ml_literal_string)
{
    static constexpr DecodeCase CASES[] = {
        {"'''I [dw]on't need \\d{2} apples'''", "I [dw]on't need \\d{2} apples", "[]\n"},
        {"''''one_quote''''", "'one_quote'", "[]\n"},
        {"'''\n"
         "The first newline is\n"
         "trimmed in raw strings.\n"
         "   All other whitespace\n"
         "   is preserved.\n"
         "'''",

            "The first newline is\n"
            "trimmed in raw strings.\n"
            "   All other whitespace\n"
            "   is preserved.\n",
            "[]\n"},
    };
    check(detail::decode_ml_literal_string, Encoding::MlLiteralString, CASES);
}

IB_TEST(basic_string)
{
    static constexpr DecodeCase CASES[] = {
        {"\"\"", "", "[]\n"},
        {"\"content\\\"trailing\"", "content\"trailing", "[]\n"},
        {"\"content\\\"", "content\\",

            "[\n"
            "    ParseError {\n"
            "        context: Some(\n"
            "            0..10,\n"
            "        ),\n"
            "        description: \"missing escaped value\",\n"
            "        expected: Some(\n"
            "            [\n"
            "                Literal(\n"
            "                    \"b\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"e\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"f\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"n\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"r\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"\\\\\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"\\\"\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"x\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"u\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"U\",\n"
            "                ),\n"
            "            ],\n"
            "        ),\n"
            "        unexpected: Some(\n"
            "            9..9,\n"
            "        ),\n"
            "    },\n"
            "]\n"},
        {"\"content\n"
         "trailing\"",

            "content\n"
            "trailing",

            "[\n"
            "    ParseError {\n"
            "        context: Some(\n"
            "            0..18,\n"
            "        ),\n"
            "        description: \"invalid basic string\",\n"
            "        expected: Some(\n"
            "            [\n"
            "                Description(\n"
            "                    \"non-double-quote visible characters\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"\\\\\",\n"
            "                ),\n"
            "            ],\n"
            "        ),\n"
            "        unexpected: Some(\n"
            "            8..9,\n"
            "        ),\n"
            "    },\n"
            "]\n"},
        {"\"I'm a string. \\\"You can quote me\\\". Name\\tJos\\u00E9\\nLocation\\tSF. \\U0002070E\"",

            "I'm a string. \"You can quote me\". Name\tJos\303\251\n"
            "Location\tSF. \360\240\234\216",
            "[]\n"},
    };
    check(detail::decode_basic_string, Encoding::BasicString, CASES);
}

IB_TEST(ml_basic_string)
{
    static constexpr DecodeCase CASES[] = {
        {"\"\"\"\n"
         "Roses are red\n"
         "Violets are blue\"\"\"",

            "Roses are red\n"
            "Violets are blue",
            "[]\n"},
        {"\"\"\" \\\"\"\" \"\"\"", " \"\"\" ", "[]\n"},
        {"\"\"\" \\\\\"\"\"", " \\", "[]\n"},
        {"\"\"\"\n"
         "The quick brown \\\n"
         "\n"
         "\n"
         "  fox jumps over \\\n"
         "    the lazy dog.\"\"\"",
            "The quick brown fox jumps over the lazy dog.", "[]\n"},
        {"\"\"\"\\\n"
         "       The quick brown \\\n"
         "       fox jumps over \\\n"
         "       the lazy dog.\\\n"
         "       \"\"\"",
            "The quick brown fox jumps over the lazy dog.", "[]\n"},
        {"\"\"\"\\\n"
         "       \"\"\"",
            "", "[]\n"},
        {"\"\"\"\n"
         "\\\n"
         "  \\\n"
         "\"\"\"",
            "", "[]\n"},
        {"\"\"\"  \"\"", "  \"\"",

            "[\n"
            "    ParseError {\n"
            "        context: Some(\n"
            "            0..7,\n"
            "        ),\n"
            "        description: \"invalid multi-line basic string\",\n"
            "        expected: Some(\n"
            "            [\n"
            "                Literal(\n"
            "                    \"\\\"\",\n"
            "                ),\n"
            "            ],\n"
            "        ),\n"
            "        unexpected: Some(\n"
            "            7..7,\n"
            "        ),\n"
            "    },\n"
            "]\n"},
        {"\"\"\"  \\\"\"\"", "  \\",

            "[\n"
            "    ParseError {\n"
            "        context: Some(\n"
            "            0..9,\n"
            "        ),\n"
            "        description: \"missing escaped value\",\n"
            "        expected: Some(\n"
            "            [\n"
            "                Literal(\n"
            "                    \"b\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"e\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"f\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"n\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"r\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"\\\\\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"\\\"\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"x\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"u\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"U\",\n"
            "                ),\n"
            "            ],\n"
            "        ),\n"
            "        unexpected: Some(\n"
            "            6..6,\n"
            "        ),\n"
            "    },\n"
            "]\n"},
    };
    check(detail::decode_ml_basic_string, Encoding::MlBasicString, CASES);
}

IB_TEST(unquoted_keys)
{
    static constexpr DecodeCase CASES[] = {
        {"a", "a", "[]\n"},
        {"hello", "hello", "[]\n"},
        {"-", "-", "[]\n"},
        {"_", "_", "[]\n"},
        {"-hello-world-", "-hello-world-", "[]\n"},
        {"_hello_world_", "_hello_world_", "[]\n"},
        {"", "",

            "[\n"
            "    ParseError {\n"
            "        context: Some(\n"
            "            0..0,\n"
            "        ),\n"
            "        description: \"unquoted keys cannot be empty\",\n"
            "        expected: Some(\n"
            "            [\n"
            "                Description(\n"
            "                    \"letters\",\n"
            "                ),\n"
            "                Description(\n"
            "                    \"numbers\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"-\",\n"
            "                ),\n"
            "                Literal(\n"
            "                    \"_\",\n"
            "                ),\n"
            "            ],\n"
            "        ),\n"
            "        unexpected: Some(\n"
            "            0..0,\n"
            "        ),\n"
            "    },\n"
            "]\n"},
    };
    check(detail::decode_unquoted_key, {}, CASES);
}

}  // namespace ib::toml_parser::test
