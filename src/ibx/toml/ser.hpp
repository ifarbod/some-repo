// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/ser/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml/ser/document.hpp"

/// serializes structures into documents, see docs/TOML.md
namespace ib::toml::ser
{

namespace detail
{

auto to_string(const auto& val, Style style) -> Result<String, Error>
{
    auto buf = Buffer{};
    auto ser = Serializer{buf, style};
    ser.serialize_any(val);
    _TRY(ser.finish());
    return buf.to_string();
}

}  // namespace detail

/// the value has to be a table, like a structure or a map. the values of a table are written in front of the tables in
/// it
auto to_string(const auto& val) -> Result<String, Error>
{
    return detail::to_string(val, Style{});
}

/// like `to_string`, but the elements of an array have their own lines
auto to_string_pretty(const auto& val) -> Result<String, Error>
{
    return detail::to_string(val, Style{true});
}

auto to_vec(const auto& val) -> Result<Vec<u8>, Error>
{
    auto res = ser::to_string(val);
    _TRY(res);
    return mem::move(res.unwrap_unchecked().as_mut_vec());
}

/// writes to anything with `write_str(Str)`, once the whole document is known to be valid
auto to_writer(auto& writer, const auto& val) -> Result<Unit, Error>
{
    auto res = ser::to_string(val);
    _TRY(res);
    writer.write_str(res.unwrap_unchecked().as_str());
    return Unit{};
}

}  // namespace ib::toml::ser
