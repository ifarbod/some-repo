// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/tests/testsuite/parse_document.rs to the ib standard library (no
// STL). See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_parser/event_results.hpp"

namespace ib::toml_parser::test
{

static void t(Str input, Str snapshot)
{
    test::check_events(toml_parser::parse_document, input, snapshot);
}

IB_TEST(document_empty)
{
    t("", "testsuite__parse_document__document_empty.txt");
}

IB_TEST(document_ws)
{
    t("  ", "testsuite__parse_document__document_ws.txt");
}

IB_TEST(document_key_string)
{
    t("hello.world = \"a\"\n", "testsuite__parse_document__document_key_string.txt");
}

IB_TEST(document_key_string_comment)
{
    t(" hello = 'darkness' # my old friend\n", "testsuite__parse_document__document_key_string_comment.txt");
}

IB_TEST(document_key_ws)
{
    t(" hello . darkness . my = 'old friend'\n", "testsuite__parse_document__document_key_ws.txt");
}

IB_TEST(document_table)
{
    t("[parent . child]\n"
      "key = \"value\"\n",
        "testsuite__parse_document__document_table.txt");
}

IB_TEST(document_table_missing_key)
{
    t("[]\n"
      "key = \"value\"\n",
        "testsuite__parse_document__document_table_missing_key.txt");
}

IB_TEST(document_table_dot)
{
    t("[ . ]\n"
      "key = \"value\"\n",
        "testsuite__parse_document__document_table_dot.txt");
}

IB_TEST(document_table_dot_dot)
{
    t("[ . . ]\n"
      "key = \"value\"\n",
        "testsuite__parse_document__document_table_dot_dot.txt");
}

IB_TEST(document_table_dot_key)
{
    t("[ . table ]\n"
      "key = \"value\"\n",
        "testsuite__parse_document__document_table_dot_key.txt");
}

IB_TEST(document_table_dot_dot_key)
{
    t("[ . table ]\n"
      "key = \"value\"\n",
        "testsuite__parse_document__document_table_dot_dot_key.txt");
}

IB_TEST(document_table_key_dot)
{
    t("[ table . ]\n"
      "key = \"value\"\n",
        "testsuite__parse_document__document_table_key_dot.txt");
}

IB_TEST(document_table_key_dot_dot)
{
    t("[ table . . ]\n"
      "key = \"value\"\n",
        "testsuite__parse_document__document_table_key_dot_dot.txt");
}

IB_TEST(document_table_key_dot_dot_key)
{
    t("[ table . . table ]\n"
      "key = \"value\"\n",
        "testsuite__parse_document__document_table_key_dot_dot_key.txt");
}

IB_TEST(document_missing_key)
{
    t("\n"
      " = \"value\"\n",
        "testsuite__parse_document__document_missing_key.txt");
}

IB_TEST(document_dot)
{
    t("\n"
      " . = \"value\"\n",
        "testsuite__parse_document__document_dot.txt");
}

IB_TEST(document_dot_dot)
{
    t("\n"
      " . . = \"value\"\n",
        "testsuite__parse_document__document_dot_dot.txt");
}

IB_TEST(document_dot_key)
{
    t("\n"
      " . key = \"value\"\n",
        "testsuite__parse_document__document_dot_key.txt");
}

IB_TEST(document_dot_dot_key)
{
    t("\n"
      " . . key = \"value\"\n",
        "testsuite__parse_document__document_dot_dot_key.txt");
}

IB_TEST(document_key_dot)
{
    t("\n"
      "key . = \"value\"\n",
        "testsuite__parse_document__document_key_dot.txt");
}

IB_TEST(document_key_dot_dot)
{
    t("\n"
      "key . . = \"value\"\n",
        "testsuite__parse_document__document_key_dot_dot.txt");
}

IB_TEST(document_key_dot_dot_key)
{
    t("\n"
      "key . . key = \"value\"\n",
        "testsuite__parse_document__document_key_dot_dot_key.txt");
}

IB_TEST(document_inline_table_missing_key)
{
    t("\n"
      "parent = { = \"value\" }\n",
        "testsuite__parse_document__document_inline_table_missing_key.txt");
}

IB_TEST(document_inline_table_dot)
{
    t("\n"
      "parent = { . = \"value\" }\n",
        "testsuite__parse_document__document_inline_table_dot.txt");
}

IB_TEST(document_inline_table_dot_dot)
{
    t("\n"
      "parent = { . . = \"value\" }\n",
        "testsuite__parse_document__document_inline_table_dot_dot.txt");
}

IB_TEST(document_inline_table_dot_key)
{
    t("\n"
      "parent = { . key = \"value\" }\n",
        "testsuite__parse_document__document_inline_table_dot_key.txt");
}

IB_TEST(document_inline_table_dot_dot_key)
{
    t("\n"
      "parent = { . . key = \"value\" }\n",
        "testsuite__parse_document__document_inline_table_dot_dot_key.txt");
}

IB_TEST(document_inline_table_key_dot)
{
    t("\n"
      "parent = { key . = \"value\" }\n",
        "testsuite__parse_document__document_inline_table_key_dot.txt");
}

IB_TEST(document_inline_table_key_dot_dot)
{
    t("\n"
      "parent = { key . . = \"value\" }\n",
        "testsuite__parse_document__document_inline_table_key_dot_dot.txt");
}

IB_TEST(document_inline_table_key_dot_dot_key)
{
    t("\n"
      "parent = { key . . key = \"value\" }\n",
        "testsuite__parse_document__document_inline_table_key_dot_dot_key.txt");
}

IB_TEST(document_key_datetime)
{
    t("foo = 1979-05-27 # Comment\n", "testsuite__parse_document__document_key_datetime.txt");
}

IB_TEST(document_bom)
{
    t("\357\273\277\n"
      "[package]\n"
      "name = \"foo\"\n"
      "version = \"0.0.1\"\n"
      "authors = []\n",
        "testsuite__parse_document__document_bom.txt");
}

IB_TEST(document_complex)
{
    t("\n"
      "# This is a TOML document.\n"
      "\n"
      "title = \"TOML Example\"\n"
      "\n"
      "    [owner]\n"
      "    name = \"Tom Preston-Werner\"\n"
      "    dob = 1979-05-27T07:32:00-08:00 # First class dates\n"
      "\n"
      "    [database]\n"
      "    server = \"192.168.1.1\"\n"
      "    ports = [ 8001, 8001, 8002 ]\n"
      "    connection_max = 5000\n"
      "    enabled = true\n"
      "\n"
      "    [servers]\n"
      "\n"
      "    # Indentation (tabs and/or spaces) is allowed but not required\n"
      "[servers.alpha]\n"
      "    ip = \"10.0.0.1\"\n"
      "    dc = \"eqdc10\"\n"
      "\n"
      "    [servers.beta]\n"
      "    ip = \"10.0.0.2\"\n"
      "    dc = \"eqdc10\"\n"
      "\n"
      "    [clients]\n"
      "    data = [ [\"gamma\", \"delta\"], [1, 2] ]\n"
      "\n"
      "    # Line breaks are OK when inside arrays\n"
      "hosts = [\n"
      "    \"alpha\",\n"
      "    \"omega\"\n"
      "]\n"
      "\n"
      "   'some.weird .stuff'   =  \"\"\"\n"
      "                         like\n"
      "                         that\n"
      "                      #   \"\"\" # this broke my syntax highlighting\n"
      "   \" also. like \" = '''\n"
      "that\n"
      "'''\n"
      "   double = 2e39 # this number looks familiar\n"
      "# trailing comment",
        "testsuite__parse_document__document_complex.txt");
}

IB_TEST(document_invalid)
{
    t(" hello = 'darkness' # my old friend\n"
      "$",
        "testsuite__parse_document__document_invalid.txt");
}

IB_TEST(document_invalid_comment)
{
    t(Str{" hello = 'darkness' # my old\000 friend\n", 37}, "testsuite__parse_document__document_invalid_comment.txt");
}

IB_TEST(document_invalid_cr)
{
    t(" hello = 'darkness' # my old friend\r", "testsuite__parse_document__document_invalid_cr.txt");
}

IB_TEST(dotted_key_at_zero_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 0};
            toml_parser::parse_document(tokens, guard, error);
        },
        "a.b=1", "testsuite__parse_document__dotted_key_at_zero_limit.txt");
}

