// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/value.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/item.hpp"
#include "toml_edit/parser/parser.hpp"

namespace ib::toml_edit
{

Value::~Value() = default;
Value::Value(Value&& other) = default;
Value& Value::operator=(Value&& other) = default;

auto Value::from_str(Str s, const ParseOptions& opts) -> Result<Value, TomlError>
{
    const auto source = toml_parser::Source{s};
    auto sink = TomlSink{source, true};
    auto val = parser::parse_value(source, sink, opts);
    if (!sink.errors().is_empty())
    {
        return sink.errors().remove(0);
    }
    // only what it is, not what is around it
    val.decor_mut().clear();
    val.despan(Arc<ib::String>::new_(ib::String::from(s)));
    return val;
}

auto Value::clone() const -> Value
{
    auto res = Option<Value>{};
    m_inn.map([&](const auto& val) { res = Option<Value>{Value{val.clone()}}; });
    return mem::move(res).unwrap();
}

auto Value::type_name() const -> Str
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
        case Kind::InlineTable:
            return "inline table";
    }
    return {};
}

auto Value::as_str() const -> Option<Str>
{
    const auto val = m_inn.as<Formatted<ib::String>>();
    return val ? Option<Str>{val->value().as_str()} : Option<Str>{};
}

auto Value::as_integer() const -> Option<i64>
{
    const auto val = m_inn.as<Formatted<i64>>();
    return val ? Option<i64>{val->value()} : Option<i64>{};
}

auto Value::as_float() const -> Option<f64>
{
    const auto val = m_inn.as<Formatted<f64>>();
    return val ? Option<f64>{val->value()} : Option<f64>{};
}

auto Value::as_bool() const -> Option<bool>
{
    const auto val = m_inn.as<Formatted<bool>>();
    return val ? Option<bool>{val->value()} : Option<bool>{};
}

auto Value::as_datetime() const -> Option<const toml_datetime::Datetime&>
{
    const auto val = m_inn.as<Formatted<toml_datetime::Datetime>>();
    return val ? Option<const toml_datetime::Datetime&>{val->value()} : Option<const toml_datetime::Datetime&>{};
}

auto Value::decor() const -> const Decor&
{
    const Decor* res = nullptr;
    m_inn.map([&](const auto& val) { res = &val.decor(); });
    return *res;
}

auto Value::decor_mut() -> Decor&
{
    Decor* res = nullptr;
    m_inn.map_mut([&](auto& val) { res = &val.decor_mut(); });
    return *res;
}

auto Value::decorated(RawString prefix, RawString suffix) && -> Value
{
    this->decor_mut() = Decor{mem::move(prefix), mem::move(suffix)};
    return mem::move(*this);
}

auto Value::span() const -> Option<Range<usize>>
{
    auto res = Option<Range<usize>>{};
    m_inn.map([&](const auto& val) { res = val.span(); });
    return res;
}

void Value::despan(const Arc<ib::String>& input)
{
    m_inn.map_mut([&](auto& val) { val.despan(input); });
}

void Value::encode(ib::String& out, Str default_prefix, Str default_suffix) const
{
    m_inn.map([&](const auto& val) { val.encode(out, default_prefix, default_suffix); });
}

}  // namespace ib::toml_edit
