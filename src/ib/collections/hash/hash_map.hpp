// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/collections/hash/hash_tbl.hpp"

namespace ib::collections::hash
{

template <typename K, typename V>
class IB_GSL_OWNER HashMap
{
    struct Entry
    {
        K key;
        V val;
    };
    HashTbl<Entry> m_inn;

public:
    static auto with_capacity(usize min_capacity) -> HashMap
    {
        auto res = HashMap{};
        res.m_inn.reserve(min_capacity);
        return res;
    }

    auto len() const -> usize { return m_inn.len(); }

    auto capacity() const -> usize { return m_inn.cap(); }

    void reserve(usize additional) { m_inn.reserve(additional); }

public:
    auto contains_key(const auto& key) const -> bool
    {
        const auto p = m_inn.search(key);
        return p != nullptr;
    }

    auto get(const auto& key) const -> Option<const V&>
    {
        if (auto* p = m_inn.search(key))
        {
            return p->val;
        }
        return {};
    }

    auto get_mut(const auto& key) -> Option<V&>
    {
        if (auto* p = m_inn.search(key))
        {
            return p->val;
        }
        return {};
    }

    auto try_insert(K key, V val) -> Option<V&>
    {
        auto tmp = Entry{mem::move(key), mem::move(val)};
        if (auto ref = m_inn.try_insert(mem::move(tmp)))
        {
            return ref->val;
        }
        return {};
    }

    auto insert(K key, V val) -> Option<V>
    {
        auto tmp = Entry{mem::move(key), mem::move(val)};
        if (auto res = m_inn.insert(mem::move(tmp)))
        {
            return mem::move(res->val);
        }
        return {};
    }

    auto remove(const K& key) -> Option<V>
    {
        return m_inn.remove(key).map([](auto entry) { return mem::move(entry.val); });
    }

    void clear() { m_inn.clear(); }

public:
    struct IB_GSL_POINTER Iter : iter::Iterator<Tuple<const K&, const V&>>
    {
        hash::Iter<const Entry> m_iter;

    public:
        auto next() -> Option<Tuple<const K&, const V&>>
        {
            if (auto entry = m_iter.next())
            {
                return Tuple<const K&, const V&>{entry->key, entry->val};
            }
            return {};
        }
    };

    struct IB_GSL_POINTER IterMut : iter::Iterator<Tuple<const K&, V&>>
    {
        hash::Iter<Entry> m_iter;

    public:
        auto next() -> Option<Tuple<const K&, V&>>
        {
            if (auto entry = m_iter.next())
            {
                return Tuple<const K&, V&>{entry->key, entry->val};
            }
            return {};
        }
    };

    auto iter() const -> Iter { return {{}, m_inn.iter()}; }

    auto iter_mut() -> IterMut { return {{}, m_inn.iter_mut()}; }

public:
    // trait: fmt::Display
    void fmt(auto& f) const { f.debug_map().entries(m_inn.iter()).finish(); }

    // trait: serde::Serialize
    void serialize(auto& ser) const
    {
        auto imp = ser.serialize_obj();
        m_inn.iter().for_each([&](const Entry& entry) { imp.serialize_entry(entry.key, entry.val); });
    }

    // trait: serde::Deserialize
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<HashMap>
    {
        auto res = HashMap{};
        auto imp_res = des.deserialize_dict();
        _TRY(imp_res);
        auto imp = imp_res.unwrap_unchecked();
        if constexpr (!trait::same_<K, String> && requires { imp.template for_each_entry<K, V>([](K, V) {}); })
        {
            auto entries_res =
                imp.template for_each_entry<K, V>([&](K key, V val) { res.insert(mem::move(key), mem::move(val)); });
            _TRY(entries_res);
        }
        else
        {
            _TRY(imp.template for_each<V>(
                [&](auto key, V val)
                {
                    if constexpr (trait::same_<K, String>)
                    {
                        res.insert(String::from(key), mem::move(val));
                    }
                    else
                    {
                        res.insert(key, mem::move(val));
                    }
                }));
        }
        return res;
    }
};

}  // namespace ib::collections::hash

namespace ib::collections
{
using hash::HashMap;
}  // namespace ib::collections
