// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc/raw_buf.hpp"

namespace ib::collections::queue
{

template <typename T>
struct IB_GSL_POINTER Iter : iter::Iterator<T&>
{
    slice::Iter<T> m_iter1;
    slice::Iter<T> m_iter2;

public:
    auto len() const -> usize { return m_iter1.len() + m_iter2.len(); }

    auto next() -> Option<T&>
    {
        if (auto t = m_iter1.next())
        {
            return t;
        }
        return m_iter2.next();
    }

    auto next_back() IB_LIFETIMEBOUND -> Option<T&>
    {
        if (auto t = m_iter1.next_back())
        {
            return t;
        }
        return m_iter2.next_back();
    }
};

template <typename T, typename A = alloc::Global>
class IB_GSL_OWNER [[nodiscard("if unused, the Queue is dropped immediately")]] Queue
{
    using Buf = raw_buf::RawBuf<T, A>;
    usize m_pos{0};
    usize m_len{0};
    Buf m_buf{};

public:
    Queue() = default;

    ~Queue() { this->clear(); }

    Queue(Queue&& other) : m_pos{mem::take(other.m_pos)}, m_len{mem::take(other.m_len)}, m_buf{mem::move(other.m_buf)}
    {
    }

    Queue& operator=(Queue&& other)
    {
        if (this == &other)
        {
            return *this;
        }
        mem::swap(m_pos, other.m_pos);
        mem::swap(m_len, other.m_len);
        mem::swap(m_buf, other.m_buf);
        return *this;
    }

    static auto with_capacity(usize capacity, A alloc = {}) -> Queue
    {
        auto res = Queue{};
        res.m_buf = Buf::with_capacity(capacity, mem::move(alloc));
        return res;
    }

    auto capacity() const -> usize { return m_buf.cap(); }

    auto len() const -> usize { return m_len; }

    auto is_empty() const -> bool { return m_len == 0; }

    auto is_full() const -> bool { return m_len == m_buf.cap(); }

    auto is_contiguous() const -> bool { return m_pos + m_len <= m_buf.cap(); }

public:
    auto top() const -> Option<const T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_buf[m_pos];
    }

    auto top_mut() IB_LIFETIMEBOUND -> Option<T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_buf[m_pos];
    }

    void push(T value)
    {
        if (m_len == m_buf.cap())
        {
            this->reserve(1);
        }

        const auto new_tail = this->to_physical_idx(m_len);
        ptr::write(&m_buf[new_tail], mem::move(value));
        m_len += 1;
    }

    auto pop() -> Option<T>
    {
        if (m_len == 0)
        {
            return {};
        }

        const auto old_head = m_pos;
        m_pos = this->to_physical_idx(1);
        m_len -= 1;
        return ptr::read(&m_buf[old_head]);
    }

    void clear()
    {
        if (m_len == 0)
        {
            return;
        }
        auto s1_s2 = this->as_mut_slices();
        auto s1 = s1_s2.template get<0>();
        auto s2 = s1_s2.template get<1>();
        ptr::drop_in_place(s1.m_ptr, s1.m_len);
        ptr::drop_in_place(s2.m_ptr, s2.m_len);
        m_len = 0;
        m_pos = 0;
    }

    void reserve(usize additional)
    {
        const auto new_cap = m_len + additional;
        const auto old_cap = m_buf.cap();
        if (new_cap <= old_cap)
        {
            return;
        }

        m_buf.reserve(m_len, additional);
        this->handle_capacity_increase(old_cap);
    }

    void reserve_exact(usize additional)
    {
        const auto new_cap = m_len + additional;
        const auto old_cap = m_buf.cap();
        if (new_cap <= old_cap)
        {
            return;
        }

        m_buf.reserve_exact(m_len, additional);
        this->handle_capacity_increase(old_cap);
    }

public:
    auto as_slices() const -> Tuple<Slice<const T>, Slice<const T>>
    {
        const auto* p = m_buf.ptr();
        if (m_pos + m_len <= m_buf.cap())
        {
            return {Slice{p + m_pos, m_len}, {}};
        }
        else
        {
            const auto n = m_buf.cap() - m_pos;
            return {Slice{p + m_pos, n}, Slice{p, m_len - n}};
        }
    }

    auto as_mut_slices() -> Tuple<Slice<T>, Slice<T>>
    {
        const auto p = m_buf.ptr();
        if (m_pos + m_len <= m_buf.cap())
        {
            return {Slice{p + m_pos, m_len}, {}};
        }
        else
        {
            const auto n = m_buf.cap() - m_pos;
            return {Slice{p + m_pos, n}, Slice{p, m_len - n}};
        }
    }

    using Iter = queue::Iter<const T>;
    auto iter() const -> Iter
    {
        const auto s1_s2 = this->as_slices();
        const auto s1 = s1_s2.template get<0>();
        const auto s2 = s1_s2.template get<1>();
        return Iter{{}, s1.iter(), s2.iter()};
    }

    using IterMut = queue::Iter<T>;
    auto iter_mut() -> IterMut
    {
        const auto [s1, s2] = this->as_mut_slices();
        return IterMut{{}, s1.iter_mut(), s2.iter_mut()};
    }

public:
    // trait: fmt::Display
    void fmt(auto& f) const { f.debug_list().entries(this->iter()).finish(); }

private:
    auto to_physical_idx(usize idx) const -> usize
    {
        const auto cap = m_buf.cap();
        const auto pos = idx + m_pos;
        return pos < cap ? pos : pos - cap;
    }

    void handle_capacity_increase(usize old_cap)
    {
        if (m_len == 0)
        {
            return;
        }

        if (m_pos <= old_cap - m_len)
        {
            return;
        }

        const auto ptr = m_buf.ptr();
        const auto new_cap = m_buf.cap();
        const auto head_len = old_cap - m_pos;
        const auto tail_len = m_len - head_len;
        if (head_len > tail_len && old_cap + tail_len <= new_cap)
        {
            ptr::copy(ptr, ptr + old_cap, tail_len);
        }
        else
        {
            const auto new_head = new_cap - head_len;
            ptr::copy(ptr + m_pos, ptr + new_head, head_len);
            m_pos = new_head;
        }
    }
};

}  // namespace ib::collections::queue

namespace ib::collections
{
using queue::Queue;
}  // namespace ib::collections