IB_TEST(dotted_key_within_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 2};
            toml_parser::parse_document(tokens, guard, error);
        },
        "a . 'b.c' . d=1", "testsuite__parse_document__dotted_key_within_recursion_limit.txt");
}

IB_TEST(dotted_key_outside_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 1};
            toml_parser::parse_document(tokens, guard, error);
        },

        "a . b . long.d=1\n"
        "x.y=2",
        "testsuite__parse_document__dotted_key_outside_recursion_limit.txt");
}

IB_TEST(dotted_key_table_header_outside_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 1};
            toml_parser::parse_document(tokens, guard, error);
        },

        "[a.b.c]\n"
        "x.y=1",
        "testsuite__parse_document__dotted_key_table_header_outside_recursion_limit.txt");
}

IB_TEST(dotted_key_array_table_header_outside_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 1};
            toml_parser::parse_document(tokens, guard, error);
        },

        "[[a.b.c]]\n"
        "[x.y]",
        "testsuite__parse_document__dotted_key_array_table_header_outside_recursion_limit.txt");
}

IB_TEST(dotted_key_inline_table_outside_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 1};
            toml_parser::parse_document(tokens, guard, error);
        },
        "v={a.b.c=1,x.y=2}", "testsuite__parse_document__dotted_key_inline_table_outside_recursion_limit.txt");
}

