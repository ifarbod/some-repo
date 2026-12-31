// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/de/error.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/error.hpp"

namespace ib::toml_edit::de
{

/// a document that cannot be parsed, or has other values than expected
class Error
{
    TomlError m_inn;

public:
    Error(TomlError inn) : m_inn{mem::move(inn)} {}

    static auto custom(String message, Option<Range<usize>> span = {}) -> Error
    {
        return TomlError::custom(mem::move(message), span);
    }

    auto message() const IB_LIFETIMEBOUND -> Str { return m_inn.message(); }

    /// where it is in the source
    auto span() const -> Option<Range<usize>> { return m_inn.span(); }

    /// adds a key in front of the path to the value
    void add_key(String key) { m_inn.add_key(mem::move(key)); }

    void set_span(Option<Range<usize>> span) { m_inn.set_span(span); }

    /// the source, that the message shows a part of
    void set_input(Option<Str> input) { m_inn.set_input(input); }

    auto clone() const -> Error { return m_inn.clone(); }

    auto operator==(const Error& other) const -> bool { return m_inn == other.m_inn; }

    auto into_inner() && -> TomlError { return mem::move(m_inn); }

    // trait: fmt::Display
    void fmt(auto& f) const { m_inn.fmt(f); }
};

}  // namespace ib::toml_edit::de
