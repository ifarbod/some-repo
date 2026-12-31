// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' src/ser.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/serde.hpp"
#include "json5/error.hpp"

namespace ib::json5
{

/// the style of the output. upstream has no options, the defaults are what it writes
struct Options
{
    enum class KeyStyle : u8
    {
        /// without quotes if the key is an identifier
        Auto,
        AlwaysQuote,
    };

    enum class QuoteStyle : u8
    {
        /// `'` for the strings that have a `"` but no `'`, and `"` for all others
        Auto,
        AlwaysDouble,
        AlwaysSingle,
    };

    /// the spaces for each level, everything is on one line and without spaces if it is 0
    u32 indent = 2;
    /// whether there is a comma after the last element of an array or an object
    bool trailing_commas = true;
    KeyStyle key_style = KeyStyle::Auto;
    QuoteStyle quote_style = QuoteStyle::Auto;

public:
    /// the output is JSON, except for infinities, NaN and the control characters in strings
    static constexpr auto json() -> Options { return {2, false, KeyStyle::AlwaysQuote, QuoteStyle::AlwaysDouble}; }
};

/// writes the values of types that are serializable as JSON5, see docs/JSON5.md
class IB_GSL_OWNER Serializer
{
    String m_buf{};
    Options m_options{};
    usize m_depth = 0;
    /// the first one, nothing is written after it
    Option<Error> m_error{};

public:
    class SerializeSeq;
    class SerializeObj;

    Serializer() = default;

    static auto with_options(Options options) -> Serializer;

    static constexpr auto is_human_readable() -> bool { return true; }

    /// the text, or the first error
    auto finish() && -> Result<String>;

    void serialize_any(const auto& val) { serde::serialize_value(*this, val); }

public:
    // what the types call

    void serialize_null() { this->write("null"); }

    void serialize_bool(bool val) { this->write(val ? "true" : "false"); }

    void serialize_num(trait::num_ auto val)
    {
        if constexpr (trait::flt_<decltype(val)>)
        {
            this->write_flt(val);
        }
        else
        {
            this->write_int(serde::Int::from(val));
        }
    }

    void serialize_wide_int(auto val) { this->write_int(serde::Int::from(val)); }

    void serialize_char(char32_t val);
    void serialize_str(Str val);

    /// a string of hexadecimal digits
    void serialize_bytes(Slice<const u8> val);

    void serialize_none() { this->serialize_null(); }

    void serialize_some(const auto& val) { this->serialize_any(val); }

    void serialize_unit() { this->serialize_null(); }

    void serialize_unit_struct(Str) { this->serialize_null(); }

    /// for the types that cannot write a value, `msg` is the error
    void serialize_error(Str msg) { this->fail(Error::custom(String::from(msg))); }

    auto serialize_seq() IB_LIFETIMEBOUND -> SerializeSeq;
    auto serialize_obj() IB_LIFETIMEBOUND -> SerializeObj;

    // the variants of an enum. all but the ones without values are an object with the name as its only key

    void serialize_unit_variant(Str variant) { this->serialize_str(variant); }

    void serialize_newtype_variant(Str variant, const auto& val);
    auto serialize_tuple_variant(Str variant) IB_LIFETIMEBOUND -> SerializeSeq;
    auto serialize_struct_variant(Str variant) IB_LIFETIMEBOUND -> SerializeObj;

private:
    class MapKey;

    void fail(Error error);
    void write(Str text);
    void write_int(serde::Int val);
    void write_flt(f32 val);
    void write_flt(f64 val);
    void write_line();
    void write_quote();
    void write_key(Str key);

    void open(char bracket);
    void next_element(bool is_first);
    void colon();
    void close(char bracket, bool is_empty);
    void open_variant(Str variant);
};

/// the elements of an array, that ends with this object
class IB_GSL_POINTER Serializer::SerializeSeq
{
    Serializer& m_ser;
    bool m_is_variant;
    bool m_is_empty = true;

    friend class Serializer;

    SerializeSeq(Serializer& ser IB_LIFETIMEBOUND, bool is_variant);

public:
    ~SerializeSeq();
    SerializeSeq(const SerializeSeq&) = IB_DECL_DELETE("it writes the end of the array once");
    SerializeSeq& operator=(const SerializeSeq&) = IB_DECL_DELETE("it writes the end of the array once");

    void serialize_element(const auto& val)
    {
        m_ser.next_element(mem::replace(m_is_empty, false));
        m_ser.serialize_any(val);
    }
};

/// writes the key of an object. the numbers get quotes, and what is not a string or a number is an error
class IB_GSL_POINTER Serializer::MapKey
{
    Serializer& m_ser;

