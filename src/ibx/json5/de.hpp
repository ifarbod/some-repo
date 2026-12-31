// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' src/de.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/de_tree.hpp"
#include "json5/error.hpp"

namespace ib::json5
{

using serde::Content;
using serde::Kind;

namespace detail
{

/// an unsigned integer of 128 bits, that all compilers have
struct Wide
{
    u64 hi = 0;
    u64 lo = 0;

public:
    /// `self * radix + digit`, false if it does not fit
    auto push_digit(u32 radix, u32 digit) -> bool;

    template <trait::flt_ T>
    auto to_flt() const -> T;

    // trait: fmt::Display
    void fmt(fmt::Formatter& f) const;
};

struct Number
{
    enum class Kind : u8
    {
        Unsigned,
        /// `-abs`, which fits in 128 bits and is not zero
        Negative,
        Float,
    };

    Kind kind = Kind::Unsigned;
    Wide abs{};
    f64 flt = 0;

public:
    static auto from_float(f64 val) -> Number { return {Kind::Float, {}, val}; }

    auto is_neg() const -> bool { return kind == Kind::Negative; }

    /// whether it is an integer in the range of `u64` or `i64`
    auto is_small() const -> bool;

    /// as `u64` or `i64` if it fits, and as `f64` otherwise: these are what most types can be made of
    auto to_content() const -> Content;

    /// none if it is not an integer, or out of the range of `T`
    template <typename T>
    auto to_int() const -> Option<T>
    {
        if (kind == Kind::Float)
        {
            return {};
        }
        // only with `__int128`. the shift is 64, a constant would be a warning without it
        if constexpr (sizeof(T) > 8)
        {
            return serde::Int{serde::u128{abs.hi} << (sizeof(T) * 4) | abs.lo, this->is_neg()}.template to<T>();
        }
        else
        {
            return abs.hi == 0 ? serde::Int{abs.lo, this->is_neg()}.template to<T>() : Option<T>{};
        }
    }

    template <trait::flt_ T>
    auto to_flt() const -> T;

    /// the message if `to_int` has nothing for the type `name`
    auto int_error(Str name) const -> String;
};

/// a string, that is a part of the input unless it has escapes
class IB_GSL_OWNER Text
{
    Str m_borrowed{};
    String m_owned{};
    bool m_is_owned = false;

public:
    explicit Text(Str borrowed) : m_borrowed{borrowed} {}
    explicit Text(String owned) : m_owned{mem::move(owned)}, m_is_owned{true} {}

    auto is_owned() const -> bool { return m_is_owned; }

    auto as_str() const -> Str { return m_is_owned ? m_owned.as_str() : m_borrowed; }

    auto into_string() && -> String { return m_is_owned ? mem::move(m_owned) : String::from(m_borrowed); }
};

template <typename T>
struct At
{
    usize offset;
    T val;
};

/// the length of an `Array`
template <typename T>
struct ArrayLen;

template <typename T, usize N>
struct ArrayLen<Array<T, N>> : trait::const_t<N>
{
};

}  // namespace detail

/// parses JSON5 and maps it to the types that are deserializable, see docs/JSON5.md
class IB_GSL_POINTER Deserializer
{
    static constexpr usize NOWHERE = ~usize{0};
    static constexpr char32_t END = ~char32_t{0};

    Str m_input;
    usize m_pos = 0;
    /// where the innermost value starts that is read right now, for the errors that have no position.
    /// this is what upstream does with `map_err` around the calls of a visitor
    usize m_visiting = NOWHERE;

    explicit Deserializer(Str input) : m_input{input} {}

public:
    using Error = json5::Error;

    template <typename T = Unit>
    using Result = json5::Result<T>;

    class SeqAccess;
    class MapAccess;
    class EnumAccess;
    class KeyDeserializer;

    static auto from_str(Str input IB_LIFETIMEBOUND) -> Deserializer { return Deserializer{input}; }

    static constexpr auto is_human_readable() -> bool { return true; }

    /// the error of a type that rejects its value
    static auto custom_error(Str msg) -> Error { return Error::custom(String::from(msg)); }

    /// an error if there is anything but whitespace and comments left
    auto end() -> Result<>;

