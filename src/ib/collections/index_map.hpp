// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/collections/entry.hpp"

namespace ib::collections
{

/// a hash map that iterates in insertion order, like Rust's `indexmap`.
///
/// the entries are stored in a vector, a separate table maps the hashes to indices. a map of a few entries has no
/// table, and is searched linearly.
template <typename K, typename V>
class IB_GSL_OWNER IndexMap
{
public:
    using Key = K;
    using Value = V;

    struct Pos
    {
        usize idx;
        bool found;
    };

private:
    struct Slot
    {
        K key;
        V val;
    };

    static constexpr usize LINEAR_LEN = 8;
    static constexpr u32 EMPTY = 0;

    Vec<Slot> m_slots{};
    // index + 1 of a slot, or `EMPTY`. the length is a power of two, and at least 4/3 of the number of slots
    Vec<u32> m_table{};

public:
    static auto with_capacity(usize capacity) -> IndexMap
    {
        auto res = IndexMap{};
        res.reserve(capacity);
        return res;
    }

    auto len() const -> usize { return m_slots.len(); }

    auto is_empty() const -> bool { return m_slots.is_empty(); }

    auto capacity() const -> usize { return m_slots.capacity(); }

    void reserve(usize additional)
    {
        m_slots.reserve(additional);
        this->reserve_table(additional);
    }

    void clear()
    {
        m_slots.clear();
        m_table.clear();
    }

public:
    auto contains_key(const auto& key) const -> bool { return this->search(key).found; }

    auto get_index_of(const auto& key) const -> Option<usize>
    {
        const auto pos = this->search(key);
        return pos.found ? Option<usize>{pos.idx} : Option<usize>{};
    }

    auto get(const auto& key) const -> Option<const V&>
    {
        const auto pos = this->search(key);
        return pos.found ? Option<const V&>{m_slots[pos.idx].val} : Option<const V&>{};
    }

    auto get_mut(const auto& key) -> Option<V&>
    {
        const auto pos = this->search(key);
        return pos.found ? Option<V&>{m_slots[pos.idx].val} : Option<V&>{};
    }

    auto get_key_value(const auto& key) const -> Option<Tuple<const K&, const V&>>
    {
        const auto pos = this->search(key);
        return pos.found ? this->get_index(pos.idx) : Option<Tuple<const K&, const V&>>{};
    }

    auto get_index(usize idx) const -> Option<Tuple<const K&, const V&>>
    {
        if (idx >= m_slots.len())
        {
            return {};
        }
        return Tuple<const K&, const V&>{m_slots[idx].key, m_slots[idx].val};
    }

    /// the key is mutable, but it must stay equal to what it was
    auto get_index_mut(usize idx) -> Option<Tuple<K&, V&>>
    {
        if (idx >= m_slots.len())
        {
            return {};
        }
        return Tuple<K&, V&>{m_slots[idx].key, m_slots[idx].val};
    }

    /// appends an entry, or replaces the value of an existing one, which stays where it is and keeps its key
    auto insert(K key, V val) -> Option<V>
    {
        const auto pos = this->search(key);
        if (pos.found)
        {
            return mem::replace(m_slots[pos.idx].val, mem::move(val));
        }
        this->insert_at(pos, mem::move(key), mem::move(val));
        return {};
    }

    auto entry(K key) IB_LIFETIMEBOUND -> Entry<IndexMap>
    {
        const auto pos = this->search(key);
        return Entry<IndexMap>{*this, mem::move(key), pos};
    }

    /// removes an entry, and moves everything behind it to the front: O(n)
    auto shift_remove(const auto& key) -> Option<V>
    {
        const auto pos = this->search(key);
        if (!pos.found)
        {
            return {};
        }
        return this->remove_at(pos).template get<1>();
    }

    auto shift_remove_entry(const auto& key) -> Option<Tuple<K, V>>
    {
        const auto pos = this->search(key);
        if (!pos.found)
        {
            return {};
        }
        return this->remove_at(pos);
    }

