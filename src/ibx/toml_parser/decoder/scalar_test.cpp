// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/decoder/scalar.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_parser.hpp"

namespace ib::toml_parser::test
{

IB_TEST(many_redundant_signs)
{
    auto input = String{};
    for (auto i = 0; i < 5000; ++i)
    {
        input.push_str("-");
    }
    input.push_str("1");

    auto error = Vec<ParseError>{};
    auto output = CowStr{};
    IB_DISCARD((Raw{input.as_str(), {}, {}}.decode_scalar(output, error)));
    ib::assert_eq(error.len(), usize{4999});
}

IB_TEST(borrowed_unless_changed)
{
    const auto decode = [](Str input) -> CowStr
    {
        auto ignored = Ignore{};
        auto output = CowStr{};
        const auto source = Source{input};
        const auto token = source.lex().next().unwrap();
        IB_DISCARD(source.get(token).unwrap().decode_scalar(output, ignored));
        return output;
    };
    ib::assert_eq(decode("'abc'").is_borrowed(), true);
    ib::assert_eq(decode("\"abc\"").is_borrowed(), true);
    ib::assert_eq(decode("1234").is_borrowed(), true);
    ib::assert_eq(!decode("\"a\\tc\"").is_borrowed(), true);
    ib::assert_eq(!decode("1_234").is_borrowed(), true);
    ib::assert_eq(decode("1_234").as_str(), "1234");
}

IB_TEST(str_builder_needs_contiguous_source)
{
    const auto decode = [](Str input, Str expected) -> usize
    {
        auto error = Vec<ParseError>{};
        auto output = Str{};
        IB_DISCARD((Raw{input, {}, {}}.decode_scalar(output, error)));
        ib::assert_eq(output, expected);
        return error.len();
    };
    ib::assert_eq(decode("1234", "1234"), usize{0});
    ib::assert_eq(decode("1_234", "1"), usize{1});
}

}  // namespace ib::toml_parser::test
