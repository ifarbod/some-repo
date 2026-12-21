// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc/raw_buf.hpp"
#include "ib/sync/atomic.hpp"

namespace ib::sync::ringbuf
{

struct AtomicIdx
{
    Atomic<usize> m_val{0};

public:
    auto value() const -> usize { return m_val.load(Ordering::Acquire); }

    auto test_inc(usize val) -> bool
    {
        return m_val.compare_exchange(val, val + 1, Ordering::AcqRel, Ordering::Acquire);
    }
};

template <typename T>
class Cell
{
    Atomic<usize> m_seq{0};
    union
    {
        T m_val;
    };

private:
    Cell() = IB_DECL_DELETE("a Cell is placement-constructed storage");
    ~Cell() = IB_DECL_DELETE("the ring buffer destroys cells explicitly");
    Cell(const Cell&) = IB_DECL_DELETE("a Cell is placement-constructed storage");
    Cell& operator=(const Cell&) = IB_DECL_DELETE("a Cell is placement-constructed storage");

public:
    auto seq() const -> usize { return m_seq.load(Ordering::Acquire); }

    void init(usize idx) { m_seq.store(idx, Ordering::Relaxed); }

    void set(usize idx, T val)
    {
        ptr::write(&m_val, mem::move(val));
        m_seq.store(idx, Ordering::Release);
    }

    auto take(usize idx) -> T
    {
        const auto val = ptr::read(&m_val);
        m_seq.store(idx, Ordering::Release);
        return val;
    }
};

template <typename T>
class IB_GSL_OWNER RingBuf
{
    using Idx = AtomicIdx;
    using Buf = raw_buf::RawBuf<Cell<T>>;
    Idx m_head{};
    Idx m_tail{};
    Buf m_buf{};

public:
    RingBuf() {}

    ~RingBuf() { this->clear(); }

    RingBuf(RingBuf&& other) = default;
    RingBuf& operator=(RingBuf&& other) = default;

    static auto with_capacity(usize capacity) -> RingBuf
    {
        auto res = RingBuf{};
        res.m_buf = Buf::with_capacity(capacity);

        // init
        for (auto i = 0U; i < capacity; ++i)
        {
            res.m_buf[i].init(i);
        }
        return res;
    }

public:
    auto capacity() const -> usize { return m_buf.cap(); }

    auto len() const -> usize { return m_head.value() - m_tail.value(); }

    auto is_empty() const -> bool { return this->len() == 0; }

    auto is_full() const -> bool { return this->len() == m_buf.cap(); }

public:
    auto push(T val) -> Option<T>
    {
        if (this->try_push(val))
        {
            return {};
        }
        return Option<T>{mem::move(val)};
    }

    auto try_push(T& val) -> bool
    {
        if (m_buf.cap() == 0)
        {
            return false;
        }

        while (true)
        {
            const auto head = m_head.value();
            auto& cell = m_buf[head % m_buf.cap()];

            if (auto seq = cell.seq(); seq != head)
            {
                if (seq < head)
                {
                    break;
                }
                if (seq > head)
                {
                    continue;
                }
            }

            if (m_head.test_inc(head))
            {
                const auto new_seq = head + 1;
                cell.set(new_seq, mem::move(val));
                return true;
            }
        }
        return false;
    }

    auto pop() -> Option<T>
    {
        if (m_buf.cap() == 0)
        {
            return Option<T>{};
        }

        while (true)
        {
            const auto tail = m_tail.value();
            auto& cell = m_buf[tail % m_buf.cap()];

            if (auto seq = cell.seq(); seq != tail + 1)
            {
                if (seq < tail + 1)
                {
                    break;
                }
                if (seq > tail + 1)
                {
                    continue;
                }
            }

            if (m_tail.test_inc(tail))
            {
                const auto new_seq = tail + m_buf.cap();
                return Option<T>{cell.take(new_seq)};
            }
        }
        return Option<T>{};
    }

    void clear()
    {
        while (true)
        {
            if (!this->pop())
            {
                break;
            }
        }
    }
};

}  // namespace ib::sync::ringbuf

namespace ib::sync
{
using ringbuf::RingBuf;
}  // namespace ib::sync
