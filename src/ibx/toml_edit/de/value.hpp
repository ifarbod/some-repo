// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/de/{array,key,table,table_enum,value}.rs to the ib standard
// library (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/de_tree.hpp"
#include "toml_edit/de/error.hpp"
#include "toml_edit/document.hpp"

namespace ib::toml_edit::de
{

/// an item, for `serde::NodeDeserializer`: it is the deserializer of upstream's values, arrays, tables and variants
class ItemNode : public serde::NodeBase
{
    const Item* m_item;

public:
    using Error = de::Error;
    static constexpr bool VALIDATES_VARIANTS = true;

    class Seq
    {
        Slice<const Item> m_items;
        usize m_pos = 0;

    public:
        explicit Seq(Slice<const Item> items) : m_items{items} {}

        auto next() -> Option<ItemNode>
        {
            return m_pos < m_items.len() ? Option<ItemNode>{ItemNode{m_items[m_pos++]}} : Option<ItemNode>{};
        }

        auto len() const -> usize { return m_items.len(); }
    };

    class Map
    {
        const KeyValuePairs* m_items;
        KeyValuePairs::Iter m_iter;

    public:
        explicit Map(const KeyValuePairs& items) : m_items{&items}, m_iter{items.iter()} {}

        auto next() -> Option<serde::NodeEntry<ItemNode>>;

        auto len() const -> usize { return m_items->len(); }
    };

    explicit ItemNode(const Item& item) : m_item{&item} {}

    static auto custom_error(Str msg) -> Error { return Error::custom(String::from(msg)); }

    static void set_span(Error& error, Option<Range<usize>> span) { error.set_span(span); }

    static auto has_span(const Error& error) -> bool { return error.span().is_some(); }

    static void add_key(Error& error, Str key) { error.add_key(String::from(key)); }

    auto item() const -> const Item& { return *m_item; }

    auto span() const -> Option<Range<usize>> { return m_item->span(); }

    auto type_name() const -> Str { return m_item->type_name(); }

    auto not_empty_seq() const -> Str { return m_item->is_array() ? "expected empty table" : "expected empty array"; }

    auto kind() const -> serde::Kind;

    auto as_bool() const -> bool { return *m_item->as_bool(); }

    auto as_int() const -> Result<serde::Int, Error> { return serde::Int::from(i64(*m_item->as_integer())); }

    auto as_float() const -> Result<f64, Error> { return f64(*m_item->as_float()); }

    auto as_str() const -> Str { return *m_item->as_str(); }

    auto datetime_string() const -> String { return string::format("{}", *m_item->as_datetime()); }

    auto seq() const -> Seq;
    auto map() const -> Map;
};

/// deserializes a value
class ValueDeserializer
{
    Item m_input;

public:
    using Error = de::Error;

    explicit ValueDeserializer(Item input) : m_input{mem::move(input)} {}

    static auto from_str(Str s) -> Result<ValueDeserializer, Error>;

    template <typename T>
    auto deserialize() const -> Result<T, Error>
    {
        return serde::NodeDeserializer{ItemNode{m_input}}.template deserialize_any<T>();
    }
};

}  // namespace ib::toml_edit::de
