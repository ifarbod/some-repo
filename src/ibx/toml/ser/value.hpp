// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/ser/value/{mod,array,key,map}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/serde.hpp"
#include "toml/ser/style.hpp"
#include "toml_datetime.hpp"
#include "toml_writer.hpp"

namespace ib::toml::ser
{

/// writes a value as it is on the right of a `=`, tables are inline
class ValueSerializer
{
    String& m_dst;
    Style m_style{};
    detail::Status m_own{};
    detail::Status* m_status;

public:
    class SerializeSeq;
    class SerializeObj;

    /// the value is appended to `dst`
    explicit ValueSerializer(String& dst IB_LIFETIMEBOUND) : m_dst{dst}, m_status{&m_own} {}

    ValueSerializer(String& dst IB_LIFETIMEBOUND, Style style, detail::Status& status IB_LIFETIMEBOUND)
        : m_dst{dst}, m_style{style}, m_status{&status}
    {
    }

    ValueSerializer(const ValueSerializer&) = IB_DECL_DELETE("others refer to the serializer");
    void operator=(const ValueSerializer&) = IB_DECL_DELETE("others refer to the serializer");

    static constexpr auto is_human_readable() -> bool { return true; }

    /// the first error. what was written is not valid if there is one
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

    void serialize_bool(bool val) { toml_writer::write_toml_value(val, m_dst); }

    template <trait::num_ T>
    void serialize_num(T val)
    {
        if constexpr (trait::flt_<T>)
        {
            // the sign of a NaN has no meaning, and is not written
            toml_writer::write_toml_value(val != val ? T(__builtin_nan("")) : val, m_dst);
        }
        else
        {
            toml_writer::write_toml_value(val, m_dst);
        }
    }

    void serialize_wide_int(auto val) { fmt::write(m_dst, "{}", serde::Int::from(val)); }

    void serialize_char(char32_t val) { toml_writer::write_toml_value(val, m_dst); }

    void serialize_str(Str val) { toml_writer::write_toml_value(val, m_dst); }

    void serialize_bytes(Slice<const u8> val) { val.serialize(*this); }

    void serialize_none() { this->serialize_error(Error::unsupported_none()); }

    void serialize_some(const auto& val) { this->serialize_any(val); }

    void serialize_unit() { this->serialize_error(Error::unsupported_type("unit")); }

    void serialize_unit_struct(Str name) { this->serialize_error(Error::unsupported_type(name)); }

    void serialize_datetime(const toml_datetime::Datetime& val) { fmt::write(m_dst, "{}", val); }

    /// the value cannot be serialized
    void serialize_error(Str msg) { this->serialize_error(Error::custom(String::from(msg))); }
    void serialize_error(Error error) { m_status->fail(mem::move(error)); }

    auto serialize_seq() -> SerializeSeq;
    auto serialize_obj() -> SerializeObj;

    void serialize_unit_variant(Str variant) { this->serialize_str(variant); }

    void serialize_newtype_variant(Str variant, const auto& val)
    {
        this->open_variant(variant);
        this->serialize_any(val);
        m_dst.push_str(" }");
    }

    auto serialize_tuple_variant(Str variant) -> SerializeSeq;
    auto serialize_struct_variant(Str variant) -> SerializeObj;

private:
    void open_variant(Str variant)
    {
        m_dst.push_str("{ ");
        toml_writer::write_toml_key(variant, m_dst);
        m_dst.push_str(" = ");
    }
};

/// the array is complete when this is destroyed
class IB_GSL_POINTER ValueSerializer::SerializeSeq
{
    ValueSerializer& m_ser;
    Str m_close;
    usize m_start;
    usize m_len = 0;

public:
    SerializeSeq(ValueSerializer& ser IB_LIFETIMEBOUND, Str close) : m_ser{ser}, m_close{close}
    {
        m_ser.m_dst.push_str("[");
        m_start = m_ser.m_dst.len();
    }

    ~SerializeSeq()
    {
        if (m_ser.m_style.multiline_array && m_len > 1)
        {
            m_ser.m_dst.push_str(",\n");
        }
        m_ser.m_dst.push_str(m_close);
    }

    SerializeSeq(const SerializeSeq&) = IB_DECL_DELETE("the serializer owns the sequence");
    void operator=(const SerializeSeq&) = IB_DECL_DELETE("the serializer owns the sequence");

    void serialize_element(const auto& val)
    {
        this->next();
        ValueSerializer{m_ser.m_dst, m_ser.m_style, *m_ser.m_status}.serialize_any(val);
    }

private:
    void next();
};

/// the inline table is complete when this is destroyed
class IB_GSL_POINTER ValueSerializer::SerializeObj
{
    ValueSerializer& m_ser;
    Str m_close;
    bool m_is_empty = true;

public:
    SerializeObj(ValueSerializer& ser IB_LIFETIMEBOUND, Str close) : m_ser{ser}, m_close{close}
    {
        m_ser.m_dst.push_str("{");
    }

    ~SerializeObj()
    {
        m_ser.m_dst.push_str(m_is_empty ? "" : " ");
        m_ser.m_dst.push_str(m_close);
    }

    SerializeObj(const SerializeObj&) = IB_DECL_DELETE("the serializer owns the object");
    void operator=(const SerializeObj&) = IB_DECL_DELETE("the serializer owns the object");

    /// an entry without a value, which is a none, is left out
    void serialize_entry(const auto& key, const auto& val)
    {
        const auto key_str = serde::KeySerializer::to_key(key);
        if (!key_str)
        {
            return m_ser.serialize_error(Error::key_not_string());
        }

        auto& dst = m_ser.m_dst;
        const auto start = dst.len();
        dst.push_str(m_is_empty ? " " : ", ");
        toml_writer::write_toml_key(*key_str, dst);
        dst.push_str(" = ");

        auto status = detail::Status{};
        ValueSerializer{dst, m_ser.m_style, status}.serialize_any(val);
        if (!status.error)
        {
            m_is_empty = false;
        }
        else if (status.error->kind() == Error::Kind::UnsupportedNone)
        {
            dst.truncate(start);
        }
        else
        {
            m_ser.serialize_error(status.error.unwrap_unchecked());
        }
    }
};

inline auto ValueSerializer::serialize_seq() -> SerializeSeq
{
    return SerializeSeq{*this, "]"};
}

inline auto ValueSerializer::serialize_obj() -> SerializeObj
{
    return SerializeObj{*this, "}"};
}

inline auto ValueSerializer::serialize_tuple_variant(Str variant) -> SerializeSeq
{
    this->open_variant(variant);
    return SerializeSeq{*this, "] }"};
}

inline auto ValueSerializer::serialize_struct_variant(Str variant) -> SerializeObj
{
    this->open_variant(variant);
    return SerializeObj{*this, "} }"};
}

}  // namespace ib::toml::ser
