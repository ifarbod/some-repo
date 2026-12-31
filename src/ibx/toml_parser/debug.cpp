// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/debug.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_parser/debug.hpp"

namespace ib::toml_parser
{

static auto escape_code(DebugLog::Style style) -> Str
{
    switch (style)
    {
        case DebugLog::Style::Punctuation:
            return "\x1b[2m";
        case DebugLog::Style::Key:
            return "\x1b[35m";
        case DebugLog::Style::Scalar:
            return "\x1b[32m";
        case DebugLog::Style::Trivia:
            return "\x1b[36m";
        case DebugLog::Style::Error:
            return "\x1b[31m";
    }
    return {};
}

void DebugLog::render(Option<Span> span, Str text, Style style)
{
    auto f = fmt::Formatter{m_out};
    f.write_pad(' ', m_depth < 20 ? m_depth : 20);
    if (m_color)
    {
        f.write_str(toml_parser::escape_code(style));
    }
    f.write_str(text);
    if (span)
    {
        f.write_fmt(": Some({})", *span);
    }
    else
    {
        f.write_str(": None");
    }
    if (m_color)
    {
        f.write_str("\x1b[0m");
    }
    f.write_str("\n");
}

static void debug_str(fmt::Formatter& f, Str s)
{
    f.write_str("\"");
    for (auto i = usize{0}; i < s.len(); ++i)
    {
        switch (s[i])
        {
            case '"':
                f.write_str("\\\"");
                break;
            case '\\':
                f.write_str("\\\\");
                break;
            case '\n':
                f.write_str("\\n");
                break;
            default:
                f.write_char(s[i]);
                break;
        }
    }
    f.write_str("\"");
}

auto to_debug(const ParseError& error) -> String
{
    auto res = String{};
    auto f = fmt::Formatter{res};
    const auto span = [&](Str name, const Option<Span>& val)
    {
        f.write_str(name);
        if (val)
        {
            f.write_fmt("Some({})", *val);
        }
        else
        {
            f.write_str("None");
        }
    };

    span("ParseError { context: ", error.context());
    f.write_str(", description: ");
    toml_parser::debug_str(f, error.description());
    f.write_str(", expected: ");
    if (const auto expected = error.expected())
    {
        f.write_str("Some([");
        for (auto i = usize{0}; i < expected->len(); ++i)
        {
            const auto& item = (*expected)[i];
            f.write_str(i == 0 ? "" : ", ");
            f.write_str(toml_parser::to_str(item.kind));
            f.write_str("(");
            toml_parser::debug_str(f, item.text);
            f.write_str(")");
        }
        f.write_str("])");
    }
    else
    {
        f.write_str("None");
    }
    span(", unexpected: ", error.unexpected());
    f.write_str(" }");
    return res;
}

void DebugErrorSink::report_error(ParseError error)
{
    m_log.render(error.unexpected(), toml_parser::to_debug(error).as_str(), DebugLog::Style::Error);
    m_sink.report_error(mem::move(error));
}

void DebugEventReceiver::std_table_open(Span span, Dyn<ErrorSink> error)
{
    m_receiver.std_table_open(span, error);
    m_log.render(span, "[", DebugLog::Style::Punctuation);
    m_log.enter();
}

void DebugEventReceiver::std_table_close(Span span, Dyn<ErrorSink> error)
{
    m_receiver.std_table_close(span, error);
    m_log.exit();
    m_log.render(span, "]", DebugLog::Style::Punctuation);
}

void DebugEventReceiver::array_table_open(Span span, Dyn<ErrorSink> error)
{
    m_receiver.array_table_open(span, error);
    m_log.render(span, "[[", DebugLog::Style::Punctuation);
    m_log.enter();
}

void DebugEventReceiver::array_table_close(Span span, Dyn<ErrorSink> error)
{
    m_receiver.array_table_close(span, error);
    m_log.exit();
    m_log.render(span, "]]", DebugLog::Style::Punctuation);
}

auto DebugEventReceiver::inline_table_open(Span span, Dyn<ErrorSink> error) -> bool
{
    const auto allowed = m_receiver.inline_table_open(span, error);
    m_log.render(span, "{", DebugLog::Style::Punctuation);
    m_log.enter();
    return allowed;
}

void DebugEventReceiver::inline_table_close(Span span, Dyn<ErrorSink> error)
{
    m_receiver.inline_table_close(span, error);
    m_log.exit();
    m_log.render(span, "}", DebugLog::Style::Punctuation);
}

auto DebugEventReceiver::array_open(Span span, Dyn<ErrorSink> error) -> bool
{
    const auto allowed = m_receiver.array_open(span, error);
    m_log.render(span, "[", DebugLog::Style::Punctuation);
    m_log.enter();
    return allowed;
}

void DebugEventReceiver::array_close(Span span, Dyn<ErrorSink> error)
{
    m_receiver.array_close(span, error);
    m_log.exit();
    m_log.render(span, "]", DebugLog::Style::Punctuation);
}

void DebugEventReceiver::simple_key(Span span, Option<Encoding> encoding, Dyn<ErrorSink> error)
{
    m_receiver.simple_key(span, encoding, error);
    m_log.render(span, "<key>", DebugLog::Style::Key);
}

void DebugEventReceiver::key_sep(Span span, Dyn<ErrorSink> error)
{
    m_receiver.key_sep(span, error);
    m_log.render(span, ".", DebugLog::Style::Punctuation);
}

void DebugEventReceiver::key_val_sep(Span span, Dyn<ErrorSink> error)
{
    m_receiver.key_val_sep(span, error);
    m_log.render(span, "=", DebugLog::Style::Punctuation);
}

void DebugEventReceiver::scalar(Span span, Option<Encoding> encoding, Dyn<ErrorSink> error)
{
    m_receiver.scalar(span, encoding, error);
    m_log.render(span, "<scalar>", DebugLog::Style::Scalar);
}

void DebugEventReceiver::value_sep(Span span, Dyn<ErrorSink> error)
{
    m_receiver.value_sep(span, error);
    m_log.render(span, ",", DebugLog::Style::Punctuation);
}

void DebugEventReceiver::whitespace(Span span, Dyn<ErrorSink> error)
{
    m_receiver.whitespace(span, error);
    m_log.render(span, "<whitespace>", DebugLog::Style::Trivia);
}

void DebugEventReceiver::comment(Span span, Dyn<ErrorSink> error)
{
    m_receiver.comment(span, error);
    m_log.render(span, "<comment>", DebugLog::Style::Trivia);
}

void DebugEventReceiver::newline(Span span, Dyn<ErrorSink> error)
{
    m_receiver.newline(span, error);
    m_log.render(span, "<newline>", DebugLog::Style::Trivia);
}

void DebugEventReceiver::error(Span span, Dyn<ErrorSink> error)
{
    m_receiver.error(span, error);
    m_log.render(span, "<error>", DebugLog::Style::Error);
}

}  // namespace ib::toml_parser
