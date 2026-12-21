// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc/alloc.hpp"
#include "ib/core/cmp.hpp"

namespace ib::raw_buf
{

template <typename T, typename A = alloc::Global>
class IB_GSL_OWNER RawBuf
{
    static constexpr auto min_cap() -> usize { return sizeof(T) <= 4 ? 8UL : sizeof(T) <= 32 ? 4UL : 1UL; }
    // 1TB on 64-bit; a 32-bit `usize` cannot hold it, and there the largest size is the limit
    static constexpr usize MAX_CAP = usize(cmp::min(u64{1} << 40, u64{~usize{0}}));

    T* m_ptr{nullptr};
    usize m_cap{0};
    IB_NO_UNIQUE_ADDRESS
    A m_a{};

public:
    explicit RawBuf(A alloc = {}) : m_a{alloc} {}

    ~RawBuf()
    {
        if (!m_ptr)
        {
            return;
        }

        const auto layout = Layout::array<T>(m_cap);
        m_a.deallocate(m_ptr, layout);
    }

    RawBuf(RawBuf&& other) : m_ptr{mem::take(other.m_ptr)}, m_cap{mem::take(other.m_cap)}, m_a{mem::move(other.m_a)} {}

    RawBuf& operator=(RawBuf&& other)
    {
        if (this != &other)
        {
            mem::swap(m_ptr, other.m_ptr);
            mem::swap(m_cap, other.m_cap);
            mem::swap(m_a, other.m_a);
        }
        return *this;
    }

    static auto with_capacity(usize capacity, A alloc = {}) -> RawBuf
    {
        auto res = RawBuf{alloc};
        res.reserve_exact(0, capacity);
        return res;
    }

    static auto with_capacity_zeroed(usize capacity, A alloc = {}) -> RawBuf
    {
        const auto ptr = alloc.allocate_zeroed(Layout::array<T>(capacity));

        auto res = RawBuf{alloc};
        res.set_ptr_and_cap(ptr, capacity);
        return res;
    }

public:
    auto ptr() const -> T* { return m_ptr; }

    auto cap() const -> usize { return m_cap; }

    auto operator[](usize idx) const -> const T& { return m_ptr[idx]; }

    auto operator[](usize idx) -> T& { return m_ptr[idx]; }

    auto allocator() IB_LIFETIMEBOUND -> A& { return m_a; }

public:
    void reserve(usize len, usize additional)
    {
        ib::assert_(additional <= MAX_CAP, "RawBuf::reserve: additional(={}) too large", additional);
        if (additional <= m_cap - len)
        {
            return;
        }

        const auto cap = cmp::max(min_cap(), 2 * m_cap);
        const auto new_cap = cmp::max(len + additional, cap);
        this->grow_unchecked(len, new_cap - len);
    }

    void reserve_exact(usize len, usize additional)
    {
        ib::assert_(additional <= MAX_CAP, "RawBuf::reserve_exact: additional(={}) too large", additional);
        if (additional <= m_cap - len)
        {
            return;
        }

        this->grow_unchecked(len, additional);
    }

    void shrink_to_fit(usize new_cap)
    {
        if (new_cap >= m_cap)
        {
            return;
        }

        this->shrink_unchecked(new_cap);
    }

private:
    void set_ptr_and_cap(void* ptr, usize cap)
    {
        m_ptr = ptr::cast<T>(ptr);
        m_cap = cap;
    }

    void shrink_unchecked(usize new_cap)
    {
        const auto old_layout = Layout::array<T>(m_cap);
        const auto new_layout = Layout::array<T>(new_cap);
        const auto new_ptr = m_a.shrink(m_ptr, old_layout, new_layout);
        this->set_ptr_and_cap(new_ptr, new_cap);
    }

    void grow_unchecked(usize len, usize additional)
    {
        const auto old_layout = Layout::array<T>(m_cap);
        const auto new_layout = Layout::array<T>(len + additional);
        const auto new_ptr = m_a.grow(m_ptr, old_layout, new_layout);
        this->set_ptr_and_cap(new_ptr, len + additional);
    }
};

}  // namespace ib::raw_buf

namespace ib
{
using raw_buf::RawBuf;
}  // namespace ib
