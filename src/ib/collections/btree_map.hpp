// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/collections/entry.hpp"

namespace ib::collections
{

/// a map that is sorted by its keys, with the interface and the observable behavior of Rust's `BTreeMap`.
///
/// it is a tree of a fixed height: sorted blocks of entries, in a sorted vector. inserting moves the entries of one
/// block, and the block headers when a block is split, which stays cheap for far more entries than a config has.
template <typename K, typename V>
class IB_GSL_OWNER BTreeMap
{
public:
    using Key = K;
    using Value = V;

    struct Pos
    {
        usize blk;
        usize idx;
        bool found;
    };

private:
    struct Slot
    {
        K key;
        V val;
    };
    using Block = Vec<Slot>;

    static constexpr usize BLOCK_LEN = 64;
    static constexpr usize FIRST_BLOCK_CAP = 8;

    // no block is empty
    Vec<Block> m_blocks{};
    usize m_len = 0;

public:
    BTreeMap() = default;

    BTreeMap(BTreeMap&& other) : m_blocks{mem::move(other.m_blocks)}, m_len{mem::take(other.m_len)} {}

    BTreeMap& operator=(BTreeMap&& other)
    {
        if (this != &other)
        {
            mem::swap(m_blocks, other.m_blocks);
            mem::swap(m_len, other.m_len);
        }
        return *this;
    }

    auto len() const -> usize { return m_len; }

    auto is_empty() const -> bool { return m_len == 0; }

    void clear()
    {
        m_blocks.clear();
        m_len = 0;
    }

public:
    auto contains_key(const auto& key) const -> bool { return this->search(key).found; }

    auto get(const auto& key) const -> Option<const V&>
    {
        const auto pos = this->search(key);
        return pos.found ? Option<const V&>{m_blocks[pos.blk][pos.idx].val} : Option<const V&>{};
    }

    auto get_mut(const auto& key) -> Option<V&>
    {
        const auto pos = this->search(key);
        return pos.found ? Option<V&>{m_blocks[pos.blk][pos.idx].val} : Option<V&>{};
    }

    auto get_key_value(const auto& key) const -> Option<Tuple<const K&, const V&>>
    {
        const auto pos = this->search(key);
        if (!pos.found)
        {
            return {};
        }
        const auto& slot = m_blocks[pos.blk][pos.idx];
        return Tuple<const K&, const V&>{slot.key, slot.val};
    }

    /// inserts an entry, or replaces the value of an existing one, which keeps its key
    auto insert(K key, V val) -> Option<V>
    {
        const auto pos = this->search(key);
        if (pos.found)
        {
            return mem::replace(this->value_at(pos), mem::move(val));
        }
        this->insert_at(pos, mem::move(key), mem::move(val));
        return {};
    }

    auto entry(K key) IB_LIFETIMEBOUND -> Entry<BTreeMap>
    {
        const auto pos = this->search(key);
        return Entry<BTreeMap>{*this, mem::move(key), pos};
    }

    auto remove(const auto& key) -> Option<V>
    {
        const auto pos = this->search(key);
        if (!pos.found)
        {
            return {};
        }
        return this->remove_at(pos).template get<1>();
    }

    auto remove_entry(const auto& key) -> Option<Tuple<K, V>>
    {
        const auto pos = this->search(key);
        if (!pos.found)
        {
            return {};
        }
        return this->remove_at(pos);
    }

    /// keeps the entries for which `f(const K&, V&)` is true
    void retain(auto&& f)
    {
        m_len = 0;
        for (auto& block : m_blocks)
        {
            block.retain([&](Slot& slot) -> bool { return f(static_cast<const K&>(slot.key), slot.val); });
            m_len += block.len();
        }
        m_blocks.retain([](Block& block) -> bool { return !block.is_empty(); });
    }

public:
    template <typename T, typename B>
    struct IB_GSL_POINTER RawIter : iter::Iterator<Tuple<const K&, T&>>
    {
        using Item = Tuple<const K&, T&>;
        B* IB_NULLABLE m_blocks;
        usize m_len;
        // the next entry from the front, and the end of the entries from the back
        usize m_blk = 0;
        usize m_idx = 0;
        usize m_back_blk;
        usize m_back_idx = 0;

    public:
        auto len() const -> usize { return m_len; }

        auto next() -> Option<Item>
        {
            if (m_len == 0)
            {
                return {};
            }
            m_len -= 1;
            auto& slot = m_blocks[m_blk][m_idx++];
            if (m_idx == m_blocks[m_blk].len())
            {
                m_blk += 1;
                m_idx = 0;
            }
            return Item{slot.key, slot.val};
        }

        auto next_back() -> Option<Item>
        {
            if (m_len == 0)
            {
                return {};
            }
            m_len -= 1;
            if (m_back_idx == 0)
            {
                m_back_blk -= 1;
                m_back_idx = m_blocks[m_back_blk].len();
            }
            auto& slot = m_blocks[m_back_blk][--m_back_idx];
            return Item{slot.key, slot.val};
        }
    };

