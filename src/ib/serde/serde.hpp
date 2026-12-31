// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/collections.hpp"

/// what the formats in `ib::serde` and `ibx` share, see docs/TOML.md for the protocol.
///
/// a type is serializable if it has `void serialize(auto& ser) const`, and deserializable if it has
/// `template <typename D> static auto deserialize(D& des) -> D::template Result<T>`.
/// `serialize_any` and `deserialize_any` of a format also take the types that cannot have one, like `i32` or `Option`
namespace ib::serde
{

#ifdef __SIZEOF_INT128__
#define IB_HAS_INT128 1
__extension__ typedef __int128 i128;           // NOLINT(modernize-use-using)
__extension__ typedef unsigned __int128 u128;  // NOLINT(modernize-use-using)
template <typename T>
concept wide_int_ = trait::any_<T, i128, u128>;
#else
#define IB_HAS_INT128 0
using u128 = u64;
template <typename T>
concept wide_int_ = false;
#endif

/// an integer of any type
struct Int
{
    u128 abs = 0;
    bool neg = false;

public:
    static constexpr auto from(auto val) -> Int
    {
        if constexpr (decltype(val)(-1) < decltype(val)(0))
        {
            return val < 0 ? Int{~u128(val) + 1, true} : Int{u128(val), false};
        }
        else
        {
            return Int{u128(val), false};
        }
    }

    /// none if it is out of the range of `T`
    template <typename T>
    constexpr auto to() const -> Option<T>
    {
        constexpr auto IS_SIGNED = T(-1) < T(0);
        constexpr auto MAX = u128(~u128{0} >> ((sizeof(u128) - sizeof(T)) * 8 + (IS_SIGNED ? 1 : 0)));
        if (neg ? (!IS_SIGNED || abs > MAX + 1) && abs != 0 : abs > MAX)
        {
            return {};
        }
        return neg ? T(~abs + 1) : T(abs);
    }

    /// parses digits with a sign in front of them. none if there is anything else, or if it does not fit
    static auto from_str(Str s) -> Option<Int>;

