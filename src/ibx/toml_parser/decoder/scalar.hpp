// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/decoder/scalar.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_parser/decoder.hpp"

namespace ib::toml_parser
{

enum class IntegerRadix : u8
{
    Dec,
    Hex,
    Oct,
    Bin,
};

/// the name of the enumerator, for debugging
auto to_str(IntegerRadix radix) -> Str;
auto description(IntegerRadix radix) -> Str;
auto invalid_description(IntegerRadix radix) -> Str;
/// the base of the number system
auto value(IntegerRadix radix) -> u32;

/// what kind of scalar a value is, as far as that can be told without converting it
struct ScalarKind
{
    enum Kind : u8
    {
        String,
        Boolean,
        DateTime,
        Float,
        Integer,
    };

    Kind kind = String;
    bool boolean = false;                    // for `Boolean`
    IntegerRadix radix = IntegerRadix::Dec;  // for `Integer`

public:
    static constexpr auto of(Kind kind) -> ScalarKind { return {kind, false, IntegerRadix::Dec}; }

    static constexpr auto of(bool value) -> ScalarKind { return {Boolean, value, IntegerRadix::Dec}; }

    static constexpr auto of(IntegerRadix radix) -> ScalarKind { return {Integer, false, radix}; }

    auto description() const -> Str;
    auto invalid_description() const -> Str;

    constexpr auto operator==(const ScalarKind& other) const -> bool = default;
};

}  // namespace ib::toml_parser
