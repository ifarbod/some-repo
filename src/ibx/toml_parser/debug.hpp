// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/debug.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_parser/parser/event.hpp"

namespace ib::toml_parser
{

/// writes a line for each event and each error of a parser, indented by how deep they are nested:
///
///     auto log = DebugLog{out};
///     auto log_receiver = DebugEventReceiver{receiver, log};
///     auto log_error = DebugErrorSink{error, log};
///     toml_parser::parse_document(tokens, log_receiver, log_error);
class DebugLog
{
    Dyn<fmt::Write> m_out;
    bool m_color;
    usize m_depth = 0;

public:
    /// `color` adds ANSI escape codes
    explicit DebugLog(Dyn<fmt::Write> out, bool color = false) : m_out{out}, m_color{color} {}

    enum class Style : u8
    {
        Punctuation,
        Key,
        Scalar,
        Trivia,
        Error,
    };

    void render(Option<Span> span, Str text, Style style);

    void enter() { m_depth += 1; }

    void exit() { m_depth -= 1; }
};

/// `error` like Rust's `{:?}` shows it, on one line
auto to_debug(const ParseError& error) -> String;

class DebugErrorSink
{
    Dyn<ErrorSink> m_sink;
    DebugLog& m_log;

public:
    DebugErrorSink(Dyn<ErrorSink> sink, DebugLog& log IB_LIFETIMEBOUND) : m_sink{sink}, m_log{log} {}

    void report_error(ParseError error);
};

class DebugEventReceiver
{
    Dyn<EventReceiver> m_receiver;
    DebugLog& m_log;

public:
    DebugEventReceiver(Dyn<EventReceiver> receiver, DebugLog& log IB_LIFETIMEBOUND) : m_receiver{receiver}, m_log{log}
    {
    }

    void std_table_open(Span span, Dyn<ErrorSink> error);
    void std_table_close(Span span, Dyn<ErrorSink> error);
    void array_table_open(Span span, Dyn<ErrorSink> error);
    void array_table_close(Span span, Dyn<ErrorSink> error);
    auto inline_table_open(Span span, Dyn<ErrorSink> error) -> bool;
    void inline_table_close(Span span, Dyn<ErrorSink> error);
    auto array_open(Span span, Dyn<ErrorSink> error) -> bool;
    void array_close(Span span, Dyn<ErrorSink> error);
    void simple_key(Span span, Option<Encoding> encoding, Dyn<ErrorSink> error);
    void key_sep(Span span, Dyn<ErrorSink> error);
    void key_val_sep(Span span, Dyn<ErrorSink> error);
    void scalar(Span span, Option<Encoding> encoding, Dyn<ErrorSink> error);
    void value_sep(Span span, Dyn<ErrorSink> error);
    void whitespace(Span span, Dyn<ErrorSink> error);
    void comment(Span span, Dyn<ErrorSink> error);
    void newline(Span span, Dyn<ErrorSink> error);
    void error(Span span, Dyn<ErrorSink> error);
};

}  // namespace ib::toml_parser
