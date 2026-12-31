// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/value.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/de_tree.hpp"
#include "ib/serde/ser_tree.hpp"
#include "toml/de/error.hpp"
#include "toml/map.hpp"
#include "toml/ser/error.hpp"
#include "toml_datetime.hpp"

namespace ib::toml
{

using toml_datetime::Date;
using toml_datetime::Datetime;
using toml_datetime::DatetimeParseError;
using toml_datetime::Offset;
using toml_datetime::Time;

using Array = Vec<Value>;

using Table = Map<String, Value>;

/// any TOML value
class Value
{
    using Inn = Variant<String, i64, f64, bool, Datetime, Vec<Value>, Map<String, Value>>;
    Inn m_inn;

public:
    // the enumerators are named like the types of `toml`
    IB_WARNING_DISABLE_GCC_PUSH("-Wshadow")
    enum class Kind : u8
    {
        String,
        Integer,
        Float,
        Boolean,
        Datetime,
        Array,
        Table,
    };
    IB_WARNING_DISABLE_GCC_POP

public:
    Value(const char* val) : Value{Str{val}} {}
    Value(Str val) : Value{ib::String::from(val)} {}
    Value(ib::String val) : m_inn{mem::move(val)} {}

    /// every integer type that fits
    template <trait::int_ T>
        requires(trait::sint_<T> || sizeof(T) < sizeof(i64))
    Value(T val) : m_inn{i64(val)}
    {
    }

    Value(f64 val) : m_inn{val} {}

    template <trait::same_<bool> T>
    Value(T val) : m_inn{val}
    {
    }

    Value(toml_datetime::Datetime val) : m_inn{mem::move(val)} {}
    Value(Date val) : Value{toml_datetime::Datetime::from(val)} {}
    Value(Time val) : Value{toml_datetime::Datetime::from(val)} {}
    Value(toml::Array val) : m_inn{mem::move(val)} {}
    Value(toml::Table val) : m_inn{mem::move(val)} {}

    /// an array of anything that a value can be created from
    template <typename T>
        requires(!trait::same_<T, Value>)
    static auto from_vec(Vec<T> vals) -> Value
    {
        auto res = toml::Array::with_capacity(vals.len());
        for (auto& val : vals)
        {
            res.push(Value{mem::move(val)});
        }
        return res;
    }

    /// a table of the entries of any map
    static auto from_map(const auto& map) -> Value
    {
        auto res = toml::Table{};
        map.iter().for_each(
            [&](const auto& x)
            {
                res.insert(ib::String::from(str::AsStr::as_str(x.template get<0>())),
                    Value{collections::detail::clone(x.template get<1>())});
            });
        return res;
    }

    ~Value();
    Value(Value&& other);
    Value& operator=(Value&& other);

    /// parses a value
    static auto from_str(Str s) -> Result<Value, de::Error>;

    /// serializes a structure into a value
    static auto try_from(const auto& val) -> Result<Value, ser::Error>;

    /// deserializes a structure from the value
    template <typename T>
    auto try_into() const -> Result<T, de::Error>;

public:
    auto kind() const -> Kind { return Kind(m_inn.tag()); }

    auto same_type(const Value& other) const -> bool { return this->kind() == other.kind(); }

    /// the name of the type in TOML
    auto type_str() const -> Str;

    auto as_str() const -> Option<Str>;
    auto as_integer() const -> Option<i64>;
    auto as_float() const -> Option<f64>;
    auto as_bool() const -> Option<bool>;

    auto as_datetime() const -> Option<const toml_datetime::Datetime&> { return m_inn.as<toml_datetime::Datetime>(); }

    auto as_array() const -> Option<const toml::Array&> { return m_inn.as<toml::Array>(); }

    auto as_array_mut() -> Option<toml::Array&> { return m_inn.as_mut<toml::Array>(); }

    auto as_table() const -> Option<const toml::Table&> { return m_inn.as<toml::Table>(); }

    auto as_table_mut() -> Option<toml::Table&> { return m_inn.as_mut<toml::Table>(); }

    auto is_str() const -> bool { return this->kind() == Kind::String; }

    auto is_integer() const -> bool { return this->kind() == Kind::Integer; }

    auto is_float() const -> bool { return this->kind() == Kind::Float; }

    auto is_bool() const -> bool { return this->kind() == Kind::Boolean; }

    auto is_datetime() const -> bool { return this->kind() == Kind::Datetime; }

    auto is_array() const -> bool { return this->kind() == Kind::Array; }

    auto is_table() const -> bool { return this->kind() == Kind::Table; }

public:
    /// an element of an array
    auto get(trait::int_ auto idx) const -> Option<const Value&> { return this->get_index(usize(idx)); }

    auto get_mut(trait::int_ auto idx) -> Option<Value&> { return this->get_index_mut(usize(idx)); }

    /// a value of a table
    auto get(Str key) const -> Option<const Value&>;
    auto get_mut(Str key) -> Option<Value&>;

