// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' src/char.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "json5/char.hpp"

#include "json5/unicode.hpp"

namespace ib::json5
{

auto is_json5_whitespace(char32_t c) -> bool
{
    if (c < 0x80)
    {
        return c == U' ' || (0x09 <= c && c <= 0x0D);
    }
    return c == 0x00A0 || c == 0x2028 || c == 0x2029 || c == 0xFEFF || unicode::is_space_separator(c);
}

auto is_json5_line_terminator(char32_t c) -> bool
{
    return c == U'\n' || c == U'\r' || c == 0x2028 || c == 0x2029;
}

auto is_json5_identifier_start(char32_t c) -> bool
{
    if (c < 0x80)
    {
        return chr::is_alpha(char(c)) || c == U'$' || c == U'_';
    }
    return unicode::is_identifier_start(c);
}

auto is_json5_identifier(char32_t c) -> bool
{
    if (c < 0x80)
    {
        return chr::is_alpha(char(c)) || chr::is_number(char(c)) || c == U'$' || c == U'_';
    }
    return c == 0x200C || c == 0x200D || unicode::is_identifier_part(c);
}

auto escape(char32_t delimiter, char32_t c) -> Option<Str>
{
    switch (c)
    {
        case U'"':
            return delimiter == U'"' ? Option<Str>{"\\\""} : Option<Str>{};
        case U'\'':
            return delimiter == U'\'' ? Option<Str>{"\\'"} : Option<Str>{};
        case U'\\':
            return Str{"\\\\"};
        case U'\n':
            return Str{"\\n"};
        case U'\r':
            return Str{"\\r"};
        // these don't strictly *need* to be escaped, but the spec recommends that they *should* be.
        // <https://spec.json5.org/#separators>
        case 0x2028:
            return Str{"\\u2028"};
        case 0x2029:
            return Str{"\\u2029"};
        default:
            return {};
    }
}

auto detail::decode(Str s, usize pos) -> Decoded
{
    const auto bytes = s.as_bytes();
    const auto head = u32{bytes[pos]};
    if (head < 0x80)
    {
        return {char32_t(head), 1};
    }

    const auto len = head >= 0xF0 ? 4U : (head >= 0xE0 ? 3U : 2U);
    if (head < 0xC2 || head > 0xF4 || bytes.len() - pos < len)
    {
        return {chr::INVALID, 1};
    }
    auto ch = head & (0x7FU >> len);
    for (auto i = 1U; i < len; ++i)
    {
        const auto next = u32{bytes[pos + i]};
        if ((next & 0xC0) != 0x80)
        {
            return {chr::INVALID, 1};
        }
        ch = ch << 6 | (next & 0x3F);
    }
    // overlong forms, surrogates, and what is not in Unicode
    const auto is_valid =
        len == 2 || (len == 3 ? ch >= 0x800 && (ch < 0xD800 || ch > 0xDFFF) : ch >= 0x10000 && ch <= 0x10FFFF);
    return is_valid ? Decoded{char32_t(ch), len} : Decoded{chr::INVALID, 1};
}

}  // namespace ib::json5
