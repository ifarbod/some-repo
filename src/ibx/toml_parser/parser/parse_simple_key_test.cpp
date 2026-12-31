// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/tests/testsuite/parse_simple_key.rs to the ib standard library (no
// STL). See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_parser/event_results.hpp"

namespace ib::toml_parser::test
{

static void t(Str input, Str snapshot)
{
    test::check_events(toml_parser::parse_simple_key, input, snapshot);
}

IB_TEST(simple_key_empty)
{
    t("", "testsuite__parse_simple_key__simple_key_empty.txt");
}

IB_TEST(simple_key_unquoted_ascii)
{
    t("a", "testsuite__parse_simple_key__simple_key_unquoted_ascii.txt");
}

IB_TEST(simple_key_string)
{
    t("\"hello\\n \"", "testsuite__parse_simple_key__simple_key_string.txt");
}

IB_TEST(simple_key_string_literal)
{
    t("'hello\\n '", "testsuite__parse_simple_key__simple_key_string_literal.txt");
}

}  // namespace ib::toml_parser::test