    /// removes an entry, and puts the last one in its place: O(1)
    auto swap_remove(const auto& key) -> Option<V>
    {
        const auto pos = this->search(key);
        if (!pos.found)
        {
            return {};
        }

        const auto last = m_slots.len() - 1;
        if (!m_table.is_empty())
        {
            const auto last_cell = this->cell_of(last);
            this->erase_cell(this->cell_of(pos.idx));
            if (last != pos.idx)
            {
                // erasing may have moved the cell
                const auto cell = m_table[last_cell] == u32(last + 1) ? last_cell : this->cell_of(last);
                m_table[cell] = u32(pos.idx + 1);
            }
        }
        // `Vec::swap_remove` relocates the last element
        auto slot = mem::move(m_slots[pos.idx]);
        if (last != pos.idx)
        {
            m_slots[pos.idx] = mem::move(m_slots[last]);
        }
        m_slots.truncate(last);
        return mem::move(slot.val);
    }

    /// keeps the entries for which `f(const K&, V&)` is true
    void retain(auto&& f)
    {
        const auto len = m_slots.len();
        m_slots.retain([&](Slot& slot) -> bool { return f(static_cast<const K&>(slot.key), slot.val); });
        if (m_slots.len() != len)
        {
            this->rebuild_table();
        }
    }

    /// stable sort, `f(const K&, const V&, const K&, const V&)` returns a negative number if the first entry is less
    void sort_by(auto&& f)
    {
        detail::sort_by(
            m_slots, [&](const Slot& b, const Slot& a) -> bool { return f(b.key, b.val, a.key, a.val) < 0; });
        this->rebuild_table();
    }

    void sort_keys()
    {
        this->sort_by([](const K& a, const V&, const K& b, const V&) -> i32
            { return detail::as_key(a) < detail::as_key(b) ? -1 : (detail::as_key(b) < detail::as_key(a)); });
    }

public:
    template <typename T, typename S>
    struct IB_GSL_POINTER RawIter : iter::Iterator<Tuple<const K&, T&>>
    {
        using Item = Tuple<const K&, T&>;
        S* IB_NULLABLE m_ptr;
        S* IB_NULLABLE m_end;

    public:
        auto len() const -> usize { return usize(m_end - m_ptr); }

        auto next() -> Option<Item>
        {
            if (m_ptr == m_end)
            {
                return {};
            }
            auto& slot = *m_ptr++;
            return Item{slot.key, slot.val};
        }

        auto next_back() -> Option<Item>
        {
            if (m_ptr == m_end)
            {
                return {};
            }
            auto& slot = *--m_end;
            return Item{slot.key, slot.val};
        }
    };

    using Iter = RawIter<const V, const Slot>;
    using IterMut = RawIter<V, Slot>;

    auto iter() const -> Iter { return {{}, m_slots.as_ptr(), m_slots.as_ptr() + m_slots.len()}; }

    auto iter_mut() -> IterMut { return {{}, m_slots.as_mut_ptr(), m_slots.as_mut_ptr() + m_slots.len()}; }

    /// moves every entry out, in order: `f(K, V)`
    void into_each(auto&& f) &&
    {
        auto slots = mem::take(m_slots);
        m_table.clear();
        for (auto& slot : slots)
        {
            f(mem::move(slot.key), mem::move(slot.val));
        }
    }

public:
    // trait: Clone
    auto clone() const -> IndexMap
    {
        auto res = IndexMap::with_capacity(m_slots.len());
        for (const auto& slot : m_slots)
        {
            res.m_slots.push(Slot{detail::clone(slot.key), detail::clone(slot.val)});
        }
        res.rebuild_table();
        return res;
    }

    // trait: ops::Eq, the order does not matter
    auto operator==(const IndexMap& other) const -> bool
    {
        if (this->len() != other.len())
        {
            return false;
        }
        for (const auto& slot : m_slots)
        {
            const auto pos = other.search(slot.key);
            if (!pos.found || !(other.m_slots[pos.idx].val == slot.val))
            {
                return false;
            }
        }
        return true;
    }

    // trait: fmt::Display
    void fmt(auto& f) const { f.debug_map().entries(this->iter()).finish(); }

    // trait: serde::Serialize
    void serialize(auto& ser) const
    {
        auto imp = ser.serialize_obj();
        for (const auto& slot : m_slots)
        {
            imp.serialize_entry(slot.key, slot.val);
        }
    }

