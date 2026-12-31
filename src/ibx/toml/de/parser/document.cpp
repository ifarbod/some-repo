// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/parser/document.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/de/parser/parser.hpp"

namespace ib::toml::de::parser
{

namespace
{

struct TableHeader
{
    KeyPath key;
    Span span;
    bool is_array;
};

auto on_table(const Event& open_event, Input& input) -> TableHeader
{
    auto key = KeyPath{};
    auto span = open_event.span();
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
            key = parser::on_key(*event, input);
        }
    }
    return {mem::move(key), span, open_event.kind() == EventKind::ArrayTableOpen};
}

auto descend_path(DeTable& root, Slice<const Spanned<DeString>> path, bool dotted, Input& input) -> DeTable*
{
    auto table = &root;
    for (const auto& key : path)
    {
        auto item = table->get_mut(key);
        if (!item)
        {
            table = &parser::insert_implicit(*table, key, dotted, false);
            continue;
        }

        const auto old_span = item->span();
        if (auto array = (*item)->as_array_mut())
        {
            if (!Access::is_array_of_tables(*array))
            {
                input.not_extendable(key, "array", old_span);
                return nullptr;
            }
            // every element of it is a table
            table = &*(*array->get_mut(array->len() - 1))->as_table_mut();
            continue;
        }

        auto inner = (*item)->as_table_mut();
        if (!inner)
        {
            input.not_extendable(key, (*item)->type_str(), old_span);
            return nullptr;
        }
        if (Access::is_inline(*inner))
        {
            input.report_error(ParseError{"cannot extend value of type inline table with a dotted key"}.with_unexpected(
                parser::to_span(key.span())));
            return nullptr;
        }
        // "Since tables cannot be defined more than once, redefining such tables using a [table] header is not
        // allowed. Likewise, using dotted keys to redefine tables already defined in [table] form is not allowed."
        if (dotted && !Access::is_implicit(*inner))
        {
            input.duplicate_key(key);
            return nullptr;
        }
        if (dotted)
        {
            Access::is_dotted(*inner) = true;
        }
        table = &*inner;
    }
    return table;
}

struct State
{
    Input& input;
    DeTable root{};
    DeTable table{};
    Option<TableHeader> header{};

public:
    void capture_key_value(KeyPath key, Spanned<DeValue> val)
    {
        const auto dotted = !key.path.is_empty();
        const auto parent = descend_path(table, key.path.as_slice(), dotted, input);
        if (!parent)
        {
            return;
        }
        // "using dotted keys to redefine tables already defined in [table] form is not allowed"
        if (dotted && !Access::is_implicit(*parent))
        {
            return input.duplicate_key(*key.key);
        }
        if (const auto existing = parent->get_key_value(*key.key))
        {
            return input.duplicate_key(*key.key, parser::to_span(existing->get<0>().span()));
        }
        parent->insert(mem::move(*key.key), mem::move(val));
    }

    void finish_table()
    {
        auto prev_table = mem::take(table);
        if (!header)
        {
            root = mem::move(prev_table);
            return;
        }

        auto [key, header_span, is_array] = mem::take(header).unwrap();
        if (!key.key)
        {
            return;
        }
        const auto parent = descend_path(root, key.path.as_slice(), false, input);
        if (!parent)
        {
            return;
        }
        const auto span = parser::to_range(header_span);
        auto val = Spanned<DeValue>{span, DeValue{mem::move(prev_table)}};
        if (!is_array)
        {
            // `start_table` has removed an existing one
            parent->insert(mem::move(*key.key), mem::move(val));
            return;
        }

        auto item = parent->get_mut(*key.key);
        if (!item)
        {
            auto array = DeArray{};
            Access::is_array_of_tables(array) = true;
            array.push(mem::move(val));
            parent->insert(mem::move(*key.key), Spanned<DeValue>{span, DeValue{mem::move(array)}});
            return;
        }
        auto array = (*item)->as_array_mut();
        if (!array || !Access::is_array_of_tables(*array))
        {
            return input.duplicate_key(*key.key, parser::to_span(item->span()));
        }
        array->push(mem::move(val));
    }

    void start_table(TableHeader new_header)
    {
        if (!new_header.is_array)
        {
            // look it up now, for the errors to be in order, and to keep the tables that are in an implicit one
            const auto parent = descend_path(root, new_header.key.path.as_slice(), false, input);
            if (parent && new_header.key.key)
            {
                if (auto old = parent->remove_entry(*new_header.key.key))
                {
                    auto old_table = old->get<1>()->as_table_mut();
                    // "Since tables cannot be defined more than once, redefining such tables using a [table] header is
                    // not allowed."
                    if (!old_table || !Access::is_implicit(*old_table) || Access::is_dotted(*old_table))
                    {
                        input.duplicate_key(*new_header.key.key, parser::to_span(old->get<0>().span()));
                    }
                    if (old_table)
                    {
                        table = mem::move(*old_table);
                    }
                }
            }
        }

        Access::is_implicit(table) = false;
        Access::is_dotted(table) = false;
        header = Option<TableHeader>{mem::move(new_header)};
    }
};

auto on_key_value(const Event& event, State& state, Input& input) -> bool
{
    auto key = parser::on_key(event, input);
    if (!key.key)
    {
        return false;
    }

    auto next = input.next();
    if (next && next->kind() == EventKind::Whitespace)
    {
        next = input.next();
    }
    if (!next || next->kind() != EventKind::KeyValSep)
    {
        return false;
    }
    if (const auto first = input.peek(); first && first->kind() == EventKind::Whitespace)
    {
        input.next();
    }
    state.capture_key_value(mem::move(key), parser::value(input));
    return true;
}

}  // namespace

auto document(Input& input) -> Spanned<DeTable>
{
    auto state = State{.input = input};
    while (const auto event = input.next())
    {
        const auto kind = event->kind();
        if (kind == EventKind::StdTableOpen || kind == EventKind::ArrayTableOpen)
        {
            state.finish_table();
            state.start_table(on_table(*event, input));
        }
        else if (kind == EventKind::SimpleKey && !on_key_value(*event, state, input))
        {
            break;
        }
    }
    state.finish_table();
    return {Range<usize>{0, 0}, mem::move(state.root)};
}

}  // namespace ib::toml::de::parser
