// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/serde/serde.hpp"

namespace ib::serde
{

/// the parts of a `Node` that are the same for most of them. a node is a value of a tree, that has
///
///   using Error                                    // can be moved
///   using Seq                                      // `next() -> Option<Node>` and `len()`
///   using Map                                      // `next() -> Option<NodeEntry<Node>>` and `len()`
///   static auto custom_error(Str msg) -> Error
///   auto kind() const -> Kind
///   auto as_bool() const -> bool                   // these are called if the kind is right
///   auto as_int() const -> Result<Int, Error>
///   auto as_float() const -> Result<f64, Error>
///   auto as_str() const -> Str
///   auto datetime_string() const -> String
///   auto seq() const -> Seq
///   auto map() const -> Map
struct NodeBase
{
    /// whether strings are parsed as other types, like the keys of a document
    static constexpr bool PARSES_STR = false;

    /// whether the keys of its maps are
    static constexpr bool PARSES_KEYS = true;

    /// whether a datetime is a string for the types that are not datetimes
    static constexpr bool DATETIME_IS_STR = false;

    /// whether it is an error if a type does not read every element of a sequence
    static constexpr bool REJECTS_REST = false;

    auto span() const -> Option<Range<usize>> { return {}; }

    static void set_span(auto&, Option<Range<usize>>) {}

    static auto has_span(const auto&) -> bool { return true; }

    static void add_key(auto&, Str) {}

    /// the string, if it is a part of the input, and not a part of the tree
    auto borrowed_str() const -> Option<Str> { return {}; }

    /// for the messages
    auto type_name() const -> Str { return ""; }

    /// the message if a unit variant has a value
    auto not_empty_seq() const -> Str { return "expected empty array"; }

    auto not_an_enum() const -> Str { return "wanted string or table"; }

    /// whether the variants with fields do not allow others
    static constexpr bool VALIDATES_VARIANTS = false;
};

template <typename N>
struct NodeEntry
{
    Str key;
    Option<Range<usize>> key_span;
    N val;
    /// whether the key is a part of the input
    bool is_borrowed = false;
};

/// a string that is a map key
template <typename N, bool PARSES = N::PARSES_KEYS>
class KeyNode : public NodeBase
{
    Str m_key;
    Option<Range<usize>> m_span;
    bool m_is_borrowed;

public:
    static constexpr bool PARSES_STR = PARSES;
    using Error = typename N::Error;

    struct Seq
    {
        auto next() -> Option<KeyNode> { return {}; }
        auto len() const -> usize { return 0; }
    };

    struct Map
    {
        auto next() -> Option<NodeEntry<KeyNode>> { return {}; }
        auto len() const -> usize { return 0; }
    };

    KeyNode(Str key, Option<Range<usize>> span, bool is_borrowed = false)
        : m_key{key}, m_span{span}, m_is_borrowed{is_borrowed}
    {
    }

    auto borrowed_str() const -> Option<Str> { return m_is_borrowed ? Option<Str>{m_key} : Option<Str>{}; }

    static auto custom_error(Str msg) -> Error { return N::custom_error(msg); }

    static void set_span(Error& error, Option<Range<usize>> span) { N::set_span(error, span); }

    static auto has_span(const Error& error) -> bool { return N::has_span(error); }

    auto span() const -> Option<Range<usize>> { return m_span; }

    auto kind() const -> Kind { return Kind::String; }

    auto as_bool() const -> bool { return false; }

    auto as_int() const -> result::Result<Int, Error> { return Int{}; }

    auto as_float() const -> result::Result<f64, Error> { return 0.0; }

    auto as_str() const -> Str { return m_key; }

    auto datetime_string() const -> String { return {}; }

    auto seq() const -> Seq { return {}; }

    auto map() const -> Map { return {}; }
};

/// deserializes a value of a tree, see `NodeBase`
template <typename N>
class NodeDeserializer
{
    N m_node;
    bool m_validates_fields = false;

public:
    using Node = N;
    using Error = typename N::Error;

