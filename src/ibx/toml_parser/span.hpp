// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/source.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/core.hpp"

namespace ib::toml_parser
{

/// a range of bytes of a `Source`
struct Span
{
    usize m_start = 0;
    usize m_end = 0;

public:
    constexpr auto start() const -> usize { return m_start; }

    constexpr auto end() const -> usize { return m_end; }

    constexpr auto len() const -> usize { return m_end - m_start; }

    constexpr auto is_empty() const -> bool { return m_end <= m_start; }

    /// the empty span in front of this one
    constexpr auto before() const -> Span { return {m_start, m_start}; }

    /// the empty span behind this one
    constexpr auto after() const -> Span { return {m_end, m_end}; }

    /// from the start of this span to the end of `after`
    constexpr auto append(Span after) const -> Span { return {m_start, after.m_end}; }

    constexpr auto operator+(usize offset) const -> Span { return {m_start + offset, m_end + offset}; }

    constexpr void operator+=(usize offset) { *this = *this + offset; }

    constexpr auto operator==(const Span& other) const -> bool = default;

    // trait: fmt::Display
    void fmt(auto& f) const { f.write_fmt("{}..{}", m_start, m_end); }

    // trait: hash::Hash
    void hash(auto& state) const
    {
        state.write_any(m_start);
        state.write_any(m_end);
    }
};

}  // namespace ib::toml_parser
