// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::serde::json
{

enum class Token
{
    Comma,        // ','
    Colon,        // ':'
    Null,         // 'null'
    True,         // 'true'
    False,        // 'false'
    String,       // string ".*"
    Number,       // number [0-9*]
    ArrayBegin,   // '['
    ArrayEnd,     // ']'
    ObjectBegin,  // '{'
    ObjectEnd,    // '}'
    Other,        // other
};

enum class Error
{
    Success,
    InvalidToken,         // invalid token
    UnexpectedEof,        // unexpected end of file
    ExpectedComma,        // expected ','
    ExpectedColon,        // expected ':'
    ExpectedArrayBegin,   // expected '['
    ExpectedArrayEnd,     // expected ']'
    ExpectedObjectBegin,  // expected '{'
    ExpectedObjectEnd,    // expected '}'
    InvalidNumber,        // invalid number format
    InvalidString,        // invalid string format (e.g. invalid escape sequence)
};
auto to_str(Error err) -> Str;

template <typename T = Unit>
using Result = result::Result<T, Error>;

class Serializer;
class SerializeSeq;
class SerializeObj;

class Deserializer;

class IB_GSL_OWNER Serializer
{
    friend class SerializeSeq;
    friend class SerializeObj;
    String m_buf;

    void write_tok(Token tok);

public:
    auto as_str() const -> Str;
    auto into_string() && -> String;

    void serialize_null();
    void serialize_bool(bool val);
    void serialize_str(Str val);
    void serialize_num(trait::num_ auto val);

    auto serialize_seq() IB_LIFETIMEBOUND -> SerializeSeq;
    auto serialize_obj() IB_LIFETIMEBOUND -> SerializeObj;

    template <typename T>
    void serialize_any(const T& val)
    {
        if constexpr (requires { val.serialize(*this); })
        {
            return val.serialize(*this);
        }
        else if constexpr (trait::same_<T, bool>)
        {
            return this->serialize_bool(val);
        }
        else if constexpr (trait::num_<T>)
        {
            return this->serialize_num(val);
        }
        else if constexpr (requires { Str{val}; })
        {
            return this->serialize_str(val);
        }
        else if constexpr (requires { Slice{val}; })
        {
            return Slice{val}.serialize(*this);
        }
        else
        {
            static_assert(false, "Serialize::serialize: not serializable");
        }
    }
};

class IB_GSL_POINTER SerializeSeq
{
    Serializer& m_ser;
    usize m_count = 0;

    void serialize_imp();

public:
    explicit SerializeSeq(Serializer& ser IB_LIFETIMEBOUND);
    ~SerializeSeq();
    SerializeSeq(const SerializeSeq&) = IB_DECL_DELETE("the serializer owns the sequence");
    void operator=(const SerializeSeq&) = IB_DECL_DELETE("the serializer owns the sequence");

    void serialize_element(const auto& item)
    {
        this->serialize_imp();
        m_ser.serialize_any(item);
    }
};

class IB_GSL_POINTER SerializeObj
{
    Serializer& m_ser;
    usize m_count{0};

public:
    explicit SerializeObj(Serializer& ser IB_LIFETIMEBOUND);
    ~SerializeObj();
    SerializeObj(const SerializeObj&) = IB_DECL_DELETE("the serializer owns the object");
    SerializeObj& operator=(const SerializeObj&) = IB_DECL_DELETE("the serializer owns the object");

public:
    void serialize_key(Str key);

    void serialize_value(const auto& val) { m_ser.serialize_any(val); }

    void serialize_entry(const auto& key, const auto& val)
    {
        this->serialize_key(str::AsStr::as_str(key));
        this->serialize_value(val);
    }
};

class IB_GSL_POINTER Deserializer
{
    Str m_buf;

    auto peek_tok() -> Result<Token>;
    auto next_tok() -> Result<Str>;
    auto read_tok(Token expected) -> Result<>;

public:
    template <typename T = Unit>
    using Result = json::Result<T>;

    static auto from_str(Str buf) -> Deserializer;

    auto deserialize_null() -> Result<>;
    auto deserialize_bool() -> Result<bool>;
    auto deserialize_num() -> Result<Str>;
    auto deserialize_str() -> Result<Str>;

    class DeserializeSeq;

    auto deserialize_seq() -> Result<DeserializeSeq>;

    class DeserializeObj;
    auto deserialize_obj() -> Result<DeserializeObj>;
    auto deserialize_dict() -> Result<DeserializeObj>;

    template <typename T>
    auto deserialize_any() -> Result<T>
    {
        if constexpr (requires { T::deserialize(*this); })
        {
            return T::deserialize(*this);
        }
        else if constexpr (trait::same_<T, bool>)
        {
            return this->deserialize_bool();
        }
        else if constexpr (trait::int_<T> || trait::flt_<T>)
        {
            auto num_str_res = this->deserialize_num();
            _TRY(num_str_res);
            const auto num_str = num_str_res.unwrap_unchecked();
            return num_str.parse<T>().ok_or(json::Error::InvalidNumber);
        }
        else if constexpr (trait::same_<T, String>)
        {
            auto str_res = this->deserialize_str();
            _TRY(str_res);
            return String::from(str_res.unwrap_unchecked());
        }
        else
        {
            static_assert(false, "json::Deserializer::deserialize: not deserializable");
        }
    }
};

class IB_GSL_POINTER Deserializer::DeserializeSeq
{
    Deserializer& m_des;
    usize m_count{0};
    bool m_finished{false};

public:
    auto end() -> Result<>;

    template <typename T>
    auto next_element() -> Result<Option<T>>
    {
        auto has_next_res = this->next_imp();
        _TRY(has_next_res);
        const auto has_next = has_next_res.unwrap_unchecked();
        if (!has_next)
        {
            return Option<T>{};
        }
        auto element_res = m_des.deserialize_any<T>();
        _TRY(element_res);
        auto element = element_res.unwrap_unchecked();
        return {mem::move(element)};
    }

    template <typename T>
    auto for_each(auto&& f) -> Result<>
    {
        while (true)
        {
            auto has_next_res = this->next_imp();
            _TRY(has_next_res);
            const auto has_next = has_next_res.unwrap_unchecked();
            if (!has_next)
            {
                break;
            }
            auto element_res = m_des.deserialize_any<T>();
            _TRY(element_res);
            auto element = element_res.unwrap_unchecked();
            f(mem::move(element));
        }
        return Ok{};
    }

private:
    friend class Deserializer;
    DeserializeSeq(Deserializer& inn IB_LIFETIMEBOUND);
    auto next_imp() -> Result<bool>;
};

class IB_GSL_POINTER Deserializer::DeserializeObj
{
    Deserializer& m_des;
    usize m_count{0};
    bool m_finished{false};

public:
    auto end() -> Result<>;

    template <typename T>
    auto next_val() -> Result<T>
    {
        _TRY(m_des.read_tok(Token::Colon));
        return m_des.deserialize_any<T>();
    }

    template <typename T>
    auto for_each(auto&& f) -> Result<>
    {
        auto key = String{};
        while (true)
        {
            key.clear();
            auto key_opt_res = this->next_key();
            _TRY(key_opt_res);
            auto key_opt = key_opt_res.unwrap_unchecked();
            if (!key_opt)
            {
                break;
            }
            key.push_str(*key_opt);

            auto val_res = this->next_val<T>();
            _TRY(val_res);
            auto val = val_res.unwrap_unchecked();
            f(key.as_str(), mem::move(val));
        }
        _TRY(this->end());
        return Ok{};
    }

private:
    friend class Deserializer;

    DeserializeObj(Deserializer& inn IB_LIFETIMEBOUND);
    auto next_imp() -> Result<bool>;
    auto next_key() -> Result<Option<Str>>;
};

void to_writer(auto& writer, const auto& val)
{
    auto ser = Serializer{writer};
    ser.serialize_any(val);
}

auto to_string(const auto& val) -> String
{
    auto ser = Serializer{};
    ser.serialize_any(val);
    return mem::move(ser).into_string();
}

}  // namespace ib::serde::json
