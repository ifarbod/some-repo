// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/parser/event.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_parser/parser/event.hpp"

namespace ib::toml_parser
{

auto to_str(EventKind kind) -> Str
{
    switch (kind)
    {
        case EventKind::StdTableOpen:
            return "StdTableOpen";
        case EventKind::StdTableClose:
            return "StdTableClose";
        case EventKind::ArrayTableOpen:
            return "ArrayTableOpen";
        case EventKind::ArrayTableClose:
            return "ArrayTableClose";
        case EventKind::InlineTableOpen:
            return "InlineTableOpen";
        case EventKind::InlineTableClose:
            return "InlineTableClose";
        case EventKind::ArrayOpen:
            return "ArrayOpen";
        case EventKind::ArrayClose:
            return "ArrayClose";
        case EventKind::SimpleKey:
            return "SimpleKey";
        case EventKind::KeySep:
            return "KeySep";
        case EventKind::KeyValSep:
            return "KeyValSep";
        case EventKind::Scalar:
            return "Scalar";
        case EventKind::ValueSep:
            return "ValueSep";
        case EventKind::Whitespace:
            return "Whitespace";
        case EventKind::Comment:
            return "Comment";
        case EventKind::Newline:
            return "Newline";
        case EventKind::Error:
            return "Error";
    }
    return {};
}

auto description(EventKind kind) -> Str
{
    switch (kind)
    {
        case EventKind::StdTableOpen:
            return "std-table open";
        case EventKind::StdTableClose:
            return "std-table close";
        case EventKind::ArrayTableOpen:
            return "array-table open";
        case EventKind::ArrayTableClose:
            return "array-table close";
        case EventKind::InlineTableOpen:
            return "inline-table open";
        case EventKind::InlineTableClose:
            return "inline-table close";
        case EventKind::ArrayOpen:
            return "array open";
        case EventKind::ArrayClose:
            return "array close";
        case EventKind::SimpleKey:
            return "key";
        case EventKind::KeySep:
            return "key separator";
        case EventKind::KeyValSep:
            return "key-value separator";
        case EventKind::Scalar:
            return "value";
        case EventKind::ValueSep:
            return "value separator";
        case EventKind::Whitespace:
            return "whitespace";
        case EventKind::Comment:
            return "comment";
        case EventKind::Newline:
            return "newline";
        case EventKind::Error:
            return "error";
    }
    return {};
}

void ValidateWhitespace::comment(Span span, Dyn<ErrorSink> error)
{
    m_source.get(span).expect("token spans are valid").decode_comment(error);
    Base::comment(span, error);
}

void ValidateWhitespace::newline(Span span, Dyn<ErrorSink> error)
{
    m_source.get(span).expect("token spans are valid").decode_newline(error);
    Base::newline(span, error);
}

static void report_depth_error(Span span, Dyn<ErrorSink> error)
{
    error.report_error(ParseError{"cannot recurse further; max recursion depth met"}.with_unexpected(span));
}

auto RecursionGuard::enter(bool allowed, Span span, Dyn<ErrorSink> error) -> bool
{
    m_depth += 1;
    const auto within_depth = m_depth <= i64{m_max_depth};
    if (allowed && !within_depth)
    {
        toml_parser::report_depth_error(span, error);
    }
    return allowed && within_depth;
}

void RecursionGuard::std_table_close(Span span, Dyn<ErrorSink> error)
{
    m_key_depth = 0;
    Base::std_table_close(span, error);
}

void RecursionGuard::array_table_close(Span span, Dyn<ErrorSink> error)
{
    m_key_depth = 0;
    Base::array_table_close(span, error);
}

auto RecursionGuard::inline_table_open(Span span, Dyn<ErrorSink> error) -> bool
{
    return this->enter(Base::inline_table_open(span, error), span, error);
}

void RecursionGuard::inline_table_close(Span span, Dyn<ErrorSink> error)
{
    m_depth -= 1;
    Base::inline_table_close(span, error);
}

auto RecursionGuard::array_open(Span span, Dyn<ErrorSink> error) -> bool
{
    return this->enter(Base::array_open(span, error), span, error);
}

void RecursionGuard::array_close(Span span, Dyn<ErrorSink> error)
{
    m_depth -= 1;
    Base::array_close(span, error);
}

void RecursionGuard::simple_key(Span span, Option<Encoding> encoding, Dyn<ErrorSink> error)
{
    const auto depth = m_key_depth;
    m_key_depth += 1;
    if (depth <= u64{m_max_depth})
    {
        return Base::simple_key(span, encoding, error);
    }
    if (depth == u64{m_max_depth} + 1)
    {
        toml_parser::report_depth_error(span, error);
    }
    Base::error(span, error);
}

void RecursionGuard::key_sep(Span span, Dyn<ErrorSink> error)
{
    if (m_key_depth <= u64{m_max_depth})
    {
        return Base::key_sep(span, error);
    }
    Base::error(span, error);
}

void RecursionGuard::key_val_sep(Span span, Dyn<ErrorSink> error)
{
    m_key_depth = 0;
    Base::key_val_sep(span, error);
}

}  // namespace ib::toml_parser