    // trait: fmt::Display
    void fmt(fmt::Formatter& f) const;
};

/// the kinds of values that a self-describing format has
enum class Kind : u8
{
    None,
    Bool,
    Int,
    Float,
    String,
    Datetime,
    Seq,
    Map,
};

// MARK: messages, they are the ones of the Rust crate

/// what was found instead of the expected value, like "integer `1`"
struct Unexpected
{
    static auto boolean(bool val) -> String;
    static auto integer(Int val) -> String;
    static auto floating(f64 val) -> String;
    static auto string(Str val) -> String;
};

auto invalid_type(Str unexpected, Str expected) -> String;
auto invalid_value(Str unexpected, Str expected) -> String;
auto invalid_length(usize len, Str expected) -> String;
auto missing_field(Str name) -> String;
auto duplicate_field(Str name) -> String;
auto unknown_field(Str name, Slice<const Str> expected) -> String;
auto unknown_variant(Str name, Slice<const Str> expected) -> String;

/// the message if a map key is not an integer
auto invalid_int_key(Str key) -> Str;

/// the only char of a string
auto single_char(Str s) -> Option<char32_t>;

template <typename T>
constexpr auto int_name() -> Str
{
    constexpr auto IS_SIGNED = T(-1) < T(0);
    switch (sizeof(T))
    {
        case 1:
            return IS_SIGNED ? "i8" : "u8";
        case 2:
            return IS_SIGNED ? "i16" : "u16";
        case 4:
            return IS_SIGNED ? "i32" : "u32";
        case 8:
            return IS_SIGNED ? "i64" : "u64";
        default:
            return IS_SIGNED ? "i128" : "u128";
    }
}

namespace detail
{

template <typename T>
struct RemoveCvref
{
    using Out = T;
};

template <typename T>
struct RemoveCvref<const T> : RemoveCvref<T>
{
};

template <typename T>
struct RemoveCvref<T&> : RemoveCvref<T>
{
};

template <usize I, typename T, typename... U>
struct Nth : Nth<I - 1, U...>
{
};

template <typename T, typename... U>
struct Nth<0, T, U...>
{
    using Out = T;
};

template <typename T>
struct IsOption : trait::const_t<false>
{
};

template <typename T>
struct IsOption<Option<T>> : trait::const_t<true>
{
    using Inn = T;
};

template <typename T>
struct IsBox : trait::const_t<false>
{
};

template <typename T>
struct IsBox<Box<T>> : trait::const_t<true>
{
    using Inn = T;
};

template <typename T>
struct IsTuple : trait::const_t<false>
{
};

template <typename... T>
struct IsTuple<Tuple<T...>> : trait::const_t<true>
{
};

template <typename T>
struct IsArray : trait::const_t<false>
{
};

template <typename T, usize N>
struct IsArray<T[N]> : trait::const_t<true>
{
    using Fixed = Array<T, N>;
    static constexpr usize LEN = N;
};

template <typename T>
struct ArrayReader : trait::const_t<false>
{
};

template <typename T, usize N>
struct ArrayReader<Array<T, N>> : trait::const_t<true>
{
    template <typename D>
    static auto read(D& des) -> D::template Result<Array<T, N>>
    {
        auto res = array::detail::Partial<T, N>{};
        auto seq_res = des.deserialize_seq();
        _TRY(seq_res);
        auto seq = seq_res.unwrap_unchecked();
        while (res.len() < N)
        {
            auto item_res = seq.template next<T>();
            _TRY(item_res);
            auto item = item_res.unwrap_unchecked();
            if (!item)
            {
                return D::custom_error(
                    serde::invalid_length(res.len(), string::format("an array of length {}", N).as_str()).as_str());
            }
            res.push(mem::move(item->val));
        }
        _TRY(seq.end());
        return res.finish();
    }
};

}  // namespace detail

// MARK: fields

/// what is not read
struct IgnoredAny
{
};

/// an element of a sequence, that may be an `Option` in an `Option`
template <typename T>
struct Element
{
    T val;
};

/// a field of a struct, and where its value goes
template <typename T>
struct Field
{
    Str name;
    T& dst;
    bool has_default = false;

public:
    /// `dst` stays as it is if the field is missing, like `#[serde(default)]`.
    /// this is always the case for an `Option`
    auto with_default() const -> Field { return {name, dst, true}; }
};

template <typename T>
auto field(Str name, T& dst) -> Field<T>
{
    return {name, dst};
}

struct StructInfo
{
    Str name;
    bool deny_unknown_fields = false;
};

namespace detail
{

template <typename D, typename T, typename Access>
IB_ALWAYS_INLINE auto read_field(Access& access, T& dst) -> typename D::template Result<>
{
    if constexpr (IsArray<T>::VALUE)
    {
        auto res = access.template next_value<typename IsArray<T>::Fixed>();
        _TRY(res);
        auto val = res.unwrap_unchecked();
        for (auto i = usize{0}; i < IsArray<T>::LEN; ++i)
        {
            dst[i] = mem::move(val[i]);
        }
    }
    else
    {
        auto res = access.template next_value<T>();
        _TRY(res);
        dst = res.unwrap_unchecked();
    }
    return result::Ok{};
}

/// the index of the next field that is in the input, none if there are no more.
/// not a part of `read_fields`, that recurses: the name is only on the stack while it is read
template <typename D, typename Access>
IB_NOINLINE auto next_field(Access& access, bool deny_unknown, Slice<const Str> names, bool* seen) ->
    typename D::template Result<Option<usize>>
{
    while (true)
    {
        auto key_res = access.next_name();
        _TRY(key_res);
        const auto key = key_res.unwrap_unchecked();
        if (!key)
        {
            return Option<usize>{};
        }

        auto idx = usize{0};
        while (idx < names.len() && names[idx] != key->as_str())
        {
            ++idx;
        }
        if (idx == names.len())
        {
            if (deny_unknown)
            {
                return access.name_error(serde::unknown_field(key->as_str(), names).as_str());
            }
            _TRY(access.template next_value<IgnoredAny>());
            continue;
        }
        if (seen[idx])
        {
            if constexpr (requires { access.duplicate_field(names[idx]); })
            {
                return access.duplicate_field(names[idx]);
            }
            else
            {
                return access.name_error(serde::duplicate_field(names[idx]).as_str());
            }
        }
        seen[idx] = true;
        return Option<usize>{idx};
    }
}

template <typename D, typename Access>
IB_NOINLINE auto end_fields(Access& access, Slice<const Str> names, const bool* seen, const bool* optional) ->
    typename D::template Result<>
{
    _TRY(access.end());
    for (auto i = usize{0}; i < names.len(); ++i)
    {
        if (!seen[i] && !optional[i])
        {
            return access.missing_field(names[i]);
        }
    }
    return result::Ok{};
}

template <typename D, typename Access, typename... T>
IB_ALWAYS_INLINE auto read_fields(Access& access, bool deny_unknown, Slice<const Str> names, Field<T>... fields) ->
    typename D::template Result<>
{
    bool seen[sizeof...(T) + 1] = {};
    while (true)
    {
        auto idx_res = detail::next_field<D>(access, deny_unknown, names, seen);
        _TRY(idx_res);
        const auto idx = idx_res.unwrap_unchecked();
        if (!idx)
        {
            break;
        }

        // one of them reads the value
        typename D::template Result<> res = result::Ok{};
        [[maybe_unused]]
        auto pos = usize{0};
        static_cast<void>(((pos++ == *idx && (res = detail::read_field<D>(access, fields.dst), true)) || ...));
        _TRY(res);
    }
    const bool optional[sizeof...(T) + 1] = {(fields.has_default || IsOption<T>::VALUE)...};
    return detail::end_fields<D>(access, names, seen, optional);
}

}  // namespace detail

/// reads the fields of a struct:
///
///   auto res = Point{};
///   _TRY(serde::deserialize_struct(des, {"Point"}, serde::field("x", res.x), serde::field("y", res.y)));
///   return res;
template <typename D, typename... T>
IB_ALWAYS_INLINE auto deserialize_struct(D& des, StructInfo info, Field<T>... fields) -> D::template Result<>
{
    const Str names[sizeof...(T) + 1] = {fields.name...};
    const auto all = Slice<const Str>{names, sizeof...(T)};
    auto access_res = des.deserialize_struct(info.name, all);
    _TRY(access_res);
    auto access = access_res.unwrap_unchecked();
    return detail::read_fields<D>(access, info.deny_unknown_fields, all, fields...);
}

/// reads an enum, of which every variant is a unit. returns the index of the variant
template <typename D>
auto deserialize_unit_enum(D& des, Str name, Slice<const Str> variants) -> D::template Result<usize>
{
    auto access_res = des.deserialize_enum(name, variants);
    _TRY(access_res);
    auto access = access_res.unwrap_unchecked();
    _TRY(access.unit_variant());
    return access.index();
}

// MARK: content

/// a value that was read before its type is known, for the enums without a tag, or with the tag in their fields
class Content
{
public:
    struct Entry;

