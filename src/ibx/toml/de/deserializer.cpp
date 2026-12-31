// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/deserializer/value.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/de/deserializer.hpp"

namespace ib::toml::de
{

auto DeValueNode::Map::next() -> Option<serde::NodeEntry<DeValueNode>>
{
    const auto entry = m_iter.next();
    if (!entry)
    {
        return {};
    }
    const auto& key = entry->get<0>();
    return serde::NodeEntry<DeValueNode>{key.as_str(), key.span(), DeValueNode{entry->get<1>()}, key->is_borrowed()};
}

auto DeValueNode::kind() const -> serde::Kind
{
    if (m_table)
    {
        return serde::Kind::Map;
    }
    switch (m_value->kind())
    {
        case DeValue::Kind::String:
            return serde::Kind::String;
        case DeValue::Kind::Integer:
            return serde::Kind::Int;
        case DeValue::Kind::Float:
            return serde::Kind::Float;
        case DeValue::Kind::Boolean:
            return serde::Kind::Bool;
        case DeValue::Kind::Datetime:
            return serde::Kind::Datetime;
        case DeValue::Kind::Array:
            return serde::Kind::Seq;
        case DeValue::Kind::Table:
            break;
    }
    return serde::Kind::Map;
}

auto DeValueNode::as_int() const -> Result<serde::Int, Error>
{
    const auto res = m_value->as_integer()->to_int();
    if (!res)
    {
        return Error::custom(String::from("integer number overflowed"), m_span);
    }
    return serde::Int{*res};
}

auto DeValueNode::as_float() const -> Result<f64, Error>
{
    const auto res = m_value->as_float()->to_f64();
    if (!res)
    {
        return Error::custom(String::from("floating-point number overflowed"), m_span);
    }
    return f64{*res};
}

}  // namespace ib::toml::de