    using Iter = RawIter<const V, const Block>;
    using IterMut = RawIter<V, Block>;

    auto iter() const -> Iter { return {{}, m_blocks.as_ptr(), m_len, 0, 0, m_blocks.len(), 0}; }

    auto iter_mut() -> IterMut { return {{}, m_blocks.as_mut_ptr(), m_len, 0, 0, m_blocks.len(), 0}; }

    /// moves every entry out, in order: `f(K, V)`
    void into_each(auto&& f) &&
    {
        auto blocks = mem::take(m_blocks);
        m_len = 0;
        for (auto& block : blocks)
        {
            for (auto& slot : block)
            {
                f(mem::move(slot.key), mem::move(slot.val));
            }
        }
    }

public:
    // trait: Clone
    auto clone() const -> BTreeMap
    {
        auto res = BTreeMap{};
        res.m_blocks.reserve(m_blocks.len());
        for (const auto& block : m_blocks)
        {
            auto& dst = res.m_blocks.push(Block::with_capacity(block.len()));
            for (const auto& slot : block)
            {
                dst.push(Slot{detail::clone(slot.key), detail::clone(slot.val)});
            }
        }
        res.m_len = m_len;
        return res;
    }

    // trait: ops::Eq
    auto operator==(const BTreeMap& other) const -> bool
    {
        if (m_len != other.m_len)
        {
            return false;
        }
        auto a = this->iter();
        auto b = other.iter();
        while (auto x = a.next())
        {
            const auto y = b.next();
            if (!(x->template get<0>() == y->template get<0>()) || !(x->template get<1>() == y->template get<1>()))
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
        for (const auto& block : m_blocks)
        {
            for (const auto& slot : block)
            {
                imp.serialize_entry(slot.key, slot.val);
            }
        }
    }

    // trait: serde::Deserialize
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<BTreeMap>
    {
        auto res = BTreeMap{};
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
    friend class Entry<BTreeMap>;

    auto value_at(Pos pos) -> V& { return m_blocks[pos.blk][pos.idx].val; }

    /// where a key is, or where it has to be inserted
    auto search(const auto& raw_key) const -> Pos
    {
        const auto& key = detail::as_key(raw_key);
        if (m_blocks.is_empty())
        {
            return {0, 0, false};
        }

        // the last block that starts with a key that is not greater
        auto lo = usize{0};
        auto hi = m_blocks.len();
        while (hi - lo > 1)
        {
            const auto mid = lo + (hi - lo) / 2;
            key < detail::as_key(m_blocks[mid][0].key) ? hi = mid : lo = mid;
        }
        const auto blk = lo;
        const auto& block = m_blocks[blk];

        // the first entry with a key that is not less
        lo = 0;
        hi = block.len();
        while (lo < hi)
        {
            const auto mid = lo + (hi - lo) / 2;
            detail::as_key(block[mid].key) < key ? lo = mid + 1 : hi = mid;
        }
        return {blk, lo, lo < block.len() && detail::as_key(block[lo].key) == key};
    }

    auto insert_at(Pos pos, K key, V val) -> Pos
    {
        if (m_blocks.is_empty())
        {
            // most maps are small and never have a second block
            m_blocks.reserve_exact(1);
            m_blocks.push(Block::with_capacity(FIRST_BLOCK_CAP));
        }
        if (m_blocks[pos.blk].len() == BLOCK_LEN)
        {
            // appending to the end leaves full blocks behind, and does not move anything
            const auto is_append = pos.blk + 1 == m_blocks.len() && pos.idx == BLOCK_LEN;
            const auto at = is_append ? BLOCK_LEN : BLOCK_LEN / 2;

            auto tail = Block{};
            for (auto& slot : m_blocks[pos.blk][Range{at, BLOCK_LEN}])
            {
                tail.push(mem::move(slot));
            }
            m_blocks[pos.blk].truncate(at);
            m_blocks.insert(pos.blk + 1, mem::move(tail));

            if (is_append || pos.idx > at)
            {
                pos.blk += 1;
                pos.idx -= at;
            }
        }
        m_blocks[pos.blk].insert(pos.idx, Slot{mem::move(key), mem::move(val)});
        m_len += 1;
        return {pos.blk, pos.idx, true};
    }

    auto remove_at(Pos pos) -> Tuple<K, V>
    {
        auto slot = m_blocks[pos.blk].remove(pos.idx);
        m_len -= 1;

        const auto len = m_blocks[pos.blk].len();
        if (len == 0)
        {
            IB_DISCARD(m_blocks.remove(pos.blk));
        }
        else if (pos.blk + 1 < m_blocks.len() && len + m_blocks[pos.blk + 1].len() <= BLOCK_LEN / 2)
        {
            auto next = m_blocks.remove(pos.blk + 1);
            m_blocks[pos.blk].append(next);
        }
        return Tuple<K, V>{mem::move(slot.key), mem::move(slot.val)};
    }
};

}  // namespace ib::collections