    /// the only key of the map that a datetime is in formats that have none
    static constexpr auto DATETIME_KEY = Str{"$__toml_private_datetime"};

private:
    Kind m_kind = Kind::None;
    bool m_bool = false;
    f64 m_float = 0;
    Int m_int{};
    String m_str{};
    Vec<Content> m_seq{};
    Vec<Entry> m_map{};

public:
    Content();
    ~Content();
    Content(Content&& other);
    Content& operator=(Content&& other);

    static auto from_bool(bool val) -> Content;
    static auto from_int(Int val) -> Content;
    static auto from_float(f64 val) -> Content;
    static auto from_string(String val) -> Content;
    static auto from_datetime(String val) -> Content;
    static auto from_seq(Vec<Content> items) -> Content;
    static auto from_map(Vec<Entry> entries) -> Content;

    auto kind() const -> Kind { return m_kind; }

    auto as_bool() const -> bool { return m_bool; }

    auto as_int() const -> Int { return m_int; }

    auto as_float() const -> f64 { return m_float; }

    /// of a string or a datetime
    auto as_str() const -> Str { return m_str.as_str(); }

    auto seq() const -> Slice<const Content>;
    auto map() const -> Slice<const Entry>;

    /// removes an entry of a map, like the tag of an enum
    auto take(Str key) -> Option<Content>;
};

struct Content::Entry
{
    String key;
    Content val;
};

// MARK: types that have no `serialize`

namespace detail
{

template <typename S, typename T>
void serialize_builtin(S& ser, const T& val)
{
    if constexpr (trait::same_<T, char32_t>)
    {
        ser.serialize_char(val);
    }
    else if constexpr (wide_int_<T>)
    {
        ser.serialize_wide_int(val);
    }
    else if constexpr (IsOption<T>::VALUE)
    {
        val ? ser.serialize_some(*val) : ser.serialize_none();
    }
    else if constexpr (IsBox<T>::VALUE)
    {
        ser.serialize_any(*val);
    }
    else if constexpr (trait::same_<T, Unit>)
    {
        ser.serialize_unit();
    }
    else if constexpr (IsTuple<T>::VALUE)
    {
        auto seq = ser.serialize_seq();
        val.for_each([&](const auto& x) { seq.serialize_element(x); });
    }
    else
    {
        static_assert(false, "serde: the type is not serializable");
    }
}

}  // namespace detail

/// what `serialize_any` of a serializer does: calls the function for the type of `val`
template <typename S, typename V>
void serialize_value(S& ser, const V& val)
{
    using T = typename detail::RemoveCvref<V>::Out;
    if constexpr (requires { val.serialize(ser); })
    {
        val.serialize(ser);
    }
    else if constexpr (trait::same_<T, bool>)
    {
        ser.serialize_bool(val);
    }
    else if constexpr (trait::num_<T>)
    {
        ser.serialize_num(val);
    }
    else if constexpr (requires { Str{val}; })
    {
        ser.serialize_str(val);
    }
    else if constexpr (requires { Slice{val}; })
    {
        Slice{val}.serialize(ser);
    }
    else
    {
        detail::serialize_builtin(ser, val);
    }
}

namespace detail
{

template <typename D, typename... T>
struct ReadTuple
{
    static constexpr usize LEN = sizeof...(T);

