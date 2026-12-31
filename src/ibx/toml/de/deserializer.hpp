// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/deserializer/{mod,array,key,table,table_enum,value}.rs to the ib
// standard library (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/de_tree.hpp"
#include "toml/de/parser/devalue.hpp"

namespace ib::toml::de
{

/// a value, for `serde::NodeDeserializer`: it is the deserializer of upstream's values, arrays, tables and variants
class DeValueNode : public serde::NodeBase
{
    // one of them
    const DeValue* m_value = nullptr;
    const DeTable* m_table = nullptr;
    Range<usize> m_span;

public:
    using Error = de::Error;
    static constexpr bool VALIDATES_VARIANTS = true;

    class Seq
    {
        Slice<const Spanned<DeValue>> m_items;
        usize m_pos = 0;

    public:
        explicit Seq(Slice<const Spanned<DeValue>> items) : m_items{items} {}

        auto next() -> Option<DeValueNode>
        {
            return m_pos < m_items.len() ? Option<DeValueNode>{DeValueNode{m_items[m_pos++]}} : Option<DeValueNode>{};
        }

        auto len() const -> usize { return m_items.len(); }
    };

    class Map
    {
        const DeTable* m_table;
        DeTable::Iter m_iter;

    public:
        explicit Map(const DeTable& table) : m_table{&table}, m_iter{table.iter()} {}

        auto next() -> Option<serde::NodeEntry<DeValueNode>>;

        auto len() const -> usize { return m_table->len(); }
    };

    explicit DeValueNode(const Spanned<DeValue>& value) : m_value{&*value}, m_span{value.span()} {}

    explicit DeValueNode(const Spanned<DeTable>& table) : m_table{&*table}, m_span{table.span()} {}

    static auto custom_error(Str msg) -> Error { return Error::custom(String::from(msg), {}); }

    static void set_span(Error& error, Option<Range<usize>> span) { error.set_span(span); }

    static auto has_span(const Error& error) -> bool { return error.span().is_some(); }

    static void add_key(Error& error, Str key) { error.add_key(String::from(key)); }

    auto span() const -> Option<Range<usize>> { return m_span; }

    auto type_name() const -> Str { return m_table ? "table" : m_value->type_str(); }

    auto kind() const -> serde::Kind;

    auto as_bool() const -> bool { return *m_value->as_bool(); }

    auto as_int() const -> Result<serde::Int, Error>;
    auto as_float() const -> Result<f64, Error>;

    auto as_str() const -> Str { return *m_value->as_str(); }

    auto borrowed_str() const -> Option<Str> { return m_value ? m_value->as_borrowed_str() : Option<Str>{}; }

    auto datetime_string() const -> String { return string::format("{}", *m_value->as_datetime()); }

    auto seq() const -> Seq { return Seq{m_value->as_array()->as_slice()}; }

    auto map() const -> Map { return Map{m_table ? *m_table : *m_value->as_table()}; }
};

/// deserializes a document
class Deserializer
{
    Spanned<DeTable> m_root;
    Option<Str> m_raw{};

public:
    using Error = de::Error;

    /// the errors do not show the source, see `Error::set_input`
    explicit Deserializer(Spanned<DeTable> root) : m_root{mem::move(root)} {}

    /// `raw` has to live as long as the deserializer, and as the strings that are read as a `Str`
    static auto parse(Str raw IB_LIFETIMEBOUND, const ParseOptions& opts = {}) -> Result<Deserializer, Error>
    {
        auto root = de::parse_table(raw, opts);
        _TRY(root);
        auto res = Deserializer{root.unwrap_unchecked()};
        res.m_raw = raw;
        return res;
    }

    template <typename T>
    auto deserialize() const -> Result<T, Error>
    {
        auto res = serde::NodeDeserializer{DeValueNode{m_root}}.template deserialize_any<T>();
        if (res.is_err())
        {
            auto error = res.unwrap_err_unchecked();
            error.set_input(m_raw);
            return error;
        }
        return res;
    }
};

/// deserializes a value, as it is on the right of a `=`. the errors of `deserialize` do not show the source, see
/// `Error::set_input`
class ValueDeserializer
{
    Spanned<DeValue> m_input;

public:
    using Error = de::Error;

    explicit ValueDeserializer(Spanned<DeValue> input) : m_input{mem::move(input)} {}

    static auto parse(Str raw IB_LIFETIMEBOUND, const ParseOptions& opts = {}) -> Result<ValueDeserializer, Error>
    {
        auto input = DeValue::parse(raw, opts);
        _TRY(input);
        return ValueDeserializer{input.unwrap_unchecked()};
    }

    template <typename T>
    auto deserialize() const -> Result<T, Error>
    {
        return serde::NodeDeserializer{DeValueNode{m_input}}.template deserialize_any<T>();
    }
};

}  // namespace ib::toml::de
