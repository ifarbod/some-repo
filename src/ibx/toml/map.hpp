// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/map.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/collections.hpp"

namespace ib::toml
{

class Value;

namespace de
{
class DeArray;
}  // namespace de

namespace detail
{

struct Access;

template <typename K, typename V>
struct IsTable : trait::const_t<false>
{
};

/// a `Map<String, Value>` can be read and written, see table.hpp
template <>
struct IsTable<String, Value> : trait::const_t<true>
{
};

template <typename V>
struct TableOps;

}  // namespace detail

/// a map that is sorted by its keys, or in the order of insertion if ib is built with `ibx_toml_preserve_order`.
///
/// `Table` has the values of a document. it is formatted as TOML, every other map like a debug output
template <typename K, typename V>
class IB_GSL_OWNER Map
{
#ifdef IB_TOML_PRESERVE_ORDER
    using Inn = collections::IndexMap<K, V>;
#else
    using Inn = collections::BTreeMap<K, V>;
#endif

    Inn m_map{};
    // for the parser: how the table was created
    bool m_is_dotted = false;
    bool m_is_implicit = false;
    bool m_is_inline = false;

    static constexpr bool IS_TABLE = detail::IsTable<K, V>::VALUE;

public:
    using Key = K;
    using Value = V;
    using Entry = collections::Entry<Inn>;
    using Iter = typename Inn::Iter;
    using IterMut = typename Inn::IterMut;

#ifdef IB_TOML_PRESERVE_ORDER
    static constexpr bool PRESERVES_ORDER = true;
#else
    static constexpr bool PRESERVES_ORDER = false;
#endif

public:
    static auto with_capacity([[maybe_unused]] usize capacity) -> Map
    {
        auto res = Map{};
#ifdef IB_TOML_PRESERVE_ORDER
        res.m_map.reserve(capacity);
#endif
        return res;
    }

    auto len() const -> usize { return m_map.len(); }

    auto is_empty() const -> bool { return m_map.is_empty(); }

    void clear() { m_map.clear(); }

    auto contains_key(const auto& key) const -> bool { return m_map.contains_key(key); }

    auto get(const auto& key) const -> Option<const V&> { return m_map.get(key); }

    auto get_mut(const auto& key) -> Option<V&> { return m_map.get_mut(key); }

    auto get_key_value(const auto& key) const -> Option<Tuple<const K&, const V&>> { return m_map.get_key_value(key); }

    /// the value, which has to exist
    auto operator[](const auto& key) const IB_LIFETIMEBOUND->const V&
    {
        const auto res = m_map.get(key);
        ib::assert_(res.is_some(), "Map: there is no such key");
        return *res;
    }

    auto operator[](const auto& key) IB_LIFETIMEBOUND->V&
    {
        auto res = m_map.get_mut(key);
        ib::assert_(res.is_some(), "Map: there is no such key");
        return *res;
    }

    /// sets the value of a key, and returns the old one
    auto insert(K key, V val) -> Option<V> { return m_map.insert(mem::move(key), mem::move(val)); }

    /// removes a key. the others stay in order
    auto remove(const auto& key) -> Option<V>
    {
        auto res = this->remove_entry(key);
        return res ? Option<V>{mem::move(res->template get<1>())} : Option<V>{};
    }

    auto remove_entry(const auto& key) -> Option<Tuple<K, V>>
    {
#ifdef IB_TOML_PRESERVE_ORDER
        return m_map.shift_remove_entry(key);
#else
        return m_map.remove_entry(key);
#endif
    }

    /// keeps the entries for which `f(const K&, V&)` is true
    void retain(auto&& f) { m_map.retain(f); }

    auto entry(K key) IB_LIFETIMEBOUND -> Entry { return m_map.entry(mem::move(key)); }

    /// inserts the entries of another map
    void extend(Map other)
    {
        mem::move(other).into_each([&](K key, V val) { this->insert(mem::move(key), mem::move(val)); });
    }

    auto iter() const -> Iter { return m_map.iter(); }

    auto iter_mut() -> IterMut { return m_map.iter_mut(); }

    auto keys() const
    {
        return m_map.iter().map([](Tuple<const K&, const V&> x) -> const K& { return x.template get<0>(); });
    }

    auto values() const
    {
        return m_map.iter().map([](Tuple<const K&, const V&> x) -> const V& { return x.template get<1>(); });
    }

    /// moves every entry out, in order: `f(K, V)`
    void into_each(auto&& f) && { mem::move(m_map).into_each(f); }

public:
    // of a table, see `Value` for the same functions

    /// parses a document
    static auto from_str(Str s)
        requires(IS_TABLE)
    {
        return detail::TableOps<V>::from_str(s);
    }

    /// serializes a structure into a table
    static auto try_from(const auto& val)
        requires(IS_TABLE)
    {
        return detail::TableOps<V>::try_from(val);
    }

    /// deserializes a structure from the values
    template <typename T>
    auto try_into() const
        requires(IS_TABLE)
    {
        return detail::TableOps<V>::template try_into<T>(*this);
    }

    /// a document with the values
    auto to_string() const -> String
        requires(IS_TABLE)
    {
        return detail::TableOps<V>::to_string(*this);
    }

public:
    // trait: Clone
    auto clone() const -> Map
    {
        auto res = Map{};
        res.m_map = m_map.clone();
        res.m_is_dotted = m_is_dotted;
        res.m_is_implicit = m_is_implicit;
        res.m_is_inline = m_is_inline;
        return res;
    }

    // trait: ops::Eq, the order does not matter
    auto operator==(const Map& other) const -> bool { return m_map == other.m_map; }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        if constexpr (IS_TABLE)
        {
            f.write_str(detail::TableOps<V>::to_string(*this).as_str());
        }
        else
        {
            m_map.fmt(f);
        }
    }

    // trait: serde::Serialize
    void serialize(auto& ser) const { m_map.serialize(ser); }

    // trait: serde::Deserialize
    template <typename D>
        requires(IS_TABLE)
    static auto deserialize(D& des) -> D::template Result<Map>
    {
        return detail::TableOps<V>::deserialize(des);
    }

private:
    friend struct detail::Access;
};

namespace detail
{

/// what only the parser may do
struct Access
{
    static auto is_dotted(auto& map) -> decltype(auto) { return (map.m_is_dotted); }

    static auto is_implicit(auto& map) -> decltype(auto) { return (map.m_is_implicit); }

    static auto is_inline(auto& map) -> decltype(auto) { return (map.m_is_inline); }

    static auto is_array_of_tables(auto& array) -> decltype(auto) { return (array.m_is_array_of_tables); }

    /// the key can be changed, but it must stay equal to what it was
    static void each_mut(auto& map, auto&& f)
    {
        auto entries = mem::take(map.m_map);
        mem::move(entries).into_each(
            [&](auto key, auto val)
            {
                f(key, val);
                map.m_map.insert(mem::move(key), mem::move(val));
            });
    }
};

}  // namespace detail

}  // namespace ib::toml
