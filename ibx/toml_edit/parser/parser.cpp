// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/parser/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/parser/parser.hpp"

namespace ib::toml_edit::parser
{

namespace
{

/// `parse` is one of the functions of toml_parser
auto parse_events(auto parse, Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Vec<Event>
{
    const auto tokens = source.lex().into_vec();
    auto events = Vec<Event>::with_capacity(tokens.len());
    auto validate = toml_parser::ValidateWhitespace{events, source};
    auto receiver = toml_parser::RecursionGuard{validate, opts.recursion_limit};
    parse(*tokens, receiver, errors);
    return events;
}

}  // namespace

auto parse_document(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> toml_edit::detail::ParsedDocument
{
    const auto events = parse_events(toml_parser::parse_document, source, errors, opts);
    auto input = Input{*events, source, errors, opts.recursion_limit};
    return parser::document(input);
}

auto parse_key(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Key
{
    const auto events = parse_events(toml_parser::parse_simple_key, source, errors, opts);
    auto input = Input{*events, source, errors, opts.recursion_limit};
    while (const auto event = input.next())
    {
        if (event->kind() == EventKind::SimpleKey)
        {
            return parser::on_simple_key(*event, input);
        }
    }
    const auto text = source.input();
    return Key{text}.with_repr_unchecked(Repr::new_unchecked(RawString::with_span({0, text.len()})));
}

auto parse_key_path(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Vec<Key>
{
    const auto events = parse_events(toml_parser::parse_key, source, errors, opts);
    auto input = Input{*events, source, errors, opts.recursion_limit};

    auto prefix = Option<Span>{};
    auto suffix = Option<Span>{};
    auto res = KeyPath{};
    while (const auto event = input.next())
    {
        if (event->kind() != EventKind::Whitespace)
        {
            res = parser::on_key(*event, input);
        }
        else if (!prefix)
        {
            prefix = event->span();
        }
        else if (!suffix)
        {
            suffix = event->span();
        }
    }
    if (!res.key)
    {
        return {};
    }

    if (prefix)
    {
        res.key->leaf_decor_mut().set_prefix(parser::to_raw(*prefix));
    }
    if (suffix)
    {
        res.key->leaf_decor_mut().set_suffix(parser::to_raw(*suffix));
    }
    res.path.push(mem::move(*res.key));
    return mem::move(res.path);
}

auto parse_value(Source source, Dyn<ErrorSink> errors, const ParseOptions& opts) -> Value
{
    const auto events = parse_events(toml_parser::parse_value, source, errors, opts);
    auto input = Input{*events, source, errors, opts.recursion_limit};
    return parser::value(input);
}

auto to_range(Span span) -> Range<usize>
{
    return {span.start(), span.end()};
}

auto to_raw(Span span) -> RawString
{
    return RawString::with_span(parser::to_range(span));
}

auto to_raw(Option<Span> span) -> RawString
{
    return span ? parser::to_raw(*span) : RawString{};
}

auto key_span(const Key& key) -> Option<Span>
{
    const auto range = key.span();
    return range ? Option<Span>{Span{range->m_start, range->m_end}} : Option<Span>{};
}

}  // namespace ib::toml_edit::parser