    static auto read(D& des) -> D::template Result<Tuple<T...>>
    {
        auto seq_res = des.deserialize_seq();
        _TRY(seq_res);
        auto seq = seq_res.unwrap_unchecked();
        return ReadTuple::next(des, seq);
    }

    // the values are read one after another, and passed on until the tuple is complete
    template <typename Seq, typename... V>
    static auto next(D& des, Seq& seq, V&&... done) -> D::template Result<Tuple<T...>>
    {
        if constexpr (sizeof...(V) == LEN)
        {
            _TRY(seq.end());
            return Tuple<T...>{static_cast<V&&>(done)...};
        }
        else
        {
            using Item = typename Nth<sizeof...(V), T...>::Out;
            auto item_res = seq.template next<Item>();
            _TRY(item_res);
            auto item = item_res.unwrap_unchecked();
            if (!item)
            {
                const auto expected = string::format("a tuple of size {}", LEN);
                return D::custom_error(serde::invalid_length(sizeof...(V), expected.as_str()).as_str());
            }
            return ReadTuple::next(des, seq, static_cast<V&&>(done)..., mem::move(item->val));
        }
    }
};

template <typename D, typename T>
struct TupleReader;

template <typename D, typename... T>
struct TupleReader<D, Tuple<T...>> : ReadTuple<D, T...>
{
};

/// for the deserializers: the types that are made of others
template <typename T, typename D>
IB_ALWAYS_INLINE auto deserialize_builtin(D& des) -> D::template Result<T>
{
    if constexpr (trait::same_<T, char32_t>)
    {
        return des.deserialize_char();
    }
    else if constexpr (trait::same_<T, IgnoredAny>)
    {
        return des.deserialize_ignored();
    }
    else if constexpr (trait::same_<T, Content>)
    {
        return des.deserialize_content();
    }
    else if constexpr (trait::same_<T, Unit>)
    {
        return des.deserialize_unit();
    }
    else if constexpr (IsOption<T>::VALUE)
    {
        return des.template deserialize_option<typename IsOption<T>::Inn>();
    }
    else if constexpr (IsBox<T>::VALUE)
    {
        auto res = des.template deserialize_any<typename IsBox<T>::Inn>();
        _TRY(res);
        return T::new_(res.unwrap_unchecked());
    }
    else if constexpr (IsTuple<T>::VALUE)
    {
        return TupleReader<D, T>::read(des);
    }
    else if constexpr (ArrayReader<T>::VALUE)
    {
        return ArrayReader<T>::read(des);
    }
    else
    {
        static_assert(false, "serde: the type is not deserializable");
    }
}

}  // namespace detail

/// writes the key of a map into a string
class KeySerializer
{
    String m_key{};
    bool m_is_key = false;
    bool m_is_str = false;

public:
    static constexpr auto is_human_readable() -> bool { return true; }