    // trait: serde::Deserialize
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<IndexMap>
    {
        auto res = IndexMap{};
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

private:
    friend class Entry<IndexMap>;

    auto value_at(Pos pos) -> V& { return m_slots[pos.idx].val; }

    auto key_at(Pos pos) -> K& { return m_slots[pos.idx].key; }

    auto insert_at(Pos, K key, V val) -> Pos
    {
        const auto idx = m_slots.len();
        this->reserve_table(1);
        m_slots.push(Slot{mem::move(key), mem::move(val)});
        if (!m_table.is_empty())
        {
            this->link(idx);
        }
        return {idx, true};
    }

    auto remove_at(Pos pos) -> Tuple<K, V>
    {
        if (!m_table.is_empty())
        {
            this->erase_cell(this->cell_of(pos.idx));
            if (pos.idx + 1 != m_slots.len())
            {
                for (auto& cell : m_table)
                {
                    cell -= cell > pos.idx + 1 ? 1 : 0;
                }
            }
        }
        auto slot = m_slots.remove(pos.idx);
        return Tuple<K, V>{mem::move(slot.key), mem::move(slot.val)};
    }

    auto search(const auto& raw_key) const -> Pos
    {
        const auto& key = detail::as_key(raw_key);
        if (m_table.is_empty())
        {
            const auto p = m_slots.as_ptr();
            for (auto idx = usize{0}; idx < m_slots.len(); ++idx)
            {
                if (detail::as_key(p[idx].key) == key)
                {
                    return {idx, true};
                }
            }
            return {m_slots.len(), false};
        }

        for (auto cell = this->home_of(key);; cell = this->next_cell(cell))
        {
            const auto val = m_table.get_unchecked(cell);
            if (val == EMPTY)
            {
                return {m_slots.len(), false};
            }
            if (detail::as_key(m_slots.get_unchecked(val - 1).key) == key)
            {
                return {val - 1, true};
            }
        }
    }

    // MARK: table

    auto home_of(const auto& key) const -> usize
    {
        auto h = DefaultHasher{};
        h.write_any(key);
        const auto x = h.finish();
        return usize(x ^ (x >> 32)) & (m_table.len() - 1);
    }

    auto next_cell(usize cell) const -> usize { return (cell + 1) & (m_table.len() - 1); }

    /// the cell that refers to a slot
    auto cell_of(usize idx) const -> usize
    {
        auto cell = this->home_of(detail::as_key(m_slots[idx].key));
        while (m_table[cell] != u32(idx + 1))
        {
            cell = this->next_cell(cell);
        }
        return cell;
    }

    void link(usize idx)
    {
        auto cell = this->home_of(detail::as_key(m_slots[idx].key));
        while (m_table[cell] != EMPTY)
        {
            cell = this->next_cell(cell);
        }
        m_table[cell] = u32(idx + 1);
    }

    /// empties a cell, and closes the gap in the probe sequences that run over it
    void erase_cell(usize cell)
    {
        const auto mask = m_table.len() - 1;
        auto gap = cell;
        for (auto cur = this->next_cell(gap); m_table[cur] != EMPTY; cur = this->next_cell(cur))
        {
            const auto home = this->home_of(detail::as_key(m_slots[m_table[cur] - 1].key));
            // can it move to the gap without ending up in front of its home
            if (((cur - home) & mask) >= ((cur - gap) & mask))
            {
                m_table[gap] = m_table[cur];
                gap = cur;
            }
        }
        m_table[gap] = EMPTY;
    }

    void reserve_table(usize additional)
    {
        const auto len = m_slots.len() + additional;
        if (len <= LINEAR_LEN || len <= m_table.len() / 4 * 3)
        {
            return;
        }
        ib::assert_(len < num::Int<u32>::MAX, "IndexMap: too many entries");

        auto cells = usize{16};
        while (cells / 4 * 3 < len)
        {
            cells *= 2;
        }
        m_table.clear();
        m_table.resize(cells, EMPTY);
        for (auto idx = usize{0}; idx < m_slots.len(); ++idx)
        {
            this->link(idx);
        }
    }

    void rebuild_table()
    {
        m_table.clear();
        this->reserve_table(0);
    }
};

}  // namespace ib::collections
