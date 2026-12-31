// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/parser/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml/de/parser/devalue.hpp"
#include "toml_parser.hpp"

namespace ib::toml::de::parser
{

using toml::detail::Access;
using toml_parser::ErrorSink;
using toml_parser::Event;
using toml_parser::EventKind;
using toml_parser::ParseError;
using toml_parser::Source;
using toml_parser::Span;

auto parse_document(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Spanned<DeTable>;
auto parse_value(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Spanned<DeValue>;

/// the events that are left
class Input
{
    const Event* m_ptr;
    const Event* m_end;
    Source m_source;
    Dyn<ErrorSink> m_errors;
    u32 m_recursion_limit;

public:
    Input(Slice<const Event> events, Source source, Dyn<ErrorSink> errors, u32 recursion_limit)
        : m_ptr{events.ptr()}
        , m_end{events.ptr() + events.len()}
        , m_source{source}
        , m_errors{errors}
        , m_recursion_limit{recursion_limit}
    {
    }

    auto next() -> const Event* { return m_ptr == m_end ? nullptr : m_ptr++; }

    auto peek(usize idx = 0) const -> const Event* { return idx < usize(m_end - m_ptr) ? m_ptr + idx : nullptr; }

    auto source() const -> Source { return m_source; }

    auto errors() const -> Dyn<ErrorSink> { return m_errors; }

    auto recursion_limit() const -> u32 { return m_recursion_limit; }

    void report_error(ParseError error) { m_errors.report_error(mem::move(error)); }

    /// `old_key` is where the key was first
    void duplicate_key(const Spanned<DeString>& key, Option<Span> old_key = {});

    /// the key cannot be in front of others, because its value is not a table
    void not_extendable(const Spanned<DeString>& key, Str type, Range<usize> old_span);
};

struct KeyPath
{
    Vec<Spanned<DeString>> path;
    Option<Spanned<DeString>> key;
};

auto document(Input& input) -> Spanned<DeTable>;
auto on_key(const Event& key_event, Input& input) -> KeyPath;
auto value(Input& input) -> Spanned<DeValue>;
auto on_scalar(const Event& event, Input& input) -> Spanned<DeValue>;
auto on_array(const Event& open_event, Input& input) -> Spanned<DeValue>;
auto on_inline_table(const Event& open_event, Input& input) -> Spanned<DeValue>;

/// inserts a table that is only mentioned in front of a `.`
auto insert_implicit(DeTable& table, const Spanned<DeString>& key, bool is_dotted, bool is_inline) -> DeTable&;

auto to_range(Span span) -> Range<usize>;
auto to_span(Range<usize> range) -> Span;

}  // namespace ib::toml::de::parser
