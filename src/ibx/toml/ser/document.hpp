// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/ser/document/{mod,array,array_of_tables,map}.rs to the ib standard
// library (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "toml/ser/document/buffer.hpp"
#include "toml/ser/document/strategy.hpp"
#include "toml/ser/value.hpp"

namespace ib::toml::ser
{

/// writes a document, which has to be a table
class Serializer
{
    Buffer& m_buf;
    Style m_style{};
    detail::DocTable m_table;
    detail::Status m_own{};
    detail::Status* m_status;

public:
    class SerializeObj;
    class SerializeTupleVariant;

    /// for what is not a table
    struct Unsupported
    {
        void serialize_element(const auto&) {}
    };

    explicit Serializer(Buffer& buf IB_LIFETIMEBOUND) : m_buf{buf}, m_table{buf.root_table()}, m_status{&m_own} {}

    /// the elements of an array have their own lines
    static auto pretty(Buffer& buf IB_LIFETIMEBOUND) -> Serializer { return Serializer{buf, Style{true}}; }

    Serializer(Buffer& buf IB_LIFETIMEBOUND, Style style) : Serializer{buf} { m_style = style; }

    Serializer(
        Buffer& buf IB_LIFETIMEBOUND, detail::DocTable table, Style style, detail::Status& status IB_LIFETIMEBOUND)
        : m_buf{buf}, m_style{style}, m_table{mem::move(table)}, m_status{&status}
    {
    }

    Serializer(const Serializer&) = IB_DECL_DELETE("others refer to the serializer");
    void operator=(const Serializer&) = IB_DECL_DELETE("others refer to the serializer");

    static constexpr auto is_human_readable() -> bool { return true; }

    /// the first error. the buffer is not valid if there is one
    auto finish() -> Result<Unit, Error>
    {
        if (m_status->error)
        {
            return m_status->error.unwrap_unchecked();
        }
        return Unit{};
    }

    void serialize_any(const auto& val)
    {
        if (!m_status->error)
        {
            serde::serialize_value(*this, val);
        }
    }

    void serialize_bool(bool) { this->unsupported("bool"); }

    template <trait::num_ T>
    void serialize_num(T)
    {
        if constexpr (trait::flt_<T>)
        {
            this->unsupported(sizeof(T) == 4 ? "f32" : "f64");
        }
        else
        {
            this->unsupported(serde::int_name<T>());
        }
    }

    void serialize_wide_int(auto val) { this->unsupported(serde::int_name<decltype(val)>()); }

    void serialize_char(char32_t) { this->unsupported("char"); }

    void serialize_str(Str) { this->unsupported("str"); }

    void serialize_bytes(Slice<const u8>) { this->unsupported("bytes"); }

    void serialize_none() { this->serialize_error(Error::unsupported_none()); }

    void serialize_some(const auto& val) { this->serialize_any(val); }

    void serialize_unit() { this->unsupported("unit"); }

    void serialize_unit_struct(Str name) { this->unsupported(name); }

    void serialize_datetime(const auto&) { this->unsupported("datetime"); }

    /// the value cannot be serialized
    void serialize_error(Str msg) { this->serialize_error(Error::custom(String::from(msg))); }
    void serialize_error(Error error) { m_status->fail(mem::move(error)); }

    void serialize_unit_variant(Str) { this->unsupported(""); }

    auto serialize_seq() -> Unsupported
    {
        this->unsupported("array");
        return {};
    }

    void serialize_newtype_variant(Str variant, const auto& val);

    auto serialize_obj() -> SerializeObj;
    auto serialize_tuple_variant(Str variant) -> SerializeTupleVariant;
    auto serialize_struct_variant(Str variant) -> SerializeObj;

private:
    class ArrayOfTables;

    void unsupported(Str type) { this->serialize_error(Error::unsupported_type(type)); }

    /// writes `key = val`
    void write_value(detail::DocTable& table, Str key, const auto& val)
    {
        auto& dst = m_buf.ensure_body(table);
        dst.push_str(key);
        dst.push_str(" = ");
        ValueSerializer{dst, m_style, *m_status}.serialize_any(val);
        dst.push_str("\n");
    }

    void write_table(detail::DocTable& parent, Str key, const auto& val)
    {
        Serializer{m_buf, m_buf.child_table(parent, key), m_style, *m_status}.serialize_any(val);
    }
};

/// an array, of which every element is a table with a header
class Serializer::ArrayOfTables
{
    Serializer& m_ser;
    String m_encoded_key;

public:
    ArrayOfTables(Serializer& ser IB_LIFETIMEBOUND, String encoded_key)
        : m_ser{ser}, m_encoded_key{mem::move(encoded_key)}
    {
    }

    static constexpr auto is_human_readable() -> bool { return true; }

    struct SerializeSeq
    {
        ArrayOfTables& m_array;

    public:
        void serialize_element(const auto& val)
        {
            auto& ser = m_array.m_ser;
            Serializer{ser.m_buf, ser.m_buf.element_table(m_array.m_encoded_key.as_str()), ser.m_style, *ser.m_status}
                .serialize_any(val);
        }
    };

    struct Ignore
    {
        void serialize_element(const auto&) {}
        void serialize_entry(const auto&, const auto&) {}
    };

    void serialize_any(const auto& val) { serde::serialize_value(*this, val); }

