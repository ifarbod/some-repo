// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/{toml_edit/src/error.rs,toml/src/de/error.rs} to the ib standard library (no
// STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"
#include "ib/sync/arc.hpp"
#include "toml_parser/error.hpp"
#include "toml_parser/source.hpp"

namespace ib::toml_parser
{

struct ParseOptions
{
    static constexpr u32 DEFAULT_RECURSION_LIMIT = 80;

    /// how deep arrays, inline tables and dotted keys may be nested
    u32 recursion_limit = DEFAULT_RECURSION_LIMIT;

public:
    /// only the stack limits the depth, for input that is trusted
    static constexpr auto unbounded() -> ParseOptions { return {~u32{0}}; }
};

/// an error of the parser or of a deserializer, `toml` and `toml_edit` have the same.
///
/// it is formatted with the line that it is about, if it knows the source:
///
/// ```text
/// TOML parse error at line 1, column 5
///   |
/// 1 | a = b
///   |     ^
/// string values must be quoted, expected literal string
/// ```
class Diagnostic
{
    String m_message;
    Arc<String> m_input;
    Vec<String> m_keys;
    Option<Range<usize>> m_span;

public:
    Diagnostic(Arc<String> input, const ParseError& error);

    static auto custom(String message, Option<Range<usize>> span) -> Diagnostic;

    /// what is wrong, on a single line
    auto message() const IB_LIFETIMEBOUND -> Str { return m_message.as_str(); }

    /// where it is in the source
    auto span() const -> Option<Range<usize>> { return m_span; }

    auto clone() const -> Diagnostic;

    auto operator==(const Diagnostic& other) const -> bool;

    /// the formatted error, with colors for a terminal if it is `styled`
    auto render(bool styled) const -> String;

    // trait: fmt::Display
    void fmt(auto& f) const { f.write_str(this->render(false).as_str()); }

public:
    // for the deserializers

    /// adds a key in front of the path to the value
    void add_key(String key);
    void set_span(Option<Range<usize>> span) { m_span = span; }
    void set_input(Option<Str> input);

private:
    Diagnostic() = default;
};

/// turns the errors of the parser into `Diagnostic`s, that share a copy of the source
class DiagnosticSink
{
    Source m_source;
    Arc<String> m_input{};
    Vec<Diagnostic> m_errors;
    bool m_only_first;

public:
    DiagnosticSink(Source source, bool only_first) : m_source{source}, m_only_first{only_first} {}

    void report_error(const ParseError& error);

    auto errors() IB_LIFETIMEBOUND -> Vec<Diagnostic>& { return m_errors; }
};

}  // namespace ib::toml_parser