    template <typename T = Unit>
    using Result = result::Result<T, Error>;

    class SeqAccess;
    class MapAccess;
    class EnumAccess;

    explicit NodeDeserializer(N node) : m_node{node} {}

    static constexpr auto is_human_readable() -> bool { return true; }

    static auto custom_error(Str msg) -> Error { return N::custom_error(msg); }

    auto node() const -> const N& { return m_node; }

    template <typename T>
    auto deserialize_any() -> Result<T>
    {
        auto res = this->dispatch<T>();
        if (res.is_err())
        {
            auto error = res.unwrap_err_unchecked();
            if (!N::has_span(error))
            {
                N::set_span(error, m_node.span());
            }
            return error;
        }
        return res;
    }

public:
    // what the types call

    auto deserialize_bool() -> Result<bool>
    {
        if constexpr (N::PARSES_STR)
        {
            if (m_node.as_str() == "true" || m_node.as_str() == "false")
            {
                return m_node.as_str() == "true";
            }
            return N::custom_error("provided string was not `true` or `false`");
        }
        else
        {
            if (m_node.kind() != Kind::Bool)
            {
                return this->invalid_type("a boolean");
            }
            return m_node.as_bool();
        }
    }

    template <typename T>
    auto deserialize_int() -> Result<T>
    {
        if constexpr (N::PARSES_STR)
        {
            const auto val = Int::from_str(m_node.as_str());
            const auto res = val ? val->template to<T>() : Option<T>{};
            if (!res)
            {
                return N::custom_error(serde::invalid_int_key(m_node.as_str()));
            }
            return T(*res);
        }
        else
        {
            if (m_node.kind() != Kind::Int)
            {
                return this->invalid_type(serde::int_name<T>());
            }
            auto int_res = m_node.as_int();
            _TRY(int_res);
            const auto val = int_res.unwrap_unchecked();
            const auto res = val.template to<T>();
            if (!res)
            {
                const auto unexpected = Unexpected::integer(val);
                return N::custom_error(serde::invalid_value(unexpected.as_str(), serde::int_name<T>()).as_str());
            }
            return T(*res);
        }
    }

    template <trait::flt_ T>
    auto deserialize_flt() -> Result<T>
    {
        if (m_node.kind() == Kind::Int)
        {
            auto int_res = m_node.as_int();
            _TRY(int_res);
            const auto val = int_res.unwrap_unchecked();
            const auto abs = f64(u64(val.abs)) + (sizeof(val.abs) > 8 ? f64(u64(val.abs >> 32 >> 32)) * 0x1p64 : 0);
            return T(val.neg ? -abs : abs);
        }
        if (m_node.kind() != Kind::Float)
        {
            return this->invalid_type(sizeof(T) == 4 ? "f32" : "f64");
        }
        auto res = m_node.as_float();
        _TRY(res);
        return T(res.unwrap_unchecked());
    }

    auto deserialize_char() -> Result<char32_t>
    {
        if (m_node.kind() != Kind::String)
        {
            return this->invalid_type("a character");
        }
        const auto res = serde::single_char(m_node.as_str());
        if (!res)
        {
            const auto unexpected = Unexpected::string(m_node.as_str());
            return N::custom_error(serde::invalid_value(unexpected.as_str(), "a character").as_str());
        }
        return char32_t(*res);
    }

    auto deserialize_string() -> Result<String>
    {
        if constexpr (N::DATETIME_IS_STR)
        {
            if (m_node.kind() == Kind::Datetime)
            {
                return m_node.datetime_string();
            }
        }
        if (m_node.kind() != Kind::String)
        {
            return this->invalid_type("a string");
        }
        return String::from(m_node.as_str());
    }

