// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/parser/document.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/parser/parser.hpp"

namespace ib::toml_edit::parser
{

namespace
{

using toml_edit::detail::Access;

struct TableHeader
{
    Vec<Key> path;
    Option<Key> key;
    Span span;
    bool is_array;
};

auto on_table(const Event& open_event, Input& input) -> TableHeader
{
    auto key = KeyPath{};
    auto span = open_event.span();
    auto prefix = Option<Span>{};
    auto suffix = Option<Span>{};
    while (const auto event = input.next())
    {
        const auto kind = event->kind();
        if (kind == EventKind::StdTableClose || kind == EventKind::ArrayTableClose)
        {
            span = span.append(event->span());
            break;
        }
        if (kind == EventKind::SimpleKey)
        {
            prefix = prefix ? prefix : Option<Span>{event->span().before()};
            key = parser::on_key(*event, input);
            suffix = suffix ? suffix : Option<Span>{event->span().after()};
        }
        else if (kind == EventKind::Whitespace)
        {
            (key.key ? suffix : prefix) = event->span();
        }
    }

    if (key.key)
    {
        key.key->leaf_decor_mut() = Decor{parser::to_raw(prefix), parser::to_raw(suffix)};
    }
    return {mem::move(key.path), mem::move(key.key), span, open_event.kind() == EventKind::ArrayTableOpen};
}

/// the rest of a line
auto ws_comment_newline(Input& input) -> Option<Span>
{
    auto res = Option<Span>{};
    while (const auto event = input.next())
    {
        if (event->kind() == EventKind::Newline)
        {
            break;
        }
        if (event->kind() == EventKind::Whitespace || event->kind() == EventKind::Comment)
        {
            res = res ? res->append(event->span()) : event->span();
        }
    }
    return res;
}

/// null if there was an error
auto descend_path(Table& root, Slice<const Key> path, bool dotted, Input& input) -> Table*
{
    auto table = &root;
    for (const auto& key : path)
    {
        auto& items = Access::items(*table);
        auto item = items.get_mut(key.get());
        if (!item)
        {
            auto new_table = Table{};
            Access::set_span(new_table, key.span());
            new_table.set_implicit(true);
            new_table.set_dotted(dotted);
            items.insert(key.clone(), Item{mem::move(new_table)});
            table = &*items.get_index_mut(items.len() - 1)->get<1>().as_table_mut();
        }
        else if (auto tables = item->as_array_of_tables_mut())
        {
            table = &*tables->get_mut(tables->len() - 1);
        }
        else if (auto inner = item->as_table_mut())
        {
            // "Since tables cannot be defined more than once, redefining such tables using a [table] header is not
            // allowed. Likewise, using dotted keys to redefine tables already defined in [table] form is not allowed."
            if (dotted && !inner->is_implicit())
            {
                input.report_error(ParseError{"duplicate key"}.with_unexpected(*parser::key_span(key)));
                return nullptr;
            }
            if (dotted)
            {
                inner->set_dotted(true);
            }
            table = &*inner;
        }
        else
        {
            const auto old_span = *item->span();
            input.report_error(
                ParseError{string::format("cannot extend value of type {} with a dotted key", item->type_name())}
                    .with_unexpected(*parser::key_span(key))
                    .with_context(Span{old_span.m_start, old_span.m_end}));
            return nullptr;
        }
    }
    return table;
}

struct State
{
    Input& input;
    Table root{};
    Table table{};
    Option<Span> trailing{};
    Option<TableHeader> header{};
    isize position = 0;

public:
    void capture_trailing(Span span) { trailing = trailing ? trailing->append(span) : span; }

    auto take_trailing() -> RawString { return parser::to_raw(mem::take(trailing)); }

    void duplicate_key(const Key& key, Option<Span> old_span)
    {
        auto error = ParseError{"duplicate key"}.with_unexpected(*parser::key_span(key));
        input.report_error(old_span ? mem::move(error).with_context(*old_span) : mem::move(error));
    }

    void capture_key_value(Slice<const Key> path, Key key, Value val)
    {
        const auto dotted = !path.is_empty();
        const auto parent = descend_path(table, path, dotted, input);
        if (!parent)
        {
            return;
        }
        // "using dotted keys to redefine tables already defined in [table] form is not allowed"
        if (dotted && !parent->is_implicit())
        {
            return this->duplicate_key(key, {});
        }
        auto& items = Access::items(*parent);
        if (const auto existing = items.get_key_value(key.get()))
        {
            return this->duplicate_key(key, parser::key_span(existing->get<0>()));
        }
        items.insert(mem::move(key), Item{mem::move(val)});
    }