    template <typename T>
    auto deserialize_any() -> Result<T>
    {
        if constexpr (trait::num_<T> || trait::same_<T, String> || trait::same_<T, Str>)
        {
            return this->dispatch<T>();
        }
        else
        {
            // like `visit`, that has a frame of its own for the function
            const auto outer = mem::replace(m_visiting, usize{NOWHERE});
            auto res = this->dispatch<T>();
            const auto offset = mem::replace(m_visiting, usize{outer});
            if (res.is_err() && offset != NOWHERE)
            {
                return this->with_position(res.unwrap_err_unchecked(), offset);
            }
            return res;
        }
    }

public:
    // what the types call

    auto deserialize_bool() -> Result<bool>;

    template <typename T>
    auto deserialize_int() -> Result<T>
    {
        auto num_res = this->parse_number();
        _TRY(num_res);
        const auto num = num_res.unwrap_unchecked();
        const auto res = num.val.template to_int<T>();
        if (!res)
        {
            return this->custom_err_at(num.offset, num.val.int_error(serde::int_name<T>()));
        }
        return T(*res);
    }

    template <trait::flt_ T>
    auto deserialize_flt() -> Result<T>
    {
        auto num_res = this->parse_number();
        _TRY(num_res);
        return num_res.unwrap_unchecked().val.template to_flt<T>();
    }

    auto deserialize_char() -> Result<char32_t>;
    auto deserialize_string() -> Result<String>;

    /// the string has to be in the input, without any escapes
    auto deserialize_str() -> Result<Str>;

    /// a string of hexadecimal digits
    auto deserialize_bytes() -> Result<Vec<u8>>;

    auto deserialize_unit() -> Result<>;

    auto deserialize_unit_struct(Str) -> Result<> { return this->deserialize_unit(); }

    template <typename T>
    IB_ALWAYS_INLINE auto deserialize_option() -> Result<Option<T>>
    {
        auto null_res = this->parse_none();
        _TRY(null_res);
        const auto outer = m_visiting;
        const auto start = null_res.unwrap_unchecked();
        if (!start)
        {
            return Option<T>{};
        }
        m_visiting = *start;
        auto res = this->deserialize_any<T>();
        _TRY(res);
        m_visiting = outer;
        return Option<T>{res.unwrap_unchecked()};
    }

    /// checks the syntax of a value. does not recurse, so that the nesting is only limited by the memory
    auto deserialize_ignored() -> Result<serde::IgnoredAny>;

    /// any value, to deserialize it later with `serde::from_content`
    auto deserialize_content() -> Result<Content>;

    auto deserialize_seq() IB_LIFETIMEBOUND -> Result<SeqAccess>;
    auto deserialize_dict() IB_LIFETIMEBOUND -> Result<MapAccess>;
    auto deserialize_obj() IB_LIFETIMEBOUND -> Result<MapAccess>;

    /// see `serde::deserialize_struct`
    auto deserialize_struct(Str name, Slice<const Str> fields) IB_LIFETIMEBOUND -> Result<MapAccess>;

    /// a variant without a value is a string, any other is an object with its name as the only key
    auto deserialize_enum(Str name, Slice<const Str> variants) IB_LIFETIMEBOUND -> Result<EnumAccess>;

private:
    /// calls `f`, an error without a position gets the one of the value that was read
    IB_ALWAYS_INLINE auto visit(auto&& f) -> decltype(f())
    {
        const auto outer = mem::replace(m_visiting, usize{NOWHERE});
        auto res = f();
        const auto offset = mem::replace(m_visiting, usize{outer});
        if (res.is_err() && offset != NOWHERE)
        {
            return this->with_position(res.unwrap_err_unchecked(), offset);
        }
        return res;
    }

    template <typename T>
    IB_ALWAYS_INLINE auto dispatch() -> Result<T>
    {
        if constexpr (requires { T::deserialize(*this); })
        {
            return T::deserialize(*this);
        }
        else if constexpr (trait::same_<T, bool>)
        {
            return this->deserialize_bool();
        }
        else if constexpr (trait::int_<T> || serde::wide_int_<T>)
        {
            return this->template deserialize_int<T>();
        }
        else if constexpr (trait::flt_<T>)
        {
            return this->template deserialize_flt<T>();
        }
        else if constexpr (trait::same_<T, String>)
        {
            return this->deserialize_string();
        }
        else if constexpr (trait::same_<T, Str>)
        {
            return this->deserialize_str();
        }
        else
        {
            return serde::detail::deserialize_builtin<T>(*this);
        }
    }

private:
    // the parser, the functions have the names of upstream

    using Text = detail::Text;
    using Number = detail::Number;
    template <typename T>
    using At = detail::At<T>;

