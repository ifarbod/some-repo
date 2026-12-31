// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::collections::hash
{

static constexpr u8 CTRL_NUL = 0x80U;
static constexpr u8 CTRL_DEL = 0xFFU;

template <typename T>
struct IB_GSL_POINTER Iter : iter::Iterator<T&>
{
    const u8* IB_NULLABLE m_ctrl;
    T* IB_NULLABLE m_data;
    usize m_cap = 0;
    usize m_idx = 0;

public:
    auto next() -> Option<T&>
    {
        for (; m_idx < m_cap; m_idx++)
        {
            if (m_ctrl[m_idx] < CTRL_NUL)
            {
                return m_data[m_idx++];
            }
        }
        return {};
    }
};

template <typename T>
struct IB_GSL_POINTER Bucket
{
    static constexpr auto INVALID_IDX = num::Int<usize>::MAX;

    u8* IB_NULLABLE m_ctrl;
    T* IB_NULLABLE m_data;
    usize m_mask;
    usize m_hidx;

public:
    struct SearchResult
    {
        T* IB_NULLABLE ptr;
        usize idx;
    };

    auto search_nul() const -> usize
    {
        for (auto i = 0U; i <= m_mask; ++i)
        {
            const auto k = (m_hidx + i) & m_mask;
            if (m_ctrl[k] == CTRL_NUL)
            {
                return k;
            }
        }
        return INVALID_IDX;
    }

    auto search_key(u8 h2, const auto& key) const -> SearchResult
    {
        for (auto i = 0U; i <= m_mask; ++i)
        {
            const auto k = (m_hidx + i) & m_mask;
            const auto c = m_ctrl[k];
            if (c == h2 && m_data[k].key == key)
            {
                // found
                return {&m_data[k], k};
            }
            else if (c == CTRL_NUL)
            {
                // not found
                return {nullptr, 0};
            }
        }
        return {nullptr, 0};
    }

    auto search_for_insert(u8 h2, const auto& key) const -> SearchResult
    {
        auto del_idx = INVALID_IDX;

        for (auto i = 0U; i <= m_mask; ++i)
        {
            const auto k = (m_hidx + i) & m_mask;
            const auto c = m_ctrl[k];
            if (c == h2 && m_data[k].key == key)
            {
                return {&m_data[k], k};
            }
            else if (c == CTRL_NUL)
            {
                const auto ins_idx = del_idx != INVALID_IDX ? del_idx : k;
                return {nullptr, ins_idx};
            }
            else if (c == CTRL_DEL && del_idx == INVALID_IDX)
            {
                del_idx = k;
            }
        }
        return {nullptr, INVALID_IDX};
    }

    void insert_at(usize pos, u8 h2, T&& val)
    {
        m_ctrl[pos] = h2;
        ptr::write(m_data + pos, mem::move(val));
    }

    auto erase_at(usize pos) -> T
    {
        auto res = ptr::read(m_data + pos);
        m_ctrl[pos] = CTRL_DEL;
        return res;
    }

    auto remove(u8 h2, const auto& key) -> Option<T>
    {
        const auto [ptr, idx] = this->search_key(h2, key);
        if (!ptr)
        {
            return {};
        }
        return this->erase_at(idx);
    }

    auto try_insert(u8 h2, T&& entry) -> Option<T&>
    {
        const auto [ptr, idx] = this->search_for_insert(h2, entry.key);
        if (ptr)
        {
            return *ptr;
        }

        this->insert_at(idx, h2, mem::move(entry));
        return {};
    }

    auto insert(u8 h2, T&& entry) -> Option<T>
    {
        const auto [ptr, idx] = this->search_for_insert(h2, entry.key);
        if (ptr)
        {
            return mem::replace(*ptr, mem::move(entry));
        }

        this->insert_at(idx, h2, mem::move(entry));
        return {};
    }

    auto insert_new(u8 h2, T&& entry) -> bool
    {
        const auto idx = this->search_nul();
        if (idx == INVALID_IDX)
        {
            return false;
        }
        this->insert_at(idx, h2, mem::move(entry));
        return true;
    }
};

template <typename T, typename A = alloc::Global>
class IB_GSL_OWNER HashTbl
{
    static constexpr f64 LOAD_FACTOR = 0.75;
    u8* IB_NULLABLE m_ptr{nullptr};
    usize m_cap{0};
    usize m_len{0};
    usize m_rem{0};
    IB_NO_UNIQUE_ADDRESS
    A m_a{};

public:
    HashTbl() = default;

    ~HashTbl()
    {
        if (!m_ptr)
        {
            return;
        }

        this->clear();
        m_a.deallocate(m_ptr, HashTbl::layout(m_cap));
    }

    HashTbl(HashTbl&& other)
        : m_ptr{mem::take(other.m_ptr)}
        , m_cap{mem::take(other.m_cap)}
        , m_len{mem::take(other.m_len)}
        , m_rem{mem::take(other.m_rem)}
        , m_a{mem::move(other.m_a)}
    {
    }

    HashTbl& operator=(HashTbl&& other)
    {
        if (this != &other)
        {
            mem::swap(m_ptr, other.m_ptr);
            mem::swap(m_cap, other.m_cap);
            mem::swap(m_len, other.m_len);
            mem::swap(m_rem, other.m_rem);
            mem::swap(m_a, other.m_a);
        }
        return *this;
    }

    static auto with_capacity(usize min_cap) -> HashTbl
    {
        static constexpr usize MAX_CAP = num::Int<u32>::MAX;
        if (min_cap == 0)
        {
            return {};
        }

        ib::assert_(min_cap <= MAX_CAP, "HashTbl::with_capacity: min_cap(={}) > MAX_CAP(={})", min_cap, MAX_CAP);
        auto new_cap = usize{8U};
        while (new_cap < min_cap)
        {
            new_cap <<= 1;
        }

        auto res = HashTbl{};
        res.m_ptr = ptr::cast<u8>(res.m_a.allocate(HashTbl::layout(new_cap)));
        res.m_cap = new_cap;
        res.init();

        return res;
    }

    auto len() const -> usize { return m_len; }

    auto cap() const -> usize { return m_cap; }

    auto search(const auto& key) const -> T* IB_NULLABLE
    {
        if (m_len == 0)
        {
            return nullptr;
        }

        const auto h1_h2 = this->hidx(key);
        const auto h1 = h1_h2.template get<0>();
        const auto h2 = h1_h2.template get<1>();
        return this->bucket(h1).search_key(h2, key).ptr;
    }

    auto try_insert(T&& entry) -> Option<T&>
    {
        this->reserve(1);

        const auto h1_h2 = this->hidx(entry.key);
        const auto h1 = h1_h2.template get<0>();
        const auto h2 = h1_h2.template get<1>();
        auto bkt = this->bucket(h1);
        if (auto res = bkt.try_insert(h2, mem::move(entry)))
        {
            return res;
        }

        m_len += 1;
        m_rem -= 1;
        return {};
    }

    auto insert(T&& entry) -> Option<T>
    {
        this->reserve(1);

        const auto h1_h2 = this->hidx(entry.key);
        const auto h1 = h1_h2.template get<0>();
        const auto h2 = h1_h2.template get<1>();
        auto bkt = this->bucket(h1);
        if (auto res = bkt.insert(h2, mem::move(entry)))
        {
            return res;
        }
        m_len += 1;
        m_rem -= 1;
        return {};
    }

    auto remove(const auto& key) -> Option<T>
    {
        if (m_len == 0)
        {
            return {};
        }

        const auto h1_h2 = this->hidx(key);
        const auto h1 = h1_h2.template get<0>();
        const auto h2 = h1_h2.template get<1>();
        auto ret = this->bucket(h1).remove(h2, key);
        if (ret)
        {
            m_len -= 1;
        }
        return ret;
    }

    void clear()
    {
        if (m_len == 0)
        {
            return;
        }
        this->iter_mut().for_each([&](T& entry) { entry.~T(); });
        this->init();
    }

    void reserve(usize additional)
    {
        if (additional <= m_rem)
        {
            return;
        }

        this->rehash(m_len + additional);
    }

    using Iter = hash::Iter<const T>;
    auto iter() const -> Iter { return {{}, this->ctrl(), this->data(), m_cap}; }

    using IterMut = hash::Iter<T>;
    auto iter_mut() -> IterMut { return {{}, this->ctrl(), this->data(), m_cap}; }

private:
    static constexpr usize ALIGN = 16U;

    static auto layout(usize cap) -> mem::Layout
    {
        const auto ctrl_size = num::align_up(cap, ALIGN);
        const auto data_size = cap * sizeof(T);
        return mem::Layout{ctrl_size + data_size, ALIGN};
    }

    auto ctrl() const -> u8* IB_NULLABLE { return m_ptr; }

    auto data() const -> T* IB_NULLABLE
    {
        const auto ctrl_size = num::align_up(m_cap, ALIGN);
        return ptr::cast<T>(m_ptr + ctrl_size);
    }

    void init()
    {
        if (m_ptr == nullptr)
        {
            return;
        }
        const auto ctrl_size = num::align_up(m_cap, ALIGN);
        ptr::write_bytes(m_ptr, CTRL_NUL, ctrl_size);
        m_len = 0;
        m_rem = usize(f64(m_cap) * LOAD_FACTOR);
    }

    auto mask() const -> usize { return m_cap - 1; }

    auto hidx(const auto& key) const -> Tuple<usize, u8>
    {
        auto h = DefaultHasher{};
        h.write_any(key);

        const u64 hx = h.finish();
        const usize h1 = usize(hx) & this->mask();
        const auto h2 = u8((hx >> 57) & 0x7F);
        return {h1, h2};
    }

    auto bucket(usize h1) const -> Bucket<T> { return Bucket{this->ctrl(), this->data(), this->mask(), h1}; }

    void rehash(usize max_len)
    {
        const usize min_cap = usize(__builtin_ceil(f64(max_len) / LOAD_FACTOR));
        auto new_tbl = HashTbl::with_capacity(min_cap);

        // rehash all entries
        this->iter_mut().for_each(
            [&](T& entry)
            {
                const auto ret = new_tbl.rehash_insert(mem::move(entry));
                ib::assert_(ret, "HashTbl::rehash failed");
            });
        *this = mem::move(new_tbl);
    }

    auto rehash_insert(T&& entry) -> bool
    {
        if (m_rem == 0)
        {
            return false;
        }

        const auto h1_h2 = this->hidx(entry.key);
        const auto h1 = h1_h2.template get<0>();
        const auto h2 = h1_h2.template get<1>();
        const auto ret = this->bucket(h1).insert_new(h2, mem::move(entry));
        if (ret)
        {
            m_len += 1;
            m_rem -= 1;
        }
        return ret;
    }
};

}  // namespace ib::collections::hash
