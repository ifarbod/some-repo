// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/serde/de_tree.hpp"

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
    void write_variant(Str variant);

public:
    auto as_str() const -> Str;
    auto into_string() && -> String;

    void serialize_null();
    void serialize_bool(bool val);
    void serialize_str(Str val);
    void serialize_num(trait::num_ auto val);
    void serialize_char(char32_t val);

    void serialize_none() { this->serialize_null(); }

    void serialize_some(const auto& val) { this->serialize_any(val); }

    void serialize_unit() { this->serialize_null(); }

    void serialize_unit_struct(Str) { this->serialize_null(); }

    void serialize_bytes(Slice<const u8> val) { val.serialize(*this); }

    void serialize_wide_int(auto val) { m_buf.push_str(string::format("{}", Int::from(val)).as_str()); }

    static constexpr auto is_human_readable() -> bool { return true; }

    // the variants of an enum. all but the ones without values are an object with the name as its only key

    void serialize_unit_variant(Str variant) { this->serialize_str(variant); }

    void serialize_newtype_variant(Str variant, const auto& val);
    auto serialize_tuple_variant(Str variant) IB_LIFETIMEBOUND -> SerializeSeq;
    auto serialize_struct_variant(Str variant) IB_LIFETIMEBOUND -> SerializeObj;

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
            serde::detail::serialize_builtin(*this, val);
        }
    }
};

class IB_GSL_POINTER SerializeSeq
{
    Serializer& m_ser;
    usize m_count = 0;
    bool m_is_variant = false;

    void serialize_imp();

public:
    explicit SerializeSeq(Serializer& ser IB_LIFETIMEBOUND, Option<Str> variant = {});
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
    bool m_is_variant = false;

public:
    explicit SerializeObj(Serializer& ser IB_LIFETIMEBOUND, Option<Str> variant = {});
    ~SerializeObj();
    SerializeObj(const SerializeObj&) = IB_DECL_DELETE("the serializer owns the object");
    SerializeObj& operator=(const SerializeObj&) = IB_DECL_DELETE("the serializer owns the object");

public:
    void serialize_key(Str key);

    void serialize_value(const auto& val) { m_ser.serialize_any(val); }

    void serialize_entry(const auto& key, const auto& val)
    {
        if constexpr (requires { key.as_str(); } || requires { Str{key}; })
        {
            this->serialize_key(str::AsStr::as_str(key));
        }
        else
        {
            const auto text = KeySerializer::to_key(key);
            this->serialize_key(text ? text->as_str() : Str{});
        }
        this->serialize_value(val);
    }
};

void Serializer::serialize_newtype_variant(Str variant, const auto& val)
{
    auto imp = this->serialize_obj();
    imp.serialize_entry(variant, val);
}

class IB_GSL_POINTER Deserializer
{
    Str m_buf;

    auto peek_tok() -> Result<Token>;
    auto next_tok() -> Result<Str>;
    auto read_tok(Token expected) -> Result<>;

public:
    template <typename T = Unit>
    using Result = json::Result<T>;
    using Error = json::Error;

    static auto from_str(Str buf) -> Deserializer;

    /// the error of a type that rejects its value, the message is lost
    static auto custom_error([[maybe_unused]] Str msg) -> Error { return Error::InvalidToken; }

    static constexpr auto is_human_readable() -> bool { return true; }

    auto deserialize_null() -> Result<>;
    auto deserialize_bool() -> Result<bool>;
    auto deserialize_num() -> Result<Str>;
    auto deserialize_str() -> Result<Str>;

    class DeserializeSeq;

    auto deserialize_seq() -> Result<DeserializeSeq>;

    class DeserializeObj;
    auto deserialize_obj() -> Result<DeserializeObj>;
    auto deserialize_dict() -> Result<DeserializeObj>;

    /// see `serde::deserialize_struct`
    auto deserialize_struct(Str name, Slice<const Str> fields) -> Result<DeserializeObj>;