IB_TEST(table_header_after_malformed_inline_dotted_key_at_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 1};
            toml_parser::parse_document(tokens, guard, error);
        },

        "x = { a.a, b }\n"
        "[c]\n",
        "testsuite__parse_document__table_header_after_malformed_inline_dotted_key_at_recursion_limit.txt");
}

IB_TEST(inline_table_within_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 2};
            toml_parser::parse_document(tokens, guard, error);
        },

        "\n"
        "key = { a = { b = 1 } }\n"
        "after = [10]\n",
        "testsuite__parse_document__inline_table_within_recursion_limit.txt");
}

IB_TEST(inline_table_outside_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 2};
            toml_parser::parse_document(tokens, guard, error);
        },

        "\n"
        "key = { a = { b = { c = { d = 1 } } } }\n"
        "after = [10]\n",
        "testsuite__parse_document__inline_table_outside_recursion_limit.txt");
}

IB_TEST(array_within_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 2};
            toml_parser::parse_document(tokens, guard, error);
        },

        "\n"
        "key = [[1]]\n"
        "after = [10]\n",
        "testsuite__parse_document__array_within_recursion_limit.txt");
}

IB_TEST(array_outside_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 2};
            toml_parser::parse_document(tokens, guard, error);
        },

        "\n"
        "key = [[[[1]]]]\n"
        "after = [10]\n",
        "testsuite__parse_document__array_outside_recursion_limit.txt");
}

IB_TEST(array_and_inline_table_within_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 2};
            toml_parser::parse_document(tokens, guard, error);
        },

        "\n"
        "key = [{ a = 1 }]\n"
        "after = [10]\n",
        "testsuite__parse_document__array_and_inline_table_within_recursion_limit.txt");
}

IB_TEST(array_and_inline_table_outside_recursion_limit)
{
    test::check_events(
        [](Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        {
            auto guard = RecursionGuard{receiver, 2};
            toml_parser::parse_document(tokens, guard, error);
        },

        "\n"
        "key = [{ a = [{ b = [{ c = 1 }] }] }]\n"
        "after = [10]\n",
        "testsuite__parse_document__array_and_inline_table_outside_recursion_limit.txt");
}

IB_TEST(hex_with_spaces)
{
    t("\n"
      "v=0x _\n",
        "testsuite__parse_document__hex_with_spaces.txt");
}

IB_TEST(hex_with_bad_chars)
{
    t("\n"
      "v=0xz_\n",
        "testsuite__parse_document__hex_with_bad_chars.txt");
}

IB_TEST(float_with_bad_underscore)
{
    t("\n"
      "v=1_.2\n",
        "testsuite__parse_document__float_with_bad_underscore.txt");
}

IB_TEST(many_extra_equals)
{
    // a long run of `=` does not cause a stack overflow
    auto input = String::from("v");
    for (auto i = 0; i < 5000; ++i)
    {
        input.push_str("=");
    }
    input.push_str("1\n");

    auto actual = EventResults{input.as_str()};
    toml_parser::parse_document(*Source{input.as_str()}.lex().into_vec(), actual.events, actual.errors);
    ib::assert_eq(actual.errors.is_empty(), false);
}

}  // namespace ib::toml_parser::test