    /// an element of an array or a value of a table, which has to exist
    auto operator[](trait::int_ auto idx) const IB_LIFETIMEBOUND->const Value& { return Value::found(this->get(idx)); }

    auto operator[](trait::int_ auto idx) IB_LIFETIMEBOUND->Value& { return Value::found(this->get_mut(idx)); }

    auto operator[](Str key) const IB_LIFETIMEBOUND->const Value& { return Value::found(this->get(key)); }

    auto operator[](Str key) IB_LIFETIMEBOUND->Value& { return Value::found(this->get_mut(key)); }

    auto operator[](const char* key) const IB_LIFETIMEBOUND->const Value& { return (*this)[Str{key}]; }

    auto operator[](const char* key) IB_LIFETIMEBOUND->Value& { return (*this)[Str{key}]; }

public:
    // trait: Clone
    auto clone() const -> Value;

    // trait: ops::Eq
    auto operator==(const Value& other) const -> bool;

    /// the value as it is written on the right of a `=`, tables are inline
    auto to_string() const -> ib::String;

    // trait: fmt::Display
    void fmt(auto& f) const { f.write_str(this->to_string().as_str()); }

    // trait: serde::Serialize
    void serialize(auto& ser) const
    {
        m_inn.map([&](const auto& val) { ser.serialize_any(val); });
    }

    // trait: serde::Deserialize
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Value>;

private:
    auto get_index(usize idx) const -> Option<const Value&>;
    auto get_index_mut(usize idx) -> Option<Value&>;

    template <typename T>
    static auto found(Option<T&> val) -> T&
    {
        ib::assert_(val.is_some(), "Value: index not found");
        return *val;
    }

    // the values of a node recurse on their own, the frames of `NodeDeserializer` would need several times the stack

    friend struct detail::TableOps<Value>;

    template <typename N>
    static auto from_node(const N& node) -> Result<Value, typename N::Error>;

    template <typename N>
    static auto from_scalar(const N& node) -> Result<Value, typename N::Error>;

    /// adds the elements to `items`
    template <typename N>
    static auto read_seq(const N& node, toml::Array& items) -> Option<typename N::Error>;

    /// adds the entries to `table`
    template <typename N>
    static auto read_map(const N& node, toml::Table& table) -> Option<typename N::Error>;
};

namespace detail
{

/// a value, for `serde::NodeDeserializer`: it is the deserializer of upstream's values and tables
class ValueNode : public serde::NodeBase
{
    // one of them
    const Value* m_value = nullptr;
    const Table* m_table = nullptr;

public:
    using Error = de::Error;
    static constexpr bool PARSES_KEYS = false;
    static constexpr bool DATETIME_IS_STR = true;
    static constexpr bool REJECTS_REST = true;

    class Seq
    {
        Slice<const Value> m_items;
        usize m_pos = 0;

    public:
        explicit Seq(Slice<const Value> items) : m_items{items} {}

        auto next() -> Option<ValueNode>
        {
            return m_pos < m_items.len() ? Option<ValueNode>{ValueNode{m_items[m_pos++]}} : Option<ValueNode>{};
        }

        auto len() const -> usize { return m_items.len(); }
    };

    class Map
    {
        const Table* m_table;
        Table::Iter m_iter;

    public:
        explicit Map(const Table& table) : m_table{&table}, m_iter{table.iter()} {}

        auto next() -> Option<serde::NodeEntry<ValueNode>>
        {
            const auto entry = m_iter.next();
            return entry
                       ? Option<serde::NodeEntry<ValueNode>>{{entry->get<0>().as_str(), {}, ValueNode{entry->get<1>()}}}
                       : Option<serde::NodeEntry<ValueNode>>{};
        }

        auto len() const -> usize { return m_table->len(); }
    };

    explicit ValueNode(const Value& value) : m_value{&value} {}

    explicit ValueNode(const Table& table) : m_table{&table} {}

    static auto custom_error(Str msg) -> Error { return Error::custom(String::from(msg), {}); }

    static void add_key(Error& error, Str key) { error.add_key(String::from(key)); }

    auto type_name() const -> Str { return m_table ? "table" : m_value->type_str(); }

    /// the message is another one
    auto not_an_enum() const -> Str { return ""; }

    auto kind() const -> serde::Kind;

    auto as_bool() const -> bool { return *m_value->as_bool(); }

    auto as_int() const -> Result<serde::Int, Error> { return serde::Int::from(i64(*m_value->as_integer())); }

    auto as_float() const -> Result<f64, Error> { return f64(*m_value->as_float()); }

    auto as_str() const -> Str { return *m_value->as_str(); }

    auto datetime_string() const -> String { return string::format("{}", *m_value->as_datetime()); }

    auto seq() const -> Seq { return Seq{m_value->as_array()->as_slice()}; }

    auto map() const -> Map { return Map{m_table ? *m_table : *m_value->as_table()}; }
};

/// creates the values of a `serde::TreeSerializer`
struct ValueBuilder
{
    using Value = toml::Value;
    using Error = ser::Error;
    using Map = Table;
    static constexpr bool KEYS_ARE_STRINGS = true;

public:
    static auto from_bool(bool val) -> Value { return val; }