    auto peek() const -> char32_t;
    auto next() -> char32_t;
    void advance_if(char32_t c);

    auto expect_char(char expected, ErrorCode eof, ErrorCode unexpected) -> Result<usize>;
    auto expect_str(Str expected, ErrorCode eof, ErrorCode unexpected) -> Result<>;
    auto expect_collection_end(char close, ErrorCode eof, ErrorCode unexpected) -> Result<>;
    /// false if there are no more elements, `close` is read then
    auto next_element(bool is_first, char close, ErrorCode eof) -> Result<bool>;

    auto skip_whitespace() -> Result<>;
    auto skip_comment() -> Result<>;

    auto parse_null() -> Result<>;
    /// where the value starts, none if it is `null`
    auto parse_none() -> Result<Option<usize>>;
    auto parse_bool() -> Result<bool>;
    auto parse_number() -> Result<At<Number>>;
    auto parse_decimal_number(bool neg, usize start) -> Result<Number>;
    auto parse_hex_number(bool neg, usize start) -> Result<Number>;

    auto parse_string() -> Result<At<Text>>;
    auto parse_string_characters(char delimiter) -> Result<Text>;
    auto parse_escape_sequence(usize offset) -> Result<Option<char32_t>>;
    auto parse_unicode_escape_sequence(usize offset) -> Result<char32_t>;
    auto parse_escape_sequence_digits(usize offset, u32 length) -> Result<u32>;

    auto parse_key() -> Result<At<Text>>;
    auto parse_identifier() -> Result<Text>;

    auto decode_hex(const At<Text>& text) const -> Result<Vec<u8>>;
    auto to_char(const At<Text>& text) const -> Result<char32_t>;
    auto to_borrowed(const At<Text>& text) const -> Result<Str>;

    /// reads a value, or the start of a collection: then `open` is its end
    auto skip_scalar(char& open) -> Result<>;
    auto skip_value(Vec<At<char>>& open) -> Result<>;

    /// reads any value into `out`
    auto read_content(Content& out) -> Result<>;
    auto read_scalar(Content& out, char32_t c) -> Result<>;
    auto read_items(Content& out) -> Result<>;
    auto read_entries(Content& out) -> Result<>;
    auto read_entry(MapAccess& access, Vec<Content::Entry>& entries) -> Result<Content*>;

    /// the rest of an enum, after its name
    auto find_variant(Str name, Slice<const Str> variants, const At<Text>& variant, bool is_unit, usize outer)
        -> Result<EnumAccess>;

    auto err_at(usize offset, ErrorCode code) const -> Error;
    auto custom_err_at(usize offset, String msg) const -> Error;
    auto with_position(Error error, usize offset) const -> Error;
};

/// deserializes the JSON5 text `input` into a `T`. fails if the JSON5 is malformed or we can't map it to a `T`
template <typename T>
auto from_str(Str input IB_LIFETIMEBOUND) -> Result<T>
{
    auto des = Deserializer::from_str(input);
    auto res = des.deserialize_any<T>();
    _TRY(res);
    _TRY(des.end());
    return res;
}

class IB_GSL_POINTER Deserializer::SeqAccess
{
    Deserializer* m_des;
    usize m_outer;
    bool m_is_first = true;
    bool m_is_done = false;

    friend class Deserializer;

    SeqAccess(Deserializer& des, usize outer) : m_des{&des}, m_outer{outer} {}

public:
    /// none if there are no more
    template <typename T>
    auto next_element() -> Result<Option<T>>
    {
        auto res = this->next<T>();
        _TRY(res);
        auto item = res.unwrap_unchecked();
        return item ? Option<T>{mem::move(item->val)} : Option<T>{};
    }

    /// like `next_element`, for any type
    template <typename T>
    auto next() -> Result<Option<serde::Element<T>>>
    {
        auto more_res = this->has_next();
        _TRY(more_res);
        if (!more_res.unwrap_unchecked())
        {
            return Option<serde::Element<T>>{};
        }
        auto res = m_des->deserialize_any<T>();
        _TRY(res);
        return Option<serde::Element<T>>{serde::Element<T>{res.unwrap_unchecked()}};
    }

    template <typename T>
    auto for_each(auto&& f) -> Result<>
    {
        while (true)
        {
            auto more_res = this->has_next();
            _TRY(more_res);
            if (!more_res.unwrap_unchecked())
            {
                return this->end();
            }
            auto res = m_des->deserialize_any<T>();
            _TRY(res);
            f(res.unwrap_unchecked());
        }
    }