    /// the string has to be in the input, without any escapes
    auto deserialize_str() -> Result<Str>
    {
        const auto res = m_node.borrowed_str();
        if (!res)
        {
            return this->invalid_type("a borrowed string");
        }
        return Str{*res};
    }

    template <typename T>
    auto deserialize_option() -> Result<Option<T>>
    {
        if (m_node.kind() == Kind::None)
        {
            return Option<T>{};
        }
        auto res = this->deserialize_any<T>();
        _TRY(res);
        return Option<T>{res.unwrap_unchecked()};
    }

    auto deserialize_unit() -> Result<>
    {
        if (m_node.kind() != Kind::None)
        {
            return this->invalid_type("unit");
        }
        return result::Ok{};
    }

    auto deserialize_unit_struct(Str name) -> Result<>
    {
        if (m_node.kind() != Kind::None)
        {
            return this->invalid_type(string::format("unit struct {}", name).as_str());
        }
        return result::Ok{};
    }

    auto deserialize_ignored() -> Result<IgnoredAny> { return IgnoredAny{}; }

    auto deserialize_seq() -> Result<SeqAccess> { return this->deserialize_seq("a sequence"); }

    auto deserialize_seq(Str expected) -> Result<SeqAccess>
    {
        if (m_node.kind() != Kind::Seq)
        {
            return this->invalid_type(expected);
        }
        return SeqAccess{m_node.seq()};
    }

    auto deserialize_dict() -> Result<MapAccess> { return this->deserialize_dict("a map"); }

    auto deserialize_dict(Str expected) -> Result<MapAccess>
    {
        if (m_node.kind() != Kind::Map)
        {
            return this->invalid_type(expected);
        }
        return MapAccess{m_node.map()};
    }

    auto deserialize_obj() -> Result<MapAccess> { return this->deserialize_dict(); }

    /// the fields have to be in order if it is a sequence. see `serde::deserialize_struct`
    auto deserialize_struct(Str name, Slice<const Str> fields) -> Result<MapAccess>
    {
        if (m_node.kind() == Kind::Seq)
        {
            return MapAccess{m_node.seq(), name, fields};
        }
        if (m_node.kind() != Kind::Map)
        {
            return this->invalid_type(string::format("struct {}", name).as_str());
        }
        if (m_validates_fields)
        {
            _TRY(this->validate_fields(fields));
        }
        return MapAccess{m_node.map()};
    }

    auto deserialize_enum(Str name, Slice<const Str> variants) -> Result<EnumAccess>
    {
        if (m_node.kind() == Kind::String)
        {
            return EnumAccess::find({m_node.as_str(), m_node.span(), m_node}, false, variants);
        }
        if (m_node.kind() != Kind::Map)
        {
            const auto msg = m_node.not_an_enum();
            return N::custom_error(msg.is_empty() ? serde::invalid_type("unit variant", "string only").as_str() : msg);
        }
        auto map = m_node.map();
        if (map.len() != 1)
        {
            return N::custom_error(map.len() == 0 ? "wanted exactly 1 element, found 0 elements"
                                                  : "wanted exactly 1 element, more than 1 element");
        }
        (void)name;
        return EnumAccess::find(map.next().unwrap(), true, variants);
    }

    auto deserialize_content() -> Result<Content>
    {
        switch (m_node.kind())
        {
            case Kind::None:
                break;
            case Kind::Bool:
                return Content::from_bool(m_node.as_bool());
            case Kind::Int:
            {
                auto res = m_node.as_int();
                _TRY(res);
                return Content::from_int(res.unwrap_unchecked());
            }
            case Kind::Float:
            {
                auto res = m_node.as_float();
                _TRY(res);
                return Content::from_float(res.unwrap_unchecked());
            }
            case Kind::String:
                return Content::from_string(String::from(m_node.as_str()));
            case Kind::Datetime:
                return Content::from_datetime(m_node.datetime_string());
            case Kind::Seq:
            {
                auto items = Vec<Content>{};
                auto access = SeqAccess{m_node.seq()};
                _TRY(access.template for_each<Content>([&](Content val) { items.push(mem::move(val)); }));
                return Content::from_seq(mem::move(items));
            }
            case Kind::Map:
            {
                auto entries = Vec<Content::Entry>{};
                auto access = MapAccess{m_node.map()};
                _TRY(access.template for_each<Content>(
                    [&](Str key, Content val) { entries.push({String::from(key), mem::move(val)}); }));
                return Content::from_map(mem::move(entries));
            }
        }
        return Content{};
    }

