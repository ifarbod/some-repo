// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml/de/deserializer.hpp"
#include "toml/value.hpp"

/// deserializes documents into structures, see docs/TOML.md
namespace ib::toml::de
{

/// deserializes a document. `T` may be a structure, a `Table`, or anything else that is a map
template <typename T>
auto from_str(Str s, const ParseOptions& opts = {}) -> Result<T, Error>
{
    auto des = Deserializer::parse(s, opts);
    _TRY(des);
    return des.unwrap_unchecked().template deserialize<T>();
}

/// deserializes a document, that has to be UTF-8
template <typename T>
auto from_slice(Slice<const u8> bytes, const ParseOptions& opts = {}) -> Result<T, Error>
{
    if (const auto error = str::validate_utf8(bytes))
    {
        return Error::custom(string::format("{}", *error), {});
    }
    return de::from_str<T>(Str::from_utf8(bytes), opts);
}

}  // namespace ib::toml::de
