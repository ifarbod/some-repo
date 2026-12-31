// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/parser/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/document.hpp"
#include "toml_parser.hpp"

/// builds the document from the events of toml_parser
namespace ib::toml_edit::parser
{

using toml_parser::ErrorSink;
using toml_parser::Event;
using toml_parser::EventKind;
using toml_parser::ParseError;
using toml_parser::Source;
using toml_parser::Span;

auto parse_document(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts)
    -> toml_edit::detail::ParsedDocument;
auto parse_key(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Key;
auto parse_key_path(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Vec<Key>;
auto parse_value(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Value;

/// the events that are left, and where the errors go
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
};

/// a dotted key: the keys of the tables, and the last one
struct KeyPath
{
    Vec<Key> path;
    Option<Key> key;
};

auto document(Input& input) -> toml_edit::detail::ParsedDocument;
auto on_key(const Event& key_event, Input& input) -> KeyPath;
auto on_simple_key(const Event& event, Input& input) -> Key;
auto value(Input& input) -> Value;
auto on_scalar(const Event& event, Input& input) -> Value;
auto on_array(const Event& open_event, Input& input) -> Value;
auto on_inline_table(const Event& open_event, Input& input) -> Value;

auto to_range(Span span) -> Range<usize>;
auto to_raw(Span span) -> RawString;
/// an empty string for none
auto to_raw(Option<Span> span) -> RawString;
auto key_span(const Key& key) -> Option<Span>;

}  // namespace ib::toml_edit::parser
