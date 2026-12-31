// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/value.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/inline_table.hpp"

namespace ib::toml_edit
{

/// what is on the right of a `=`
class Value
{
    using Inn = Variant<Formatted<String>, Formatted<i64>, Formatted<f64>, Formatted<bool>, Formatted<Datetime>, Array,
        InlineTable>;
    Inn m_inn;

public:
    enum class Kind : u8
    {
        String,
        Integer,
        Float,
        Boolean,
        Datetime,
        Array,
        InlineTable,
    };

public:
    Value(const char* val) : Value{Str{val}} {}
    Value(Str val) : Value{ib::String::from(val)} {}
    Value(ib::String val) : m_inn{Formatted<ib::String>{mem::move(val)}} {}

    /// every integer type that fits
    template <trait::int_ T>
        requires(trait::sint_<T> || sizeof(T) < sizeof(i64))
    Value(T val) : m_inn{Formatted<i64>{i64(val)}}
    {
    }

    Value(f64 val) : m_inn{Formatted<f64>{val}} {}

    template <trait::same_<bool> T>
    Value(T val) : m_inn{Formatted<bool>{val}}
    {
    }

    Value(toml_datetime::Datetime val) : m_inn{Formatted<toml_datetime::Datetime>{val}} {}
    Value(Date val) : Value{toml_datetime::Datetime::from(val)} {}
    Value(Time val) : Value{toml_datetime::Datetime::from(val)} {}
    Value(toml_edit::Array val) : m_inn{mem::move(val)} {}
    Value(toml_edit::InlineTable val) : m_inn{mem::move(val)} {}

    Value(Formatted<ib::String> val) : m_inn{mem::move(val)} {}
    Value(Formatted<i64> val) : m_inn{mem::move(val)} {}
    Value(Formatted<f64> val) : m_inn{mem::move(val)} {}
    Value(Formatted<bool> val) : m_inn{mem::move(val)} {}
    Value(Formatted<toml_datetime::Datetime> val) : m_inn{mem::move(val)} {}

    ~Value();
    Value(Value&& other);
    Value& operator=(Value&& other);

    /// parses a value, what is around it is dropped
    static auto from_str(Str s, const ParseOptions& opts = {}) -> Result<Value, TomlError>;

    auto clone() const -> Value;

public:
    auto kind() const -> Kind { return Kind(m_inn.tag()); }

    /// the name of the type in TOML
    auto type_name() const -> Str;

    auto as_str() const -> Option<Str>;
    auto as_integer() const -> Option<i64>;
    auto as_float() const -> Option<f64>;
    auto as_bool() const -> Option<bool>;
    auto as_datetime() const -> Option<const toml_datetime::Datetime&>;

    auto as_array() const -> Option<const toml_edit::Array&> { return m_inn.as<toml_edit::Array>(); }

    auto as_array_mut() -> Option<toml_edit::Array&> { return m_inn.as_mut<toml_edit::Array>(); }

    auto as_inline_table() const -> Option<const toml_edit::InlineTable&> { return m_inn.as<toml_edit::InlineTable>(); }

    auto as_inline_table_mut() -> Option<toml_edit::InlineTable&> { return m_inn.as_mut<toml_edit::InlineTable>(); }

    /// a scalar with its formatting, `T` is `String`, `i64`, `f64`, `bool` or `Datetime`
    template <typename T>
    auto as_formatted() const -> Option<const Formatted<T>&>
    {
        return m_inn.as<Formatted<T>>();
    }

    template <typename T>
    auto as_formatted_mut() -> Option<Formatted<T>&>
    {
        return m_inn.as_mut<Formatted<T>>();
    }

    auto is_str() const -> bool { return this->kind() == Kind::String; }

    auto is_integer() const -> bool { return this->kind() == Kind::Integer; }

    auto is_float() const -> bool { return this->kind() == Kind::Float; }

    auto is_bool() const -> bool { return this->kind() == Kind::Boolean; }

    auto is_datetime() const -> bool { return this->kind() == Kind::Datetime; }

    auto is_array() const -> bool { return this->kind() == Kind::Array; }

    auto is_inline_table() const -> bool { return this->kind() == Kind::InlineTable; }

public:
    auto decor() const IB_LIFETIMEBOUND -> const Decor&;
    auto decor_mut() IB_LIFETIMEBOUND -> Decor&;

    /// the value with something else around it
    auto decorated(RawString prefix, RawString suffix) && -> Value;

    /// where it is in a read-only `Document`
    auto span() const -> Option<Range<usize>>;

    /// calls `f` with the `Formatted`, `Array` or `InlineTable` that it is
    void visit(auto&& f) const { m_inn.map(f); }

    void visit_mut(auto&& f) { m_inn.map_mut(f); }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        auto out = ib::String{};
        this->encode(out, "", "");
        f.write_str(out.as_str());
    }

public:
    void despan(const Arc<ib::String>& input);
    void encode(ib::String& out, Str default_prefix, Str default_suffix) const;
};

}  // namespace ib::toml_edit
