// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' src/unicode.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/core.hpp"

/// the general categories of Unicode that JSON5 refers to
namespace ib::json5::unicode
{

struct Range
{
    char32_t first;
    char32_t last;
};

/// Zs
auto is_space_separator(char32_t c) -> bool;

/// Lu, Ll, Lt, Lm, Lo, Nl
auto is_identifier_start(char32_t c) -> bool;

/// Lu, Ll, Lt, Lm, Lo, Nl, Mn, Mc, Nd, Pc
auto is_identifier_part(char32_t c) -> bool;

}  // namespace ib::json5::unicode