    void finish_table()
    {
        auto prev_table = mem::take(table);
        if (!header)
        {
            Access::set_span(prev_table, Range<usize>{0, 0});
            root = mem::move(prev_table);
            return;
        }

        auto [path, key, span, is_array] = mem::take(header).unwrap();
        if (!key)
        {
            return;
        }
        Access::set_span(prev_table, parser::to_range(span));
        const auto parent = descend_path(root, path.as_slice(), false, input);
        if (!parent)
        {
            return;
        }
        auto& items = Access::items(*parent);
        if (!is_array)
        {
            // `start_table` has removed an existing one
            items.insert(mem::move(*key), Item{mem::move(prev_table)});
            return;
        }

        auto item = items.get_mut(key->get());
        if (!item)
        {
            auto tables = ArrayOfTables{};
            Access::set_span(tables, parser::to_range(span));
            tables.push(mem::move(prev_table));
            items.insert(mem::move(*key), Item{mem::move(tables)});
            return;
        }
        auto tables = item->as_array_of_tables_mut();
        if (!tables)
        {
            const auto old_span = item->span().unwrap_or(Range<usize>{0, 0});
            return this->duplicate_key(*key, Span{old_span.m_start, old_span.m_end});
        }
        tables->push(mem::move(prev_table));
        Access::set_span(*tables, Range<usize>{tables->get(0)->span()->m_start, span.end()});
    }

    void start_table(TableHeader new_header, Decor decor)
    {
        if (!new_header.is_array)
        {
            // look it up now, for the errors to be in order, and to keep the tables that are in an implicit one
            const auto parent = descend_path(root, new_header.path.as_slice(), false, input);
            if (parent && new_header.key)
            {
                if (auto old = parent->remove_entry(new_header.key->get()))
                {
                    auto old_table = old->get<1>().as_table_mut();
                    // "Since tables cannot be defined more than once, redefining such tables using a [table] header is
                    // not allowed."
                    if (!old_table || !old_table->is_implicit() || old_table->is_dotted())
                    {
                        this->duplicate_key(*new_header.key, parser::key_span(old->get<0>()));
                    }
                    if (old_table)
                    {
                        table = mem::move(*old_table);
                    }
                }
            }
        }

        position += 1;
        Access::set_decor(table, mem::move(decor));
        table.set_implicit(false);
        table.set_dotted(false);
        table.set_position(position);
        Access::set_span(table, parser::to_range(new_header.span));
        header = Option<TableHeader>{mem::move(new_header)};
    }
};

/// whether to go on
auto on_key_value(const Event& event, State& state, Input& input) -> bool
{
    auto key_prefix = state.take_trailing();
    auto [path, key] = parser::on_key(event, input);
    if (!key)
    {
        return false;
    }

    auto next = input.next();
    auto key_suffix = RawString{};
    if (next && next->kind() == EventKind::Whitespace)
    {
        key_suffix = parser::to_raw(next->span());
        next = input.next();
    }
    if (!next || next->kind() != EventKind::KeyValSep)
    {
        return false;
    }
    key->leaf_decor_mut() = Decor{mem::move(key_prefix), mem::move(key_suffix)};

    auto val_prefix = RawString{};
    if (const auto first = input.peek(); first && first->kind() == EventKind::Whitespace)
    {
        val_prefix = parser::to_raw(first->span());
        input.next();
    }
    auto val = parser::value(input);
    auto val_suffix = parser::to_raw(ws_comment_newline(input));
    val.decor_mut() = Decor{mem::move(val_prefix), mem::move(val_suffix)};

    state.capture_key_value(path.as_slice(), mem::move(*key), mem::move(val));
    return true;
}

}  // namespace

auto document(Input& input) -> toml_edit::detail::ParsedDocument
{
    auto state = State{.input = input};
    while (const auto event = input.next())
    {
        const auto kind = event->kind();
        if (kind == EventKind::StdTableOpen || kind == EventKind::ArrayTableOpen)
        {
            state.finish_table();
            auto prefix = state.take_trailing();
            auto header = on_table(*event, input);
            auto suffix = parser::to_raw(ws_comment_newline(input));
            state.start_table(mem::move(header), Decor{mem::move(prefix), mem::move(suffix)});
        }
        else if (kind == EventKind::SimpleKey)
        {
            if (!on_key_value(*event, state, input))
            {
                break;
            }
        }
        else if (kind == EventKind::Whitespace || kind == EventKind::Comment || kind == EventKind::Newline)
        {
            state.capture_trailing(event->span());
        }
    }
    state.finish_table();
    return {Item{mem::move(state.root)}, state.take_trailing()};
}

}  // namespace ib::toml_edit::parser
