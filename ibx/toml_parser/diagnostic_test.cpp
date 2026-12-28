// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/{toml_edit/src/error.rs,toml/src/de/error.rs} to the ib standard library (no
// STL). See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_parser/diagnostic.hpp"

namespace ib::toml_parser::test::translate_position
{

/// the line and the column are counted from 1 in the error
static void check(Str input, usize index, usize line, usize column)
{
    auto error = Diagnostic::custom(String::from("message"), Range<usize>{index, index});
    error.set_input(Option<Str>{input});
    const auto actual = string::format("{}", error);
    const auto expected = string::format("TOML parse error at line {}, column {}\n", line + 1, column + 1);
    ib::assert_(actual.as_str().starts_with(expected.as_str()), "{}: {}", expected, actual);
}

IB_TEST(empty)
{
    check("", 0, 0, 0);
}

IB_TEST(start)
{
    check("Hello", 0, 0, 0);
}

IB_TEST(end)
{
    check("Hello", 4, 0, 4);
}

IB_TEST(after)
{
    check("Hello", 5, 0, 5);
}

IB_TEST(first_line)
{
    check("Hello\nWorld\n", 2, 0, 2);
}

IB_TEST(end_of_line)
{
    check("Hello\nWorld\n", 5, 0, 5);
}

IB_TEST(start_of_second_line)
{
    check("Hello\nWorld\n", 6, 1, 0);
}

IB_TEST(second_line)
{
    check("Hello\nWorld\n", 8, 1, 2);
}

}  // namespace ib::toml_parser::test::translate_position
