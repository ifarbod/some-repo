// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/parser/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/de/parser/parser.hpp"

namespace ib::toml::de::parser
{

static auto parse_events(auto parse, Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Vec<Event>
{
    const auto tokens = source.lex().into_vec();
    auto events = Vec<Event>::with_capacity(tokens.len());
    auto validate = toml_parser::ValidateWhitespace{events, source};
    auto receiver = toml_parser::RecursionGuard{validate, opts.recursion_limit};
    parse(*tokens, receiver, errors);
    return events;
}

auto parse_document(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Spanned<DeTable>
{
    const auto events = parse_events(toml_parser::parse_document, source, errors, opts);
    auto input = Input{*events, source, errors, opts.recursion_limit};
    return parser::document(input);
}

auto parse_value(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Spanned<DeValue>
{
    const auto events = parse_events(toml_parser::parse_value, source, errors, opts);
    auto input = Input{*events, source, errors, opts.recursion_limit};
    return parser::value(input);
}

void Input::duplicate_key(const Spanned<DeString>& key, Option<Span> old_key)
{
    auto error = ParseError{"duplicate key"}.with_unexpected(parser::to_span(key.span()));
    this->report_error(old_key ? mem::move(error).with_context(*old_key) : mem::move(error));
}

void Input::not_extendable(const Spanned<DeString>& key, Str type, Range<usize> old_span)
{
    this->report_error(ParseError{string::format("cannot extend value of type {} with a dotted key", type)}
            .with_unexpected(parser::to_span(key.span()))
            .with_context(parser::to_span(old_span)));
}

auto insert_implicit(DeTable& table, const Spanned<DeString>& key, bool is_dotted, bool is_inline) -> DeTable&
{
    auto res = DeTable{};
    Access::is_implicit(res) = true;
    Access::is_dotted(res) = is_dotted;
    Access::is_inline(res) = is_inline;
    auto& val = table.entry(key.clone()).or_insert(Spanned<DeValue>{key.span(), DeValue{mem::move(res)}});
    return *val->as_table_mut();
}

auto to_range(Span span) -> Range<usize>
{
    return {span.start(), span.end()};
}

auto to_span(Range<usize> range) -> Span
{
    return Span{range.m_start, range.m_end};
}

}  // namespace ib::toml::de::parser