    /// the text of a datetime, for the types of datetimes
    auto deserialize_datetime_string() -> Result<String>
    {
        if (m_node.kind() != Kind::Datetime)
        {
            return this->invalid_type("a TOML datetime");
        }
        return m_node.datetime_string();
    }

    /// for the types that contain where they were
    auto current_span() -> Result<Range<usize>>
    {
        const auto res = m_node.span();
        if (!res)
        {
            return N::custom_error("value is missing a span");
        }
        return Range<usize>{*res};
    }

    /// the error of a value that has another type
    auto invalid_type(Str expected) const -> Error
    {
        return N::custom_error(serde::invalid_type(this->unexpected().as_str(), expected).as_str());
    }

private:
    static auto end_of([[maybe_unused]] typename N::Seq& seq) -> Result<>
    {
        if constexpr (N::REJECTS_REST)
        {
            if (seq.next())
            {
                return N::custom_error(serde::invalid_length(seq.len(), "fewer elements in array").as_str());
            }
        }
        return result::Ok{};
    }

    template <typename T>
    auto dispatch() -> Result<T>
    {
        if constexpr (requires { T::deserialize(*this); })
        {
            return T::deserialize(*this);
        }
        else if constexpr (trait::same_<T, bool>)
        {
            return this->deserialize_bool();
        }
        else if constexpr (trait::int_<T> || wide_int_<T>)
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
            return detail::deserialize_builtin<T>(*this);
        }
    }

    auto unexpected() const -> String
    {
        switch (m_node.kind())
        {
            case Kind::None:
                return String::from("Option value");
            case Kind::Bool:
                return Unexpected::boolean(m_node.as_bool());
            case Kind::Int:
            {
                auto res = m_node.as_int();
                return res.is_ok() ? Unexpected::integer(res.unwrap_unchecked()) : String::from("integer");
            }
            case Kind::Float:
            {
                auto res = m_node.as_float();
                return res.is_ok() ? Unexpected::floating(res.unwrap_unchecked()) : String::from("floating point");
            }
            case Kind::String:
                return Unexpected::string(m_node.as_str());
            case Kind::Seq:
                return String::from("sequence");
            case Kind::Datetime:
                if (N::DATETIME_IS_STR)
                {
                    return Unexpected::string(m_node.datetime_string().as_str());
                }
                break;
            case Kind::Map:
                break;
        }
        return String::from("map");
    }

    auto validate_fields(Slice<const Str> fields) const -> Result<>
    {
        auto extra = String{};
        auto span = Option<Range<usize>>{};
        auto map = m_node.map();
        while (auto entry = map.next())
        {
            auto is_known = false;
            for (const auto& name : fields)
            {
                is_known = is_known || name == entry->key;
            }
            if (!is_known)
            {
                span = extra.is_empty() ? entry->key_span : span;
                extra.push_str(extra.is_empty() ? "" : ", ");
                extra.push_str(entry->key);
            }
        }
        if (extra.is_empty())
        {
            return result::Ok{};
        }

        auto known = String{};
        for (const auto& name : fields)
        {
            known.push_str(known.is_empty() ? "" : ", ");
            known.push_str(name);
        }
        auto error =
            N::custom_error(string::format("unexpected keys in table: {}, available keys: {}", extra, known).as_str());
        N::set_span(error, span);
        return error;
    }