    static auto from_int(i64 val) -> Value { return val; }

    static auto from_float(f64 val) -> Value { return val; }

    static auto from_str(Str val) -> Value { return val; }

    static auto from_datetime(const Datetime& val) -> Value { return Datetime(val); }

    static auto from_seq(Array items) -> Value { return items; }

    static auto from_map(Map map) -> Value { return map; }

    static void insert(Map& map, String key, Value val) { map.insert(mem::move(key), mem::move(val)); }

    static auto custom_error(String msg) -> Error { return Error::custom(mem::move(msg)); }

    static auto unsupported_type(Str name) -> Error { return Error::unsupported_type(name); }

    static auto unsupported_none() -> Error { return Error::unsupported_none(); }

    static auto key_not_string() -> Error { return Error::key_not_string(); }

    static auto u64_out_of_range() -> Error { return Error::custom(String::from("u64 value was too large")); }
};

}  // namespace detail

auto Value::try_from(const auto& val) -> Result<Value, ser::Error>
{
    auto ser = serde::TreeSerializer<detail::ValueBuilder>{};
    ser.serialize_any(val);
    return mem::move(ser).finish();
}

template <typename T>
auto Value::try_into() const -> Result<T, de::Error>
{
    return serde::NodeDeserializer{detail::ValueNode{*this}}.template deserialize_any<T>();
}

template <typename D>
auto Value::deserialize(D& des) -> D::template Result<Value>
{
    if constexpr (requires { des.node(); })
    {
        return Value::from_node(des.node());
    }
    else
    {
        auto res = des.deserialize_content();
        _TRY(res);
        const auto content = res.unwrap_unchecked();
        return serde::from_content<Value, D>(content);
    }
}

template <typename N>
auto Value::from_node(const N& node) -> Result<Value, typename N::Error>
{
    if (node.kind() == serde::Kind::Seq)
    {
        auto items = toml::Array{};
        if (auto error = Value::read_seq(node, items))
        {
            return error.unwrap_unchecked();
        }
        return Value{mem::move(items)};
    }
    if (node.kind() == serde::Kind::Map)
    {
        auto table = toml::Table{};
        if (auto error = Value::read_map(node, table))
        {
            return error.unwrap_unchecked();
        }
        return Value{mem::move(table)};
    }
    return Value::from_scalar(node);
}

template <typename N>
auto Value::read_seq(const N& node, toml::Array& items) -> Option<typename N::Error>
{
    auto seq = node.seq();
    while (const auto item = seq.next())
    {
        auto res = Value::from_node(*item);
        if (res.is_err())
        {
            auto error = res.unwrap_err_unchecked();
            N::has_span(error) ? void() : N::set_span(error, item->span());
            return error;
        }
        items.push(res.unwrap_unchecked());
    }
    return {};
}

template <typename N>
auto Value::read_map(const N& node, toml::Table& table) -> Option<typename N::Error>
{
    auto map = node.map();
    while (const auto entry = map.next())
    {
        auto res = Value::from_node(entry->val);
        if (res.is_err())
        {
            auto error = res.unwrap_err_unchecked();
            N::has_span(error) ? void() : N::set_span(error, entry->val.span());
            N::add_key(error, entry->key);
            return error;
        }
        if (table.insert(ib::String::from(entry->key), res.unwrap_unchecked()))
        {
            return N::custom_error(string::format("duplicate key: `{}`", entry->key).as_str());
        }
    }
    return {};
}

template <typename N>
auto Value::from_scalar(const N& node) -> Result<Value, typename N::Error>
{
    auto des = serde::NodeDeserializer{node};
    switch (node.kind())
    {
        case serde::Kind::Bool:
            return Value{node.as_bool()};
        case serde::Kind::Int:
        {
            auto res = node.as_int();
            _TRY(res);
            const auto val = res.unwrap_unchecked();
            if (const auto small = val.template to<i64>())
            {
                return Value{*small};
            }
            if (val.template to<u64>())
            {
                return N::custom_error("u64 value was too large");
            }
            const auto is_signed = val.neg || val.abs <= ~serde::u128{0} >> 1U;
            const auto unexpected = string::format("integer `{}` as {}", val, is_signed ? "i128" : "u128");
            return N::custom_error(serde::invalid_type(unexpected.as_str(), "any valid TOML value").as_str());
        }
        case serde::Kind::Float:
        {
            auto res = node.as_float();
            _TRY(res);
            return Value{f64(res.unwrap_unchecked())};
        }
        case serde::Kind::String:
            return Value{node.as_str()};
        case serde::Kind::Datetime:
        {
            auto res = toml_datetime::Datetime::deserialize(des);
            _TRY(res);
            return Value{res.unwrap_unchecked()};
        }
        default:
            return des.invalid_type("any valid TOML value");
    }
}

}  // namespace ib::toml

#include "toml/table.hpp"
