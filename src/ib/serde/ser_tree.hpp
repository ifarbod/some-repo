// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/serde/serde.hpp"

namespace ib::serde
{

/// serializes into a tree. the first error is kept, and returned by `finish`. a builder `B` has
///
///   using Value
///   using Error
///   using Map                                             // can be created without arguments
///   static constexpr bool KEYS_ARE_STRINGS                // or integers and booleans as well
///   static auto from_bool(bool) -> Value                  // and from_int(i64), from_float(f64), from_str(Str)
///   static auto from_seq(Vec<Value>) -> Value
///   static auto from_map(Map) -> Value
///   static void insert(Map&, String key, Value)
///   static auto custom_error(String msg) -> Error
///   static auto unsupported_type(Str name) -> Error
///   static auto unsupported_none() -> Error
///   static auto key_not_string() -> Error
///   static auto u64_out_of_range() -> Error
template <typename B>
class TreeSerializer
{
    using Value = typename B::Value;
    using Error = typename B::Error;

    Option<Value> m_value{};
    Option<Error> m_error{};
    bool m_is_none = false;

public:
    class SerializeSeq;
    class SerializeObj;

    static constexpr auto is_human_readable() -> bool { return true; }

    auto finish() && -> result::Result<Value, Error>
    {
        if (m_error)
        {
            return m_error.unwrap_unchecked();
        }
        if (!m_value)
        {
            return B::unsupported_type("unit");
        }
        return m_value.unwrap_unchecked();
    }

    void serialize_any(const auto& val) { serde::serialize_value(*this, val); }

    void serialize_bool(bool val) { this->set(B::from_bool(val)); }

    template <trait::num_ T>
    void serialize_num(T val)
    {
        if constexpr (trait::flt_<T>)
        {
            // the sign of a NaN has no meaning, and is not written
            this->set(B::from_float(val != val ? __builtin_nan("") : f64(val)));
        }
        else if (const auto res = Int::from(val).template to<i64>())
        {
            this->set(B::from_int(*res));
        }
        else
        {
            this->fail(B::u64_out_of_range());
        }
    }

    void serialize_wide_int(auto val)
    {
        this->fail(B::custom_error(string::format("{} is not supported", serde::int_name<decltype(val)>())));
    }

    void serialize_char(char32_t val)
    {
        auto buf = String{};
        buf.push(val);
        this->serialize_str(buf.as_str());
    }

    void serialize_str(Str val) { this->set(B::from_str(val)); }

    void serialize_bytes(Slice<const u8> val) { val.serialize(*this); }

    void serialize_none()
    {
        m_is_none = true;
        this->fail(B::unsupported_none());
    }

    void serialize_some(const auto& val) { this->serialize_any(val); }

    void serialize_unit() { this->fail(B::unsupported_type("unit")); }

    void serialize_unit_struct(Str name) { this->fail(B::unsupported_type(name)); }

    /// for the formats that have datetimes
    template <typename T>
        requires(requires(const T& x) { B::from_datetime(x); })
    void serialize_datetime(const T& val)
    {
        this->set(B::from_datetime(val));
    }

    /// the value cannot be serialized
    void serialize_error(Str msg) { this->fail(B::custom_error(String::from(msg))); }

    auto serialize_seq() -> SerializeSeq { return SerializeSeq{*this, {}}; }

    auto serialize_obj() -> SerializeObj { return SerializeObj{*this, {}}; }

    void serialize_unit_variant(Str variant) { this->serialize_str(variant); }

    void serialize_newtype_variant(Str variant, const auto& val)
    {
        auto ser = TreeSerializer{};
        ser.serialize_any(val);
        this->set_variant(variant, mem::move(ser).finish());
    }

    auto serialize_tuple_variant(Str variant) -> SerializeSeq { return SerializeSeq{*this, Option<Str>{variant}}; }

    auto serialize_struct_variant(Str variant) -> SerializeObj { return SerializeObj{*this, Option<Str>{variant}}; }

private:
    void set(Value val) { m_value = Option<Value>{mem::move(val)}; }

    void fail(Error error)
    {
        if (!m_error)
        {
            m_error = Option<Error>{mem::move(error)};
        }
    }

    void set_variant(Str variant, result::Result<Value, Error> res)
    {
        if (res.is_err())
        {
            return this->fail(res.unwrap_err_unchecked());
        }
        auto map = typename B::Map{};
        B::insert(map, String::from(variant), res.unwrap_unchecked());
        this->set(B::from_map(mem::move(map)));
    }
};

/// the sequence is complete when this is destroyed
template <typename B>
class IB_GSL_POINTER TreeSerializer<B>::SerializeSeq
{
    TreeSerializer& m_ser;
    Option<Str> m_variant;
    Vec<Value> m_items{};

public:
    SerializeSeq(TreeSerializer& ser IB_LIFETIMEBOUND, Option<Str> variant) : m_ser{ser}, m_variant{variant} {}

    ~SerializeSeq()
    {
        auto val = B::from_seq(mem::move(m_items));
        m_variant ? m_ser.set_variant(*m_variant, mem::move(val)) : m_ser.set(mem::move(val));
    }

    SerializeSeq(const SerializeSeq&) = IB_DECL_DELETE("the serializer owns the sequence");
    void operator=(const SerializeSeq&) = IB_DECL_DELETE("the serializer owns the sequence");

    void serialize_element(const auto& val)
    {
        auto ser = TreeSerializer{};
        ser.serialize_any(val);
        auto res = mem::move(ser).finish();
        if (res.is_err())
        {
            return m_ser.fail(res.unwrap_err_unchecked());
        }
        m_items.push(res.unwrap_unchecked());
    }
};

/// the map is complete when this is destroyed
template <typename B>
class IB_GSL_POINTER TreeSerializer<B>::SerializeObj
{
    TreeSerializer& m_ser;
    Option<Str> m_variant;
    typename B::Map m_map{};

public:
    SerializeObj(TreeSerializer& ser IB_LIFETIMEBOUND, Option<Str> variant) : m_ser{ser}, m_variant{variant} {}

    ~SerializeObj()
    {
        auto val = B::from_map(mem::move(m_map));
        m_variant ? m_ser.set_variant(*m_variant, mem::move(val)) : m_ser.set(mem::move(val));
    }

    SerializeObj(const SerializeObj&) = IB_DECL_DELETE("the serializer owns the object");
    void operator=(const SerializeObj&) = IB_DECL_DELETE("the serializer owns the object");

    /// an entry without a value, which is a none, is left out
    void serialize_entry(const auto& key, const auto& val)
    {
        auto key_str = KeySerializer::to_key(key, B::KEYS_ARE_STRINGS);
        if (!key_str)
        {
            return m_ser.fail(B::key_not_string());
        }
        auto ser = TreeSerializer{};
        ser.serialize_any(val);
        if (ser.m_is_none)
        {
            return;
        }
        auto res = mem::move(ser).finish();
        res.is_ok() ? B::insert(m_map, key_str.unwrap_unchecked(), res.unwrap_unchecked())
                    : m_ser.fail(res.unwrap_err_unchecked());
    }
};

}  // namespace ib::serde