    /// has to be called unless there are no more elements, an error if there are any
    auto end() -> Result<>;

private:
    auto has_next() -> Result<bool>;
};

/// deserializes the key of an object: numbers and the like are parsed from its text
class IB_GSL_POINTER Deserializer::KeyDeserializer
{
    Deserializer* m_des;

    friend class Deserializer;

    explicit KeyDeserializer(Deserializer& des) : m_des{&des} {}

public:
    using Error = json5::Error;

    template <typename T = Unit>
    using Result = json5::Result<T>;

    static constexpr auto is_human_readable() -> bool { return true; }

    static auto custom_error(Str msg) -> Error { return Deserializer::custom_error(msg); }

    template <typename T>
    auto deserialize_any() -> Result<T>
    {
        return m_des->visit([&] { return this->dispatch<T>(); });
    }

    auto deserialize_bool() -> Result<bool> { return this->parse<bool>(); }

    template <typename T>
    auto deserialize_int() -> Result<T>
    {
        return this->parse<T>();
    }

    template <trait::flt_ T>
    auto deserialize_flt() -> Result<T>
    {
        return this->parse<T>();
    }

    auto deserialize_unit() -> Result<> { return this->parse<Unit>(); }

    auto deserialize_unit_struct(Str) -> Result<> { return this->deserialize_unit(); }

    auto deserialize_char() -> Result<char32_t>;
    auto deserialize_string() -> Result<String>;
    auto deserialize_str() -> Result<Str>;
    auto deserialize_bytes() -> Result<Vec<u8>>;
    auto deserialize_ignored() -> Result<serde::IgnoredAny>;
    auto deserialize_content() -> Result<Content>;

    /// never none, otherwise we don't know if "null" is `None` or `Some("null")`
    template <typename T>
    auto deserialize_option() -> Result<Option<T>>
    {
        auto res = this->deserialize_any<T>();
        _TRY(res);
        return Option<T>{res.unwrap_unchecked()};
    }

    auto deserialize_enum(Str name, Slice<const Str> variants) -> Result<EnumAccess>;

    // a key is none of these

    auto deserialize_seq() -> Result<SeqAccess> { return this->invalid_type("a sequence"); }

    auto deserialize_dict() -> Result<MapAccess>;
    auto deserialize_obj() -> Result<MapAccess>;
    auto deserialize_struct(Str name, Slice<const Str> fields) -> Result<MapAccess>;

private:
    template <typename T>
    auto dispatch() -> Result<T>
    {
        if constexpr (requires { T::deserialize(*this); })
        {
            return T::deserialize(*this);
        }
        else if constexpr (trait::num_<T> || trait::same_<T, bool> || serde::wide_int_<T>)
        {
            return this->parse<T>();
        }
        else if constexpr (trait::same_<T, String>)
        {
            return this->deserialize_string();
        }
        else if constexpr (trait::same_<T, Str>)
        {
            return this->deserialize_str();
        }
        else if constexpr (serde::detail::IsTuple<T>::VALUE)
        {
            return this->invalid_type(string::format("a tuple of size {}", tuple::tuple_size_v<T>).as_str());
        }
        else if constexpr (serde::detail::ArrayReader<T>::VALUE)
        {
            return this->invalid_type(string::format("an array of length {}", detail::ArrayLen<T>::VALUE).as_str());
        }
        else
        {
            return serde::detail::deserialize_builtin<T>(*this);
        }
    }

    /// the positions of the errors are the ones in the key
    template <typename T>
    auto parse() -> Result<T>
    {
        auto key_res = m_des->parse_key();
        _TRY(key_res);
        const auto key = key_res.unwrap_unchecked();
        return json5::from_str<T>(key.val.as_str());
    }

    auto invalid_type(Str expected) -> Error;
};

class IB_GSL_POINTER Deserializer::MapAccess
{
    Deserializer* m_des;
    usize m_start;
    usize m_outer;
    usize m_key = 0;
    bool m_is_first = true;
    bool m_is_done = false;

    friend class Deserializer;