    auto serialize_seq() -> SerializeSeq { return {*this}; }

    void serialize_some(const auto& val) { this->serialize_any(val); }

    // the strategy is another one for everything else, so that it does not get here
    void serialize_bool(bool) {}
    void serialize_num(auto) {}
    void serialize_wide_int(auto) {}
    void serialize_char(char32_t) {}
    void serialize_str(Str) {}
    void serialize_bytes(Slice<const u8>) {}
    void serialize_none() {}
    void serialize_unit() {}
    void serialize_unit_struct(Str) {}
    void serialize_datetime(const auto&) {}
    void serialize_error(Str) {}
    void serialize_unit_variant(Str) {}
    void serialize_newtype_variant(Str, const auto&) {}
    auto serialize_obj() -> Ignore { return {}; }
    auto serialize_tuple_variant(Str) -> Ignore { return {}; }
    auto serialize_struct_variant(Str) -> Ignore { return {}; }
};

/// the table is complete when this is destroyed
class IB_GSL_POINTER Serializer::SerializeObj
{
    Serializer& m_ser;
    detail::DocTable m_table;

public:
    SerializeObj(Serializer& ser IB_LIFETIMEBOUND, detail::DocTable table) : m_ser{ser}, m_table{mem::move(table)} {}

    ~SerializeObj() { m_ser.m_buf.push(m_table); }

    SerializeObj(const SerializeObj&) = IB_DECL_DELETE("the serializer owns the object");
    void operator=(const SerializeObj&) = IB_DECL_DELETE("the serializer owns the object");

    /// an entry without a value, which is a none, is left out
    void serialize_entry(const auto& key, const auto& val)
    {
        if (m_ser.m_status->error)
        {
            return;
        }
        const auto key_str = serde::KeySerializer::to_key(key);
        if (!key_str)
        {
            return m_ser.serialize_error(Error::key_not_string());
        }
        const auto encoded = toml_writer::to_toml_key(*key_str);
        switch (detail::WalkValue::strategy_of(val))
        {
            case detail::Strategy::Value:
                m_ser.write_value(m_table, encoded.as_str(), val);
                break;
            case detail::Strategy::ArrayOfTables:
                ArrayOfTables{m_ser, m_ser.m_buf.child_key(m_table, encoded.as_str())}.serialize_any(val);
                break;
            case detail::Strategy::Table:
            case detail::Strategy::Unknown:
                m_ser.write_table(m_table, encoded.as_str(), val);
                break;
            case detail::Strategy::Skip:
                break;
        }
    }
};

/// the array is complete when this is destroyed
class IB_GSL_POINTER Serializer::SerializeTupleVariant
{
    Serializer& m_ser;
    bool m_is_empty = true;

public:
    SerializeTupleVariant(Serializer& ser IB_LIFETIMEBOUND, Str variant) : m_ser{ser}
    {
        auto& dst = m_ser.m_buf.ensure_body(m_ser.m_table);
        toml_writer::write_toml_key(variant, dst);
        dst.push_str(" = [");
    }

    ~SerializeTupleVariant()
    {
        auto& dst = m_ser.m_buf.ensure_body(m_ser.m_table);
        dst.push_str(m_ser.m_style.multiline_array && !m_is_empty ? "\n]\n" : "]\n");
        m_ser.m_buf.push(m_ser.m_table);
    }

    SerializeTupleVariant(const SerializeTupleVariant&) = IB_DECL_DELETE("the serializer owns the variant");
    void operator=(const SerializeTupleVariant&) = IB_DECL_DELETE("the serializer owns the variant");

    void serialize_element(const auto& val)
    {
        const auto is_multiline = m_ser.m_style.multiline_array;
        auto& dst = m_ser.m_buf.ensure_body(m_ser.m_table);
        dst.push_str(is_multiline ? "\n    " : (m_is_empty ? "" : ", "));
        m_is_empty = false;
        ValueSerializer{dst, m_ser.m_style, *m_ser.m_status}.serialize_any(val);
        dst.push_str(is_multiline ? "," : "");
    }
};

void Serializer::serialize_newtype_variant(Str variant, const auto& val)
{
    const auto encoded = toml_writer::to_toml_key(variant);
    switch (detail::WalkValue::strategy_of(val))
    {
        // an array of tables is inline here
        case detail::Strategy::Value:
        case detail::Strategy::ArrayOfTables:
            this->write_value(m_table, encoded.as_str(), val);
            break;
        case detail::Strategy::Table:
        case detail::Strategy::Unknown:
            this->write_table(m_table, encoded.as_str(), val);
            break;
        case detail::Strategy::Skip:
            break;
    }
    m_buf.push(m_table);
}

inline auto Serializer::serialize_obj() -> SerializeObj
{
    return SerializeObj{*this, mem::move(m_table)};
}

inline auto Serializer::serialize_tuple_variant(Str variant) -> SerializeTupleVariant
{
    return SerializeTupleVariant{*this, variant};
}

inline auto Serializer::serialize_struct_variant(Str variant) -> SerializeObj
{
    auto child = m_buf.child_table(m_table, toml_writer::to_toml_key(variant).as_str());
    m_buf.push(m_table);
    return SerializeObj{*this, mem::move(child)};
}

}  // namespace ib::toml::ser