    void validate_variant() { m_validates_fields = N::VALIDATES_VARIANTS; }
};

template <typename N>
class NodeDeserializer<N>::SeqAccess
{
    Option<typename N::Seq> m_seq{};
    Vec<N> m_items{};
    usize m_pos = 0;

public:
    explicit SeqAccess(typename N::Seq seq) : m_seq{mem::move(seq)} {}
    explicit SeqAccess(Vec<N> items) : m_items{mem::move(items)} {}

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
    auto next() -> Result<Option<Element<T>>>
    {
        auto node = m_seq ? m_seq->next() : (m_pos < m_items.len() ? Option<N>{m_items[m_pos++]} : Option<N>{});
        if (!node)
        {
            return Option<Element<T>>{};
        }
        auto des = NodeDeserializer{*node};
        auto res = des.template deserialize_any<T>();
        _TRY(res);
        return Option<Element<T>>{Element<T>{res.unwrap_unchecked()}};
    }

    template <typename T>
    auto for_each(auto&& f) -> Result<>
    {
        while (true)
        {
            auto res = this->next<T>();
            _TRY(res);
            auto item = res.unwrap_unchecked();
            if (!item)
            {
                return result::Ok{};
            }
            f(mem::move(item->val));
        }
    }

    /// more elements than were read are ignored, unless the node rejects them
    auto end() -> Result<> { return m_seq ? NodeDeserializer::end_of(*m_seq) : Result<>{result::Ok{}}; }
};

template <typename N>
class NodeDeserializer<N>::MapAccess
{
    Option<typename N::Map> m_map{};
    Option<typename N::Seq> m_seq{};
    Str m_struct{};
    Slice<const Str> m_fields{};
    usize m_pos = 0;
    Option<NodeEntry<N>> m_entry{};

public:
    explicit MapAccess(typename N::Map map) : m_map{mem::move(map)} {}
    /// the values of a struct, without the names of the fields
    MapAccess(typename N::Seq seq, Str name, Slice<const Str> fields)
        : m_seq{mem::move(seq)}, m_struct{name}, m_fields{fields}
    {
    }

    /// none if there are no more
    template <typename K>
    auto next_key() -> Result<Option<K>>
    {
        if (!this->next_entry())
        {
            return Option<K>{};
        }
        auto des = NodeDeserializer<KeyNode<N>>{KeyNode<N>{m_entry->key, m_entry->key_span, m_entry->is_borrowed}};
        auto res = des.template deserialize_any<K>();
        _TRY(res);
        return Option<K>{res.unwrap_unchecked()};
    }

    /// the key without converting it
    auto next_name() -> Result<Option<String>>
    {
        if (!this->next_entry())
        {
            return Option<String>{};
        }
        return Option<String>{String::from(m_entry->key)};
    }

    /// the value of the last key
    template <typename V>
    auto next_value() -> Result<V>
    {
        ib::assert_(m_entry.is_some(), "MapAccess::next_value: there is no key");
        const auto entry = NodeEntry<N>{*m_entry};
        m_entry = {};
        auto des = NodeDeserializer{entry.val};
        auto res = des.template deserialize_any<V>();
        if (res.is_err())
        {
            auto error = res.unwrap_err_unchecked();
            if (!N::has_span(error))
            {
                N::set_span(error, entry.key_span);
            }
            m_map ? N::add_key(error, entry.key) : void();
            return error;
        }
        return res;
    }

    template <typename V>
    auto for_each(auto&& f) -> Result<>
    {
        while (this->next_entry())
        {
            const auto key = m_entry->key;
            auto res = this->next_value<V>();
            _TRY(res);
            f(key, res.unwrap_unchecked());
        }
        return result::Ok{};
    }

