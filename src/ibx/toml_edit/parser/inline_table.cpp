// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/parser/inline_table.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/parser/parser.hpp"

namespace ib::toml_edit::parser
{

namespace
{

using toml_edit::detail::Access;

/// null if there was an error
auto descend_path(InlineTable& root, Slice<const Key> path, Input& input) -> InlineTable*
{
    auto table = &root;
    for (const auto& key : path)
    {
        auto& items = Access::items(*table);
        auto item = items.get_mut(key.get());
        if (!item)
        {
            auto new_table = InlineTable{};
            Access::set_span(new_table, key.span());
            Access::set_implicit(new_table, true);
            new_table.set_dotted(true);
            items.insert(key.clone(), Item{mem::move(new_table)});
            table = &*items.get_index_mut(items.len() - 1)->get<1>().as_inline_table_mut();
            continue;
        }

        auto inner = item->as_inline_table_mut();
        if (!inner)
        {
            input.report_error(
                ParseError{string::format("cannot extend value of type {} with a dotted key", item->type_name())}
                    .with_unexpected(*parser::key_span(key)));
            return nullptr;
        }
        // "using dotted keys to redefine tables already defined in [table] form is not allowed"
        if (!inner->is_implicit())
        {
            input.report_error(ParseError{"duplicate key"}.with_unexpected(*parser::key_span(key)));
            return nullptr;
        }
        table = &*inner;
    }
    return table;
}

struct State
{
    Option<Span> prefix{};
    KeyPath key{};
    bool seen_keyval_sep = false;
    Option<Value> value{};
    Option<usize> trailing_start{};
    Option<Span> suffix{};

public:
    auto is_prefix() const -> bool { return seen_keyval_sep ? !value : !key.key; }

    void whitespace(Span span)
    {
        auto& decor = this->is_prefix() ? prefix : suffix;
        decor = decor ? decor->append(span) : span;
    }

    void capture_key(Span span, KeyPath new_key)
    {
        trailing_start = Option<usize>{};
        prefix = prefix ? prefix : Option<Span>{span.before()};
        if (new_key.key)
        {
            key = mem::move(new_key);
        }
    }

    void finish_key(Span span)
    {
        seen_keyval_sep = true;
        if (key.key)
        {
            key.key->leaf_decor_mut() =
                Decor{parser::to_raw(mem::take(prefix)), parser::to_raw(mem::take(suffix).unwrap_or(span.before()))};
        }
    }

    void capture_value(Span span, Value val)
    {
        prefix = prefix ? prefix : Option<Span>{span.before()};
        value = Option<Value>{mem::move(val)};
    }

    void finish_value(Span span, InlineTable& result, Input& input)
    {
        seen_keyval_sep = false;
        auto [path, last_key] = mem::take(key);
        auto val = mem::take(value);
        if (!last_key || !val)
        {
            return;
        }
        const auto val_prefix = mem::take(prefix);
        const auto val_suffix = mem::take(suffix).unwrap_or(span.before());
        const auto table = descend_path(result, path.as_slice(), input);
        if (!table)
        {
            return;
        }
        val->decor_mut() = Decor{parser::to_raw(val_prefix), parser::to_raw(val_suffix)};

        const auto new_span = parser::key_span(*last_key).unwrap_or(span);
        // "using dotted keys to redefine tables already defined in [table] form is not allowed"
        if (table->is_dotted() == path.is_empty())
        {
            input.report_error(ParseError{"duplicate key"}.with_unexpected(new_span));
            return;
        }
        auto& items = Access::items(*table);
        if (const auto existing = items.get_key_value(last_key->get()))
        {
            const auto old_span = parser::key_span(existing->get<0>()).unwrap_or(span);
            input.report_error(ParseError{"duplicate key"}.with_unexpected(new_span).with_context(old_span));
            return;
        }
        items.insert(mem::move(*last_key), Item{mem::move(*val)});
    }

    void close(Span open_span, Span close_span, InlineTable& result)
    {
        result.set_trailing_comma(trailing_start && !result.is_empty());
        result.set_trailing(
            RawString::with_span({trailing_start ? *trailing_start : close_span.start(), close_span.start()}));
        Access::set_span(result, parser::to_range(open_span.append(close_span)));
    }
};

}  // namespace

auto on_inline_table(const Event& open_event, Input& input) -> Value
{
    auto result = InlineTable{};
    auto close_span = open_event.span();
    auto state = State{.trailing_start = open_event.span().end()};
    while (const auto event = input.next())
    {
        const auto span = event->span();
        close_span = span;
        const auto kind = event->kind();
        if (kind == EventKind::SimpleKey)
        {
            state.capture_key(span, parser::on_key(*event, input));
        }
        else if (kind == EventKind::KeyValSep)
        {
            state.finish_key(span);
        }
        else if (kind == EventKind::InlineTableOpen)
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
            state.finish_value(span, result, input);
            state.trailing_start = span.end();
        }
        else if (kind == EventKind::Whitespace || kind == EventKind::Comment || kind == EventKind::Newline)
        {
            state.whitespace(span);
        }
        else if (kind == EventKind::InlineTableClose)
        {
            state.finish_value(span, result, input);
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
        Access::set_span(result, Range<usize>{open_event.span().start(), close_span.end()});
    }
    return Value{mem::move(result)};
}

}  // namespace ib::toml_edit::parser