    class DeserializeEnum;
    auto deserialize_enum(Str name, Slice<const Str> variants) -> Result<DeserializeEnum>;

    /// any value, to deserialize it later with `serde::from_content`
    auto deserialize_content() -> Result<Content>;
    auto deserialize_ignored() -> Result<IgnoredAny>;
    auto deserialize_char() -> Result<char32_t>;
    auto deserialize_string() -> Result<String>;
    auto deserialize_unit() -> Result<>;

    template <typename T>
    auto deserialize_option() -> Result<Option<T>>
    {
        auto tok_res = this->peek_tok();
        _TRY(tok_res);
        if (tok_res.unwrap_unchecked() == Token::Null)
        {
            _TRY(this->deserialize_null());
            return Option<T>{};
        }
        auto res = this->deserialize_any<T>();
        _TRY(res);
        return Option<T>{res.unwrap_unchecked()};
    }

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
            return serde::detail::deserialize_builtin<T>(*this);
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

    /// like `next_element`, for any type
    template <typename T>
    auto next() -> Result<Option<Element<T>>>
    {
        auto has_next_res = this->next_imp();
        _TRY(has_next_res);
        if (!has_next_res.unwrap_unchecked())
        {
            return Option<Element<T>>{};
        }
        auto res = m_des.deserialize_any<T>();
        _TRY(res);
        return Option<Element<T>>{Element<T>{res.unwrap_unchecked()}};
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

    /// like `for_each`, with keys that are not strings
    template <typename K, typename V>
        requires(trait::not_<K, Str>)
    auto for_each_entry(auto&& f) -> Result<>
    {
        while (true)
        {
            auto name_res = this->next_name();
            _TRY(name_res);
            const auto name = name_res.unwrap_unchecked();
            if (!name)
            {
                return this->end();
            }
            using Key = KeyNode<ContentNode<Deserializer>, true>;
            auto key_res = NodeDeserializer<Key>{Key{name->as_str(), {}}}.template deserialize_any<K>();
            _TRY(key_res);
            auto val_res = this->next_val<V>();
            _TRY(val_res);
            f(key_res.unwrap_unchecked(), val_res.unwrap_unchecked());
        }
    }

    // for `serde::deserialize_struct`

    auto next_name() -> Result<Option<String>>;

    template <typename T>
    auto next_value() -> Result<T>
    {
        return this->next_val<T>();
    }

    static auto name_error(Str msg) -> Error { return Deserializer::custom_error(msg); }

    static auto missing_field(Str name) -> Error
    {
        return Deserializer::custom_error(serde::missing_field(name).as_str());
    }

private:
    friend class Deserializer;

    DeserializeObj(Deserializer& inn IB_LIFETIMEBOUND);
    auto next_imp() -> Result<bool>;
    auto next_key() -> Result<Option<Str>>;
};

/// the variant of an enum. the value was read as a whole
class Deserializer::DeserializeEnum
{
    using Inn = NodeDeserializer<ContentNode<Deserializer>>;

    Content m_content;
    usize m_index;

public:
    DeserializeEnum(Content content, usize index) : m_content{mem::move(content)}, m_index{index} {}

    auto index() const -> usize { return m_index; }

    auto unit_variant() -> Result<> { return this->access().unit_variant(); }

    template <typename T>
    auto newtype_variant() -> Result<T>
    {
        return this->access().template newtype_variant<T>();
    }

    template <typename... T>
    auto tuple_variant() -> Result<Tuple<T...>>
    {
        return this->access().template tuple_variant<T...>();
    }

    template <typename... T>
    auto struct_variant(StructInfo info, Field<T>... fields) -> Result<>
    {
        return this->access().struct_variant(info, fields...);
    }

private:
    auto access() const -> Inn::EnumAccess
    {
        const auto is_unit = m_content.kind() == Kind::String;
        const Str name[] = {is_unit ? m_content.as_str() : m_content.map()[0].key.as_str()};
        return Inn{ContentNode<Deserializer>{m_content}}.deserialize_enum("", name).unwrap();
    }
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
