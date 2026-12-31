// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/{value,table}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/value.hpp"

#include "toml/de.hpp"
#include "toml/ser.hpp"

namespace ib::toml
{

Value::~Value() = default;
Value::Value(Value&& other) = default;
Value& Value::operator=(Value&& other) = default;

auto Value::from_str(Str s) -> Result<Value, de::Error>
{
    auto res = de::ValueDeserializer::parse(s);
    _TRY(res);
    return res.unwrap_unchecked().deserialize<Value>();
}

auto Value::type_str() const -> Str
{
    switch (this->kind())
    {
        case Kind::String:
            return "string";
        case Kind::Integer:
            return "integer";
        case Kind::Float:
            return "float";
        case Kind::Boolean:
            return "boolean";
        case Kind::Datetime:
            return "datetime";
        case Kind::Array:
            return "array";
        case Kind::Table:
            break;
    }
    return "table";
}

auto Value::as_str() const -> Option<Str>
{
    const auto val = m_inn.as<ib::String>();
    return val ? Option<Str>{val->as_str()} : Option<Str>{};
}

auto Value::as_integer() const -> Option<i64>
{
    const auto val = m_inn.as<i64>();
    return val ? Option<i64>{*val} : Option<i64>{};
}

auto Value::as_float() const -> Option<f64>
{
    const auto val = m_inn.as<f64>();
    return val ? Option<f64>{*val} : Option<f64>{};
}

auto Value::as_bool() const -> Option<bool>
{
    const auto val = m_inn.as<bool>();
    return val ? Option<bool>{*val} : Option<bool>{};
}

auto Value::get(Str key) const -> Option<const Value&>
{
    const auto table = this->as_table();
    return table ? table->get(key) : Option<const Value&>{};
}

auto Value::get_mut(Str key) -> Option<Value&>
{
    auto table = this->as_table_mut();
    return table ? table->get_mut(key) : Option<Value&>{};
}

auto Value::get_index(usize idx) const -> Option<const Value&>
{
    const auto array = this->as_array();
    return array && idx < array->len() ? Option<const Value&>{(*array)[idx]} : Option<const Value&>{};
}

auto Value::get_index_mut(usize idx) -> Option<Value&>
{
    auto array = this->as_array_mut();
    return array && idx < array->len() ? Option<Value&>{(*array)[idx]} : Option<Value&>{};
}

auto Value::clone() const -> Value
{
    auto res = Value{false};
    m_inn.map([&](const auto& val) { res = Value{collections::detail::clone(val)}; });
    return res;
}

auto Value::operator==(const Value& other) const -> bool
{
    if (!this->same_type(other))
    {
        return false;
    }
    if (const auto array = this->as_array())
    {
        const auto& other_array = *other.as_array();
        if (array->len() != other_array.len())
        {
            return false;
        }
        for (auto i = usize{0}; i < array->len(); ++i)
        {
            if (!((*array)[i] == other_array[i]))
            {
                return false;
            }
        }
        return true;
    }
    if (const auto val = m_inn.as<f64>())
    {
        // a NaN is not equal to itself
        return !(*val < *other.as_float()) && !(*other.as_float() < *val) && !__builtin_isnan(*val) &&
               !__builtin_isnan(*other.as_float());
    }
    auto res = false;
    m_inn.map(
        [&](const auto& val)
        {
            using T = typename serde::detail::RemoveCvref<decltype(val)>::Out;
            if constexpr (!trait::same_<T, toml::Array> && !trait::same_<T, f64>)
            {
                res = val == *other.m_inn.as<T>();
            }
        });
    return res;
}

auto Value::to_string() const -> ib::String
{
    auto out = ib::String{};
    auto ser = ser::ValueSerializer{out};
    ser.serialize_any(*this);
    return out;
}

auto detail::ValueNode::kind() const -> serde::Kind
{
    if (m_table)
    {
        return serde::Kind::Map;
    }
    switch (m_value->kind())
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
        case Value::Kind::Table:
            break;
    }
    return serde::Kind::Map;
}

auto detail::TableOps<Value>::from_str(Str s) -> Result<Table, de::Error>
{
    return de::from_str<Table>(s);
}

auto detail::TableOps<Value>::to_string(const Table& table) -> String
{
    return ser::to_string(table).unwrap();
}

}  // namespace ib::toml