    friend class Serializer;

    explicit MapKey(Serializer& ser IB_LIFETIMEBOUND) : m_ser{ser} {}

public:
    static constexpr auto is_human_readable() -> bool { return true; }

    void serialize_any(const auto& val) { serde::serialize_value(*this, val); }

    void serialize_bool(bool val);

    void serialize_num(trait::num_ auto val)
    {
        this->quoted([&] { m_ser.serialize_num(val); });
    }

    void serialize_wide_int(auto val)
    {
        this->quoted([&] { m_ser.serialize_wide_int(val); });
    }

    void serialize_char(char32_t val);

    void serialize_str(Str val) { m_ser.write_key(val); }

    void serialize_unit_variant(Str variant) { m_ser.write_key(variant); }

    void serialize_bytes(Slice<const u8> val) { m_ser.serialize_bytes(val); }

    /// written like a value, as upstream does: a number has no quotes then, which is not JSON5
    void serialize_some(const auto& val)
    {
        if (m_ser.m_options.key_style == Options::KeyStyle::AlwaysQuote)
        {
            return this->serialize_any(val);
        }
        m_ser.serialize_any(val);
    }

    void serialize_unit();

    void serialize_unit_struct(Str) { this->serialize_unit(); }

    void serialize_error(Str msg) { m_ser.serialize_error(msg); }

    // a key is none of these

    struct Invalid
    {
        void serialize_element(const auto&) {}
        void serialize_key(const auto&) {}
        void serialize_value(const auto&) {}
        void serialize_entry(const auto&, const auto&) {}
    };

    void serialize_none() { this->fail(); }

    void serialize_newtype_variant(Str, const auto&) { this->fail(); }

    auto serialize_seq() -> Invalid { return this->fail(); }

    auto serialize_obj() -> Invalid { return this->fail(); }

    auto serialize_tuple_variant(Str) -> Invalid { return this->fail(); }

    auto serialize_struct_variant(Str) -> Invalid { return this->fail(); }

private:
    auto fail() -> Invalid;

    void quoted(auto&& f)
    {
        m_ser.write_quote();
        f();
        m_ser.write_quote();
    }
};

/// the entries of an object, that ends with this object
class IB_GSL_POINTER Serializer::SerializeObj
{
    Serializer& m_ser;
    bool m_is_variant;
    bool m_is_empty = true;

    friend class Serializer;

    SerializeObj(Serializer& ser IB_LIFETIMEBOUND, bool is_variant);

public:
    ~SerializeObj();
    SerializeObj(const SerializeObj&) = IB_DECL_DELETE("it writes the end of the object once");
    SerializeObj& operator=(const SerializeObj&) = IB_DECL_DELETE("it writes the end of the object once");

    void serialize_key(const auto& key)
    {
        m_ser.next_element(mem::replace(m_is_empty, false));
        MapKey{m_ser}.serialize_any(key);
        m_ser.colon();
    }

    void serialize_value(const auto& val) { m_ser.serialize_any(val); }

    void serialize_entry(const auto& key, const auto& val)
    {
        this->serialize_key(key);
        this->serialize_value(val);
    }
};

void Serializer::serialize_newtype_variant(Str variant, const auto& val)
{
    this->open_variant(variant);
    this->serialize_any(val);
    this->close('}', false);
}

/// fails if we can't express the value in JSON5, for example if the key of an object is an array
auto to_string_with(const auto& val, Options options) -> Result<String>
{
    auto ser = Serializer::with_options(options);
    ser.serialize_any(val);
    return mem::move(ser).finish();
}

/// writes the text that upstream's `to_string` writes
auto to_string(const auto& val) -> Result<String>
{
    return json5::to_string_with(val, Options{});
}

/// writes to anything with `write_str(Str)`, once the whole value is known to be valid.
/// an error of the writer becomes a message
template <typename W>
auto to_writer_with(W& writer, const auto& val, Options options) -> Result<>
{
    auto res = json5::to_string_with(val, options);
    _TRY(res);
    const auto text = res.unwrap_unchecked();
    if constexpr (requires { writer.write_str(text.as_str()).is_err(); })
    {
        auto write_res = writer.write_str(text.as_str());
        if (write_res.is_err())
        {
            return Error::custom(string::format("{}", write_res.unwrap_err_unchecked()));
        }
    }
    else
    {
        writer.write_str(text.as_str());
    }
    return result::Ok{};
}

template <typename W>
auto to_writer(W& writer, const auto& val) -> Result<>
{
    return json5::to_writer_with(writer, val, Options{});
}

}  // namespace ib::json5
