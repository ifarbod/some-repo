// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/parser/devalue.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/serde.hpp"
#include "toml/de/parser/detable.hpp"
#include "toml_datetime.hpp"

namespace ib::toml::de
{

using toml_datetime::Datetime;

/// an integer as it is written, without a prefix and underscores. it may be too large for every type
class DeInteger
{
    DeString m_inn{Str{"0"}};
    u32 m_radix = 10;

public:
    DeInteger() = default;
    DeInteger(DeString digits, u32 radix) : m_inn{mem::move(digits)}, m_radix{radix} {}

    /// none if it has more than 128 bits, or more than 64 if the compiler has no larger type
    auto to_int() const -> Option<serde::Int>;

    /// the digits, with a sign
    auto as_str() const IB_LIFETIMEBOUND -> Str { return m_inn.as_str(); }

    /// 2, 8, 10 or 16
    auto radix() const -> u32 { return m_radix; }

    void make_owned() { m_inn = DeString{mem::move(m_inn).into_owned()}; }

    auto clone() const -> DeInteger { return DeInteger{m_inn.clone(), m_radix}; }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        f.write_str(m_radix == 2 ? "0b" : (m_radix == 8 ? "0o" : (m_radix == 16 ? "0x" : "")));
        f.write_str(this->as_str());
    }
};

/// a float as it is written, without underscores
class DeFloat
{
    DeString m_inn{Str{"0.0"}};

public:
    DeFloat() = default;
    explicit DeFloat(DeString text) : m_inn{mem::move(text)} {}

    /// none if it is too large
    auto to_f64() const -> Option<f64>;

    auto as_str() const IB_LIFETIMEBOUND -> Str { return m_inn.as_str(); }

    void make_owned() { m_inn = DeString{mem::move(m_inn).into_owned()}; }

    auto clone() const -> DeFloat { return DeFloat{m_inn.clone()}; }

    // trait: fmt::Display
    void fmt(auto& f) const { f.write_str(this->as_str()); }
};

/// any TOML value, that refers to the input and knows where it is
class DeValue
{
    using Inn = Variant<DeString, DeInteger, DeFloat, bool, toml_datetime::Datetime, DeArray, DeTable>;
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

    struct Recovered;

public:
    /// the integer 0
    DeValue() : m_inn{DeInteger{}} {}
    explicit DeValue(DeString val) : m_inn{mem::move(val)} {}
    explicit DeValue(DeInteger val) : m_inn{mem::move(val)} {}
    explicit DeValue(DeFloat val) : m_inn{mem::move(val)} {}
    explicit DeValue(bool val) : m_inn{val} {}
    explicit DeValue(toml_datetime::Datetime val) : m_inn{mem::move(val)} {}
    explicit DeValue(DeArray val) : m_inn{mem::move(val)} {}
    explicit DeValue(DeTable val) : m_inn{mem::move(val)} {}

    ~DeValue();
    DeValue(DeValue&& other);
    DeValue& operator=(DeValue&& other);

    /// parses a value, that refers to the input
    static auto parse(Str input, const ParseOptions& opts = {}) -> Result<Spanned<DeValue>, Error>;

    /// parses as much as possible, and returns every error
    static auto parse_recoverable(Str input, const ParseOptions& opts = {}) -> Recovered;

    /// copies what is a part of the input
    void make_owned();

    auto clone() const -> DeValue;

public:
    auto kind() const -> Kind { return Kind(m_inn.tag()); }

    auto same_type(const DeValue& other) const -> bool { return this->kind() == other.kind(); }

    /// the name of the type in TOML
    auto type_str() const -> Str;

    auto as_integer() const -> Option<const DeInteger&> { return m_inn.as<DeInteger>(); }

    auto as_float() const -> Option<const DeFloat&> { return m_inn.as<DeFloat>(); }

    auto as_bool() const -> Option<bool>;
    auto as_str() const -> Option<Str>;

    /// the string, if it is a part of the input
    auto as_borrowed_str() const -> Option<Str>;

    auto as_datetime() const -> Option<const toml_datetime::Datetime&> { return m_inn.as<toml_datetime::Datetime>(); }

    auto as_array() const -> Option<const DeArray&> { return m_inn.as<DeArray>(); }

    auto as_array_mut() -> Option<DeArray&> { return m_inn.as_mut<DeArray>(); }

    auto as_table() const -> Option<const DeTable&> { return m_inn.as<DeTable>(); }

    auto as_table_mut() -> Option<DeTable&> { return m_inn.as_mut<DeTable>(); }

    auto is_integer() const -> bool { return this->kind() == Kind::Integer; }

    auto is_float() const -> bool { return this->kind() == Kind::Float; }

    auto is_bool() const -> bool { return this->kind() == Kind::Boolean; }

    auto is_str() const -> bool { return this->kind() == Kind::String; }

    auto is_datetime() const -> bool { return this->kind() == Kind::Datetime; }

    auto is_array() const -> bool { return this->kind() == Kind::Array; }

    auto is_table() const -> bool { return this->kind() == Kind::Table; }

    /// an element of an array
    auto get(trait::int_ auto idx) const -> Option<const Spanned<DeValue>&> { return this->get_index(usize(idx)); }

    /// a value of a table
    auto get(Str key) const -> Option<const Spanned<DeValue>&>;

    /// an element of an array or a value of a table, which has to exist
    auto operator[](trait::int_ auto idx) const IB_LIFETIMEBOUND->const Spanned<DeValue>&
    {
        return DeValue::found(this->get(idx));
    }

    auto operator[](Str key) const IB_LIFETIMEBOUND->const Spanned<DeValue>& { return DeValue::found(this->get(key)); }

    auto operator[](const char* key) const IB_LIFETIMEBOUND->const Spanned<DeValue>& { return (*this)[Str{key}]; }

private:
    auto get_index(usize idx) const -> Option<const Spanned<DeValue>&>;

    static auto found(Option<const Spanned<DeValue>&> val) -> const Spanned<DeValue>&;
};

struct DeValue::Recovered
{
    Spanned<DeValue> value;
    Vec<Error> errors;
};

struct RecoveredTable
{
    Spanned<DeTable> value;
    Vec<Error> errors;
};

}  // namespace ib::toml::de
