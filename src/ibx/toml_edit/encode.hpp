// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/{encode,table,inline_table}.rs to the ib standard library (no
// STL). See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/document.hpp"

/// what the tables and the encoder share
namespace ib::toml_edit::detail
{

using KeyPath = Vec<const Key*>;

void walk_values(const InlineTable& table, KeyPath& path, auto& f);

/// `with_tables` includes the tables that have a header
void walk_values(const Table& table, bool with_tables, KeyPath& path, auto& f)
{
    for (auto iter = Access::items(table).iter(); const auto entry = iter.next();)
    {
        const auto& item = entry->get<1>();
        path.push(&entry->get<0>());
        if (const auto inner = item.as_table())
        {
            if (with_tables || inner->is_dotted())
            {
                detail::walk_values(*inner, with_tables, path, f);
            }
        }
        else if (const auto val = item.as_value())
        {
            const auto inline_table = val->as_inline_table();
            inline_table && inline_table->is_dotted() ? detail::walk_values(*inline_table, path, f) : f(path, *val);
        }
        path.pop();
    }
}

void walk_values(const InlineTable& table, KeyPath& path, auto& f)
{
    for (auto iter = Access::items(table).iter(); const auto entry = iter.next();)
    {
        const auto& item = entry->get<1>();
        path.push(&entry->get<0>());
        if (const auto inner = item.as_table())
        {
            detail::walk_values(*inner, true, path, f);
        }
        else if (const auto val = item.as_value())
        {
            const auto inline_table = val->as_inline_table();
            inline_table && inline_table->is_dotted() ? detail::walk_values(*inline_table, path, f) : f(path, *val);
        }
        path.pop();
    }
}

/// `f(const KeyPath&, const Value&)` for the values that are written as a part of the table
void for_each_value(const Table& table, auto&& f)
{
    auto path = KeyPath{};
    detail::walk_values(table, false, path, f);
}

void for_each_value(const InlineTable& table, auto&& f)
{
    auto path = KeyPath{};
    detail::walk_values(table, path, f);
}

void clear_decor(KeyValuePairs& items);
void despan(KeyValuePairs& items, const Arc<String>& input);

/// with the entries whose item is none
auto get_key_value_raw(KeyValuePairs& items, Str key) -> Option<Tuple<Key&, Item&>>;
auto get_key_value(const KeyValuePairs& items, Str key) -> Option<Tuple<const Key&, const Item&>>;
auto get_key_value_mut(KeyValuePairs& items, Str key) -> Option<Tuple<KeyMut, Item&>>;
auto key_mut(KeyValuePairs& items, Str key) -> Option<KeyMut>;

}  // namespace ib::toml_edit::detail