    MapAccess(Deserializer& des, usize start, usize outer) : m_des{&des}, m_start{start}, m_outer{outer} {}

public:
    /// none if there are no more
    template <typename K>
    auto next_key() -> Result<Option<K>>
    {
        auto more_res = this->has_next();
        _TRY(more_res);
        if (!more_res.unwrap_unchecked())
        {
            return Option<K>{};
        }
        auto res = KeyDeserializer{*m_des}.template deserialize_any<K>();
        _TRY(res);
        return Option<K>{res.unwrap_unchecked()};
    }

    /// the key without converting it
    auto next_name() -> Result<Option<detail::Text>>;

    /// the value of the last key
    template <typename V>
    auto next_value() -> Result<V>
    {
        _TRY(this->expect_colon());
        return m_des->deserialize_any<V>();
    }

    template <typename V>
    auto for_each(auto&& f) -> Result<>
    {
        while (true)
        {
            auto key_res = this->next_name();
            _TRY(key_res);
            const auto key = key_res.unwrap_unchecked();
            if (!key)
            {
                return this->end();
            }
            auto res = this->next_value<V>();
            _TRY(res);
            f(key->as_str(), res.unwrap_unchecked());
        }
    }

    /// like `for_each`, with keys that are not strings
    template <typename K, typename V>
    auto for_each_entry(auto&& f) -> Result<>
    {
        while (true)
        {
            // an `Option` cannot be in an `Option`
            auto more_res = this->has_next();
            _TRY(more_res);
            if (!more_res.unwrap_unchecked())
            {
                return this->end();
            }
            auto key_res = KeyDeserializer{*m_des}.template deserialize_any<K>();
            _TRY(key_res);
            auto res = this->next_value<V>();
            _TRY(res);
            f(key_res.unwrap_unchecked(), res.unwrap_unchecked());
        }
    }

    /// has to be called unless there are no more entries, an error if there are any
    auto end() -> Result<>;

    // for `serde::deserialize_struct`

    /// an error about the last key
    auto name_error(Str msg) const -> Error;
    auto duplicate_field(Str name) const -> Error;
    auto missing_field(Str name) const -> Error;

private:
    auto has_next() -> Result<bool>;
    auto expect_colon() -> Result<>;
};

/// the variant of an enum. one of the functions has to be called, the one of the variant
class IB_GSL_POINTER Deserializer::EnumAccess
{
    Deserializer* m_des;
    usize m_index;
    usize m_outer;
    Str m_enum;
    Str m_variant;
    bool m_is_unit;

    friend class Deserializer;

    EnumAccess(Deserializer& des, usize index, usize outer, Str name, Str variant, bool is_unit)
        : m_des{&des}, m_index{index}, m_outer{outer}, m_enum{name}, m_variant{variant}, m_is_unit{is_unit}
    {
    }

public:
    /// the position in the names of the variants
    auto index() const -> usize { return m_index; }

    auto unit_variant() -> Result<>;

    template <typename T>
    auto newtype_variant() -> Result<T>
    {
        _TRY(this->expect_value("newtype variant"));
        auto res = m_des->deserialize_any<T>();
        _TRY(res);
        _TRY(this->finish());
        return res;
    }

    template <typename... T>
    auto tuple_variant() -> Result<Tuple<T...>>
    {
        _TRY(this->expect_value("tuple variant"));
        auto seq_res = m_des->deserialize_seq();
        _TRY(seq_res);
        auto seq = Values{seq_res.unwrap_unchecked(), *this, sizeof...(T)};
        auto res = serde::detail::ReadTuple<Deserializer, T...>::next(*m_des, seq);
        _TRY(res);
        _TRY(this->finish());
        return res;
    }

    template <typename... T>
    auto struct_variant(serde::StructInfo info, serde::Field<T>... fields) -> Result<>
    {
        _TRY(this->expect_value("struct variant"));
        _TRY(serde::deserialize_struct(*m_des, info, fields...));
        return this->finish();
    }

private:
    /// the values of a tuple variant, it is an error if there are not enough
    struct Values
    {
        SeqAccess inn;
        const EnumAccess& access;
        usize expected;
        usize len = 0;

    public:
        template <typename T>
        auto next() -> Result<Option<serde::Element<T>>>
        {
            auto res = inn.next<T>();
            if (res.is_ok() && res.as_ok()->is_none())
            {
                return access.invalid_length(len, expected);
            }
            len += 1;
            return res;
        }

        auto end() -> Result<> { return inn.end(); }
    };

    auto expect_value(Str expected) const -> Result<>;
    auto invalid_length(usize len, usize expected) const -> Error;
    auto finish() -> Result<>;
};

}  // namespace ib::json5