    /// none if a value of this type cannot be a key
    static auto to_key(const auto& key, bool only_strings = false) -> Option<String>
    {
        auto ser = KeySerializer{};
        ser.serialize_any(key);
        return (only_strings ? ser.m_is_str : ser.m_is_key) ? Option<String>{mem::move(ser.m_key)} : Option<String>{};
    }

    void serialize_any(const auto& val)
    {
        using T = typename detail::RemoveCvref<decltype(val)>::Out;
        if constexpr (requires { val.serialize(*this); })
        {
            val.serialize(*this);
        }
        else if constexpr (trait::same_<T, bool>)
        {
            m_key = String::from(val ? "true" : "false");
            m_is_key = true;
        }
        else if constexpr (trait::int_<T> || wide_int_<T>)
        {
            m_key = string::format("{}", Int::from(val));
            m_is_key = true;
        }
        else if constexpr (trait::same_<T, char32_t>)
        {
            m_key.push(val);
            m_is_key = m_is_str = true;
        }
        else if constexpr (requires { Str{val}; })
        {
            this->serialize_str(val);
        }
    }

    void serialize_str(Str val)
    {
        m_key = String::from(val);
        m_is_key = m_is_str = true;
    }

    void serialize_unit_variant(Str variant) { this->serialize_str(variant); }

    // nothing else is a key
    struct Ignore
    {
        void serialize_element(const auto&) {}
        void serialize_entry(const auto&, const auto&) {}
    };

    void serialize_datetime(const auto&) {}
    void serialize_none() {}
    void serialize_some(const auto&) {}
    void serialize_unit() {}
    void serialize_unit_struct(Str) {}
    void serialize_bytes(Slice<const u8>) {}
    void serialize_error(Str) {}
    void serialize_newtype_variant(Str, const auto&) {}
    auto serialize_seq() -> Ignore { return {}; }
    auto serialize_obj() -> Ignore { return {}; }
    auto serialize_tuple_variant(Str) -> Ignore { return {}; }
    auto serialize_struct_variant(Str) -> Ignore { return {}; }
};

}  // namespace ib::serde
