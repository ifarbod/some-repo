// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/parser/event.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_parser.hpp"

namespace ib::toml_parser::test
{

static void assert_final_depth(Str input, u32 max_depth, i64 expected)
{
    auto ignored = Ignore{};
    auto guard = RecursionGuard{ignored, max_depth};
    toml_parser::parse_document(*Source{input}.lex().into_vec(), guard, ignored);
    ib::assert_eq(guard.depth(), expected);
}

IB_TEST(recursion_depth)
{
    // after a rejected value that is closed
    assert_final_depth("v=[[]]", 0, 0);
    assert_final_depth("v={a={}}", 0, 0);
    // after a rejected value at the end of the input
    assert_final_depth("v=[", 0, 1);
    assert_final_depth("v={", 0, 1);
    // after an unexpected value at the end of the input
    assert_final_depth("v={[", 1, 0);
    assert_final_depth("v={{", 1, 0);
    // where a key is expected
    assert_final_depth("v={[] a=[1]}", 1, 0);
    assert_final_depth("v={{} a={b=1}}", 1, 0);
    // where a comma is expected
    assert_final_depth("v={a=1 []}", 1, 0);
    assert_final_depth("v={a=1 {}}", 1, 0);
}

IB_TEST(receivers)
{
    struct Keys
    {
        usize keys = 0;
        usize arrays = 0;

        void simple_key(Span, Option<Encoding>, Dyn<ErrorSink>) { keys += 1; }

        auto array_open(Span, Dyn<ErrorSink>) -> bool
        {
            arrays += 1;
            return false;
        }
    };

    const auto tokens = Source{"a.b = [[1], 2]\nc = 3 # d\n"}.lex().into_vec();
    auto error = Option<ParseError>{};

    // the functions that are missing do nothing, and what is in an array that is refused is an error event
    auto keys = Keys{};
    toml_parser::parse_document(*tokens, keys, error);
    ib::assert_eq(keys.keys, usize{3});
    ib::assert_eq(keys.arrays, usize{1});

    auto count = usize{0};
    auto closure = [&](const Event& event) { count += event.kind() == EventKind::Scalar ? 1U : 0U; };
    toml_parser::parse_document(*tokens, closure, error);
    ib::assert_eq(count, usize{3});
    ib::assert_eq(error.is_none(), true);
}

IB_TEST(validate_whitespace)
{
    const auto source = Source{"a = 1 # \x01\r"};
    auto ignored = Ignore{};
    auto error = Vec<ParseError>{};
    auto receiver = ValidateWhitespace{ignored, source};
    toml_parser::parse_document(*source.lex().into_vec(), receiver, error);
    ib::assert_eq(error.len(), usize{2});
    ib::assert_eq(error[0].description(), "invalid comment character");
    ib::assert_eq(*error[0].unexpected(), Span{8, 8});
    ib::assert_eq(error[1].description(), "carriage return must be followed by newline");
}

IB_TEST(debug_log)
{
    const auto source = Source{"[a]\nb.c = [1, }"};
    auto out = String{};
    auto log = DebugLog{out};
    auto ignored = Ignore{};
    auto receiver = DebugEventReceiver{ignored, log};
    auto error = DebugErrorSink{ignored, log};
    toml_parser::parse_document(*source.lex().into_vec(), receiver, error);
    ib::assert_eq(out, "[: Some(0..1)\n"
                       " <key>: Some(1..2)\n"
                       "]: Some(2..3)\n"
                       "<newline>: Some(3..4)\n"
                       "<key>: Some(4..5)\n"
                       ".: Some(5..6)\n"
                       "<key>: Some(6..7)\n"
                       "<whitespace>: Some(7..8)\n"
                       "=: Some(8..9)\n"
                       "<whitespace>: Some(9..10)\n"
                       "[: Some(10..11)\n"
                       " <scalar>: Some(11..12)\n"
                       " ,: Some(12..13)\n"
                       " <whitespace>: Some(13..14)\n"
                       " ParseError { context: Some(14..15), description: \"missing inline table opening\", "
                       "expected: Some([Literal(\"{\")]), unexpected: Some(14..14) }: Some(14..14)\n"
                       " {: Some(14..14)\n"
                       " }: Some(14..15)\n"
                       " ParseError { context: Some(10..11), description: \"unclosed array\", "
                       "expected: Some([Literal(\"]\")]), unexpected: Some(15..15) }: Some(15..15)\n"
                       "]: Some(15..15)\n");
}

}  // namespace ib::toml_parser::test
