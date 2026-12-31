// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/de/value.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/de/value.hpp"

namespace ib::toml_edit::de
{

auto ItemNode::Map::next() -> Option<serde::NodeEntry<ItemNode>>
{
    const auto entry = m_iter.next();
    if (!entry)
    {
        return {};
    }
    return serde::NodeEntry<ItemNode>{entry->get<0>().get(), entry->get<0>().span(), ItemNode{entry->get<1>()}};
}

auto ItemNode::kind() const -> serde::Kind
{
    if (m_item->is_table_like())
    {
        return serde::Kind::Map;
    }
    if (m_item->is_array_of_tables())
    {
        return serde::Kind::Seq;
    }
    const auto val = m_item->as_value();
    if (!val)
    {
        return serde::Kind::None;
    }
    switch (val->kind())
    {
        case Value::Kind::String:
            return serde::Kind::String;
        case Value::Kind::Integer:
            return serde::Kind::Int;
        case Value::Kind::Float:
            return serde::Kind::Float;
        case Value::Kind::Boolean:
            return serde::Kind::Bool;
        case Value::Kind::Datetime:
            return serde::Kind::Datetime;
        case Value::Kind::Array:
            return serde::Kind::Seq;
        case Value::Kind::InlineTable:
            break;
    }
    return serde::Kind::Map;
}

auto ItemNode::seq() const -> Seq
{
    const auto array = m_item->as_array();
    const auto& items = array ? detail::Access::values(*array) : detail::Access::values(*m_item->as_array_of_tables());
    return Seq{Slice<const Item>{items.as_ptr(), items.len()}};
}

auto ItemNode::map() const -> Map
{
    const auto table = m_item->as_table();
    return Map{table ? detail::Access::items(*table) : detail::Access::items(*m_item->as_inline_table())};
}

auto ValueDeserializer::from_str(Str s) -> Result<ValueDeserializer, Error>
{
    auto res = Value::from_str(s);
    _TRY(res);
    return ValueDeserializer{Item{res.unwrap_unchecked()}};
}

}  // namespace ib::toml_edit::de
