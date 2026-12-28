// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/parser/array.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/parser/parser.hpp"

namespace ib::toml_edit::parser
{

namespace
{

struct State
{
    Option<Span> prefix{};
    Option<Value> value{};
    Option<usize> trailing_start{};
    Option<Span> suffix{};

public:
    void whitespace(Span span)
    {
        auto& decor = value ? suffix : prefix;
        decor = decor ? decor->append(span) : span;
    }

    void capture_value(Span span, Value val)
    {
        trailing_start = Option<usize>{};
        prefix = prefix ? prefix : Option<Span>{span.before()};
        value = Option<Value>{mem::move(val)};
    }

    void finish_value(Span span, Array& result)
    {
        if (!value)
        {
            return;
        }
        value->decor_mut() =
            Decor{parser::to_raw(mem::take(prefix)), parser::to_raw(mem::take(suffix).unwrap_or(span.before()))};
        result.push(mem::move(*value));
        value = Option<Value>{};
    }

    void close(Span open_span, Span close_span, Array& result)
    {
        result.set_trailing_comma(trailing_start && !result.is_empty());
        result.set_trailing(
            RawString::with_span({trailing_start ? *trailing_start : close_span.start(), close_span.start()}));
        toml_edit::detail::Access::set_span(result, parser::to_range(open_span.append(close_span)));
    }
};

}  // namespace

auto on_array(const Event& open_event, Input& input) -> Value
{
    auto result = Array{};
    auto close_span = open_event.span();
    auto state = State{.trailing_start = open_event.span().end()};
    while (const auto event = input.next())
    {
        const auto span = event->span();
        close_span = span;
        const auto kind = event->kind();
        if (kind == EventKind::InlineTableOpen)
        {
            state.capture_value(span, parser::on_inline_table(*event, input));
        }
        else if (kind == EventKind::ArrayOpen)
        {
            state.capture_value(span, parser::on_array(*event, input));
        }
        else if (kind == EventKind::Scalar)
        {
            state.capture_value(span, parser::on_scalar(*event, input));
        }
        else if (kind == EventKind::ValueSep)
        {
            state.finish_value(span, result);
            state.trailing_start = span.end();
        }
        else if (kind == EventKind::Whitespace || kind == EventKind::Comment || kind == EventKind::Newline)
        {
            state.whitespace(span);
        }
        else if (kind == EventKind::ArrayClose)
        {
            state.finish_value(span, result);
            state.close(open_event.span(), span, result);
            break;
        }
        else if (kind != EventKind::Error)
        {
            break;
        }
    }
    if (!result.span())
    {
        toml_edit::detail::Access::set_span(result, Range<usize>{open_event.span().start(), close_span.end()});
    }
    return Value{mem::move(result)};
}

}  // namespace ib::toml_edit::parser