    /// like `for_each`, with keys that are not strings
    template <typename K, typename V>
    auto for_each_entry(auto&& f) -> Result<>
    {
        while (true)
        {
            auto key_res = this->next_key<K>();
            _TRY(key_res);
            auto key = key_res.unwrap_unchecked();
            if (!key)
            {
                return result::Ok{};
            }
            auto res = this->next_value<V>();
            _TRY(res);
            f(mem::move(*key), res.unwrap_unchecked());
        }
    }

    auto end() -> Result<> { return m_seq ? NodeDeserializer::end_of(*m_seq) : Result<>{result::Ok{}}; }

    /// an error about the last key
    auto name_error(Str msg) const -> Error
    {
        auto error = N::custom_error(msg);
        m_entry ? N::set_span(error, m_entry->key_span) : void();
        return error;
    }

    auto missing_field(Str name) const -> Error
    {
        if (m_seq)
        {
            const auto expected = string::format(
                "struct {} with {} element{}", m_struct, m_fields.len(), m_fields.len() == 1 ? Str{""} : Str{"s"});
            return N::custom_error(serde::invalid_length(m_pos, expected.as_str()).as_str());
        }
        return N::custom_error(serde::missing_field(name).as_str());
    }

private:
    auto next_entry() -> bool
    {
        if (m_map)
        {
            m_entry = m_map->next();
            return m_entry.is_some();
        }
        m_entry = {};
        if (m_pos < m_fields.len())
        {
            if (auto node = m_seq->next())
            {
                m_entry = Option<NodeEntry<N>>{NodeEntry<N>{m_fields[m_pos++], node->span(), *node}};
            }
        }
        return m_entry.is_some();
    }
};

/// the variant of an enum. one of the functions has to be called, the one of the variant
template <typename N>
class NodeDeserializer<N>::EnumAccess
{
    usize m_index;
    bool m_has_value;
    N m_node;

public:
    static auto find(NodeEntry<N> entry, bool has_value, Slice<const Str> variants) -> Result<EnumAccess>
    {
        for (auto i = usize{0}; i < variants.len(); ++i)
        {
            if (variants[i] == entry.key)
            {
                return EnumAccess{i, has_value, entry.val};
            }
        }
        auto error = N::custom_error(serde::unknown_variant(entry.key, variants).as_str());
        N::set_span(error, entry.key_span);
        return error;
    }

    /// the position in the names of the variants
    auto index() const -> usize { return m_index; }

    auto unit_variant() -> Result<>
    {
        if (!m_has_value)
        {
            return result::Ok{};
        }
        if (m_node.kind() == Kind::Seq)
        {
            return m_node.seq().len() == 0 ? Result<>{result::Ok{}} : this->error(m_node.not_empty_seq());
        }
        if (m_node.kind() == Kind::Map)
        {
            return m_node.map().len() == 0 ? Result<>{result::Ok{}} : this->error("expected empty table");
        }
        return this->error(string::format("expected table, found {}", m_node.type_name()).as_str());
    }

    template <typename T>
    auto newtype_variant() -> Result<T>
    {
        if (!m_has_value)
        {
            return EnumAccess::is_unit("newtype variant");
        }
        return NodeDeserializer{m_node}.template deserialize_any<T>();
    }

    /// the values are an array, or a table with the keys `0`, `1` and so on
    template <typename... T>
    auto tuple_variant() -> Result<Tuple<T...>>
    {
        if (!m_has_value)
        {
            return EnumAccess::is_unit("tuple variant");
        }
        auto items = Vec<N>{};
        if (m_node.kind() == Kind::Seq)
        {
            auto seq = m_node.seq();
            while (auto item = seq.next())
            {
                items.push(*item);
            }
        }
        else if (m_node.kind() == Kind::Map)
        {
            auto map = m_node.map();
            while (auto entry = map.next())
            {
                const auto idx = Int::from_str(entry->key);
                if (!idx || idx->neg || idx->abs != items.len())
                {
                    auto error = N::custom_error(
                        string::format("expected table key `{}`, but was `{}`", items.len(), entry->key).as_str());
                    N::set_span(error, entry->key_span);
                    return error;
                }
                items.push(entry->val);
            }
        }
        else
        {
            return this->error(string::format("expected table, found {}", m_node.type_name()).as_str());
        }
        if (items.len() != sizeof...(T))
        {
            return this->error(string::format("expected tuple with length {}", sizeof...(T)).as_str());
        }

        auto des = NodeDeserializer{m_node};
        auto access = SeqAccess{mem::move(items)};
        return detail::ReadTuple<NodeDeserializer, T...>::next(des, access);
    }

