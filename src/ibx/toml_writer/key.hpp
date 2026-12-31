// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_writer/src/key.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_writer/string.hpp"

namespace ib::toml_writer
{

/// writes a key. a type of its own provides `write_toml_key(writer)`, every string type is encoded by default
void write_toml_key(const auto& key, auto& writer)
{
    if constexpr (requires { key.write_toml_key(writer); })
    {
        key.write_toml_key(writer);
    }
    else
    {
        TomlKeyBuilder{str::AsStr::as_str(key)}.as_default().write_toml_key(writer);
    }
}

auto to_toml_key(const auto& key) -> String
{
    auto res = String{};
    toml_writer::write_toml_key(key, res);
    return res;
}

template <typename W>
void TomlWrite<W>::key(const auto& key)
{
    toml_writer::write_toml_key(key, m_out);
}

}  // namespace ib::toml_writer
