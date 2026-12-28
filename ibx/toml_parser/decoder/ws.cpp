// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/decoder/ws.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_parser/decoder/decode.hpp"

namespace ib::toml_parser::detail
{

// tab, visible ASCII, and the bytes of anything that is not ASCII
static constexpr auto NON_EOL = ByteSet{}.with('\t').with(0x20, 0x7E).with(0x80, 0xFF);

static constexpr Expected COMMENT_START[] = {Expected::literal("#")};
static constexpr Expected PRINTABLE[] = {Expected::description("printable characters")};
static constexpr Expected NEWLINE[] = {Expected::literal("\n")};

void decode_comment(const Raw& raw, Dyn<ErrorSink> error)
{
    const auto s = raw.as_str();
    if (s[0] != '#')
    {
        error.report_error(ParseError{"missing comment start"}
                .with_context(Span{0, s.len()})
                .with_expected(COMMENT_START)
                .with_unexpected(Span{0, 0}));
    }

    for (auto i = NON_EOL.prefix_len(s); i < s.len(); ++i)
    {
        if (!NON_EOL.contains(s[i]))
        {
            error.report_error(ParseError{"invalid comment character"}
                    .with_context(Span{0, s.len()})
                    .with_expected(PRINTABLE)
                    .with_unexpected(Span{i, i}));
        }
    }
}

void decode_newline(const Raw& raw, Dyn<ErrorSink> error)
{
    if (raw.as_str() == "\r")
    {
        error.report_error(ParseError{"carriage return must be followed by newline"}
                .with_context(Span{0, raw.len()})
                .with_expected(NEWLINE)
                .with_unexpected(Span{raw.len(), raw.len()}));
    }
}

}  // namespace ib::toml_parser::detail
