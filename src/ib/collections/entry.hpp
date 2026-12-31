// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::collections
{

namespace detail
{

/// a key as the maps look it up: every string type is a `Str`, everything else is itself
template <typename Q>
constexpr auto as_key(const Q& key IB_LIFETIMEBOUND) -> decltype(auto)
{
    if constexpr (requires { Str{key}; })
    {
        return Str{key};
    }
    else if constexpr (requires { Str{key.as_str()}; })
    {
        return Str{key.as_str()};
    }
    else
    {
        return static_cast<const Q&>(key);
    }
}

/// trait: Clone, for the types that are copied by value as well
template <typename T>
auto clone(const T& val) -> T
{
    if constexpr (requires { val.clone(); })
    {
        return val.clone();
    }
    else
    {
        return T(val);
    }
}

/// stable bottom-up merge sort, `less(b, a)` tells whether `b` has to be in front of `a`
template <typename T>
void sort_by(Vec<T>& vals, auto&& less)
{
    const auto len = vals.len();
    if (len < 2)
    {
        return;
    }
    auto src = mem::take(vals);
    auto dst = Vec<T>::with_capacity(len);
    for (auto width = usize{1}; width < len; width *= 2)
    {
        const auto p = src.as_mut_ptr();
        for (auto lo = usize{0}; lo < len; lo += 2 * width)
        {
            const auto mid = cmp::min(lo + width, len);
            const auto hi = cmp::min(lo + 2 * width, len);
            auto a = lo;
            auto b = mid;
            while (a < mid || b < hi)
            {
                const auto take_b = a == mid || (b < hi && less(p[b], p[a]));
                dst.push(mem::move(p[take_b ? b++ : a++]));
            }
        }
        src.clear();
        mem::swap(src, dst);
    }
    vals = mem::move(src);
}

}  // namespace detail

/// a key in a map, that may or may not have a value.
/// the map must not be touched otherwise as long as the entry is alive
template <typename M>
class IB_GSL_POINTER Entry
{
    using K = typename M::Key;
    using V = typename M::Value;
    using Pos = typename M::Pos;

    M& m_map;
    K m_key;
    Pos m_pos;

public:
    Entry(M& map IB_LIFETIMEBOUND, K key, Pos pos) : m_map{map}, m_key{mem::move(key)}, m_pos{pos} {}

    auto key() const IB_LIFETIMEBOUND -> const K& { return m_key; }

    /// the key that is in the map, for an occupied entry. it must stay equal to what it was
    auto stored_key_mut() IB_LIFETIMEBOUND -> K&
    {
        ib::assert_(m_pos.found, "Entry::stored_key_mut: the entry is vacant");
        return m_map.key_at(m_pos);
    }

    auto is_occupied() const -> bool { return m_pos.found; }

    auto is_vacant() const -> bool { return !m_pos.found; }

    auto get() const -> Option<const V&>
    {
        if (!m_pos.found)
        {
            return {};
        }
        return Option<const V&>{m_map.value_at(m_pos)};
    }

    auto get_mut() -> Option<V&>
    {
        if (!m_pos.found)
        {
            return {};
        }
        return Option<V&>{m_map.value_at(m_pos)};
    }

    /// sets the value, and returns the old one
    auto insert(V val) -> Option<V>
    {
        if (m_pos.found)
        {
            return mem::replace(m_map.value_at(m_pos), mem::move(val));
        }
        this->insert_vacant(mem::move(val));
        return {};
    }

    /// removes the entry of an occupied key
    auto remove() -> V
    {
        ib::assert_(m_pos.found, "Entry::remove: the entry is vacant");
        m_pos.found = false;
        return m_map.remove_at(m_pos).template get<1>();
    }

    auto and_modify(auto&& f) -> Entry&
    {
        if (m_pos.found)
        {
            f(m_map.value_at(m_pos));
        }
        return *this;
    }

    auto or_insert(V val) -> V& { return m_pos.found ? m_map.value_at(m_pos) : this->insert_vacant(mem::move(val)); }

    auto or_insert_with(auto&& f) -> V& { return m_pos.found ? m_map.value_at(m_pos) : this->insert_vacant(f()); }

private:
    // the value outlives the key: a map that was asked for its key keeps a clone in the entry
    auto insert_vacant(V val) -> V&
    {
        m_pos = m_map.insert_at(m_pos, detail::clone(m_key), mem::move(val));
        return m_map.value_at(m_pos);
    }
};

}  // namespace ib::collections
