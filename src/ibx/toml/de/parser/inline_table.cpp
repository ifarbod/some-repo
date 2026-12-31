// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/parser/inline_table.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/de/parser/parser.hpp"

namespace ib::toml::de::parser
{

static auto descend_path(DeTable& root, Slice<const Spanned<DeString>> path, Input& input) -> DeTable*
{
    auto table = &root;
    for (const auto& key : path)
    {
        auto item = table->get_mut(key);
        if (!item)
        {
            table = &parser::insert_implicit(*table, key, true, true);
            continue;
        }
        auto inner = (*item)->as_table_mut();
        if (!inner)
        {
            input.not_extendable(key, (*item)->type_str(), item->span());
            return nullptr;
        }
        // "using dotted keys to redefine tables already defined in [table] form is not allowed"
        if (!Access::is_implicit(*inner))
        {
            input.duplicate_key(key);
            return nullptr;
        }
        table = &*inner;
    }
    return table;
}

static void finish_value(KeyPath key, Option<Spanned<DeValue>> val, DeTable& result, Input& input)
{
    if (!key.key || !val)
    {
        return;
    }
    const auto table = descend_path(result, key.path.as_slice(), input);
    if (!table)
    {
        return;
    }
    // "using dotted keys to redefine tables already defined in [table] form is not allowed"
    if (Access::is_dotted(*table) == key.path.is_empty())
    {
        return input.duplicate_key(*key.key);
    }
    if (const auto existing = table->get_key_value(*key.key))
    {
        return input.duplicate_key(*key.key, parser::to_span(existing->get<0>().span()));
    }
    table->insert(mem::move(*key.key), mem::move(*val));
}

auto on_inline_table(const Event& open_event, Input& input) -> Spanned<DeValue>
{
    auto result = DeTable{};
    Access::is_inline(result) = true;
    auto close_span = open_event.span();
    auto key = KeyPath{};
    auto val = Option<Spanned<DeValue>>{};

    while (const auto event = input.next())
    {
        close_span = event->span();
        const auto kind = event->kind();
        if (kind == EventKind::SimpleKey)
        {
            auto new_key = parser::on_key(*event, input);
            if (new_key.key)
            {
                key = mem::move(new_key);
            }
        }
        else if (kind == EventKind::InlineTableOpen)
        {
            val = Option<Spanned<DeValue>>{parser::on_inline_table(*event, input)};
        }
        else if (kind == EventKind::ArrayOpen)
        {
            val = Option<Spanned<DeValue>>{parser::on_array(*event, input)};
        }
        else if (kind == EventKind::Scalar)
        {
            val = Option<Spanned<DeValue>>{parser::on_scalar(*event, input)};
        }
        else if (kind == EventKind::ValueSep || kind == EventKind::InlineTableClose)
        {
            finish_value(mem::take(key), mem::take(val), result, input);
            if (kind == EventKind::InlineTableClose)
            {
                break;
            }
        }
        else if (kind != EventKind::KeyValSep && kind != EventKind::Error && kind != EventKind::Whitespace &&
                 kind != EventKind::Comment && kind != EventKind::Newline)
        {
            break;
        }
    }
    return {Range<usize>{open_event.span().start(), close_span.end()}, DeValue{mem::move(result)}};
}

}  // namespace ib::toml::de::parser
