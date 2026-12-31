// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' src/char.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/core.hpp"

namespace ib::json5
{

/// <https://spec.json5.org/#white-space>
auto is_json5_whitespace(char32_t c) -> bool;

/// <https://262.ecma-international.org/5.1/#sec-7.3>
auto is_json5_line_terminator(char32_t c) -> bool;

/// <https://262.ecma-international.org/5.1/#sec-7.6>
auto is_json5_identifier_start(char32_t c) -> bool;

/// <https://262.ecma-international.org/5.1/#sec-7.6>
auto is_json5_identifier(char32_t c) -> bool;

/// how `c` is written in a string that is quoted with `delimiter`, none if it is written as it is.
/// <https://spec.json5.org/#strings>
auto escape(char32_t delimiter, char32_t c) -> Option<Str>;

namespace detail
{

struct Decoded
{
    char32_t ch;
    u32 len;
};

/// the scalar value at `pos`, which has to be in `s`. a byte that is not a part of one is `chr::INVALID`
auto decode(Str s, usize pos) -> Decoded;

}  // namespace detail

}  // namespace ib::json5