    template <typename... T>
    auto struct_variant(StructInfo info, Field<T>... fields) -> Result<>
    {
        if (!m_has_value)
        {
            return EnumAccess::is_unit("struct variant");
        }
        auto des = NodeDeserializer{m_node};
        des.validate_variant();
        auto res = serde::deserialize_struct(des, info, fields...);
        if (res.is_err())
        {
            auto error = res.unwrap_err_unchecked();
            N::has_span(error) ? void() : N::set_span(error, m_node.span());
            return error;
        }
        return res;
    }

private:
    EnumAccess(usize index, bool has_value, N node) : m_index{index}, m_has_value{has_value}, m_node{node} {}

    auto error(Str msg) const -> Error
    {
        auto res = N::custom_error(msg);
        N::set_span(res, m_node.span());
        return res;
    }

    static auto is_unit(Str expected) -> Error
    {
        return N::custom_error(serde::invalid_type("unit variant", expected).as_str());
    }
};

/// the values of a `Content`, with the errors of the deserializer that it comes from
template <typename D>
class ContentNode : public NodeBase
{
    const Content* m_content;

public:
    static constexpr bool PARSES_KEYS = false;
    using Error = typename D::Error;

    class Seq
    {
        Slice<const Content> m_items;
        usize m_pos = 0;

    public:
        explicit Seq(Slice<const Content> items) : m_items{items} {}

        auto next() -> Option<ContentNode>
        {
            return m_pos < m_items.len() ? Option<ContentNode>{ContentNode{m_items[m_pos++]}} : Option<ContentNode>{};
        }

        auto len() const -> usize { return m_items.len(); }
    };

    class Map
    {
        Slice<const Content::Entry> m_entries;
        usize m_pos = 0;

    public:
        explicit Map(Slice<const Content::Entry> entries) : m_entries{entries} {}

        auto next() -> Option<NodeEntry<ContentNode>>
        {
            if (m_pos == m_entries.len())
            {
                return {};
            }
            const auto& entry = m_entries[m_pos++];
            return NodeEntry<ContentNode>{entry.key.as_str(), {}, ContentNode{entry.val}};
        }

        auto len() const -> usize { return m_entries.len(); }
    };

    explicit ContentNode(const Content& content) : m_content{&content} {}

    static auto custom_error(Str msg) -> Error { return D::custom_error(msg); }

    auto kind() const -> Kind { return m_content->kind(); }

    auto as_bool() const -> bool { return m_content->as_bool(); }

    auto as_int() const -> result::Result<Int, Error> { return m_content->as_int(); }

    auto as_float() const -> result::Result<f64, Error> { return m_content->as_float(); }

    auto as_str() const -> Str { return m_content->as_str(); }

    auto datetime_string() const -> String { return String::from(m_content->as_str()); }

    auto seq() const -> Seq { return Seq{m_content->seq()}; }

    auto map() const -> Map { return Map{m_content->map()}; }
};

/// deserializes what was read before, for the deserializer `D`. can be called again if there is an error
template <typename T, typename D>
auto from_content(const Content& content) -> D::template Result<T>
{
    auto des = NodeDeserializer<ContentNode<D>>{ContentNode<D>{content}};
    return des.template deserialize_any<T>();
}

}  // namespace ib::serde
