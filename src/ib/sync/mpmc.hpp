// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/sync/ringbuf.hpp"
#include "ib/thread/thread.hpp"

namespace ib::sync::mpmc
{

template <typename T>
class IB_GSL_OWNER Channel
{
    RingBuf<T> m_ringbuf{};
    Atomic<bool> m_closed{true};

public:
    Channel() {}

    ~Channel() { this->close(); }

    Channel(Channel&&) = default;
    Channel& operator=(Channel&&) = default;

    static auto with_capacity(usize capacity) -> Channel
    {
        if (capacity == 0)
        {
            return {};
        }

        auto res = Channel{};
        res.m_ringbuf = RingBuf<T>::with_capacity(capacity);
        res.m_closed.store(false);
        return res;
    }

public:
    void close() { m_closed.exchange(true, Ordering::AcqRel); }

    auto is_closed() const -> bool { return m_closed.load(Ordering::Acquire); }

    auto send(T val) -> Option<T>
    {
        while (true)
        {
            if (this->is_closed())
            {
                break;
            }
            if (m_ringbuf.try_push(val))
            {
                return {};
            }
            thread::yield_now();
        }
        return mem::move(val);
    }

    auto recv() -> Option<T>
    {
        while (true)
        {
            if (auto opt = m_ringbuf.pop())
            {
                return opt;
            }
            if (this->is_closed())
            {
                break;
            }
            thread::yield_now();
        }
        return {};
    }

    auto try_send(T val) -> Option<T>
    {
        if (!this->is_closed())
        {
            if (m_ringbuf.try_push(val))
            {
                return {};
            }
        }
        return mem::move(val);
    }

    auto try_recv() -> Option<T> { return m_ringbuf.pop(); }
};

template <typename T>
struct IB_GSL_POINTER Sender
{
    Channel<T>& m_chan;

public:
    explicit Sender(Channel<T>& chan IB_LIFETIMEBOUND) : m_chan{chan} {}

public:
    auto send(T val) -> Option<T> { return m_chan.send(mem::move(val)); }
};

template <typename T>
struct IB_GSL_POINTER Receiver
{
    Channel<T>& m_chan;

public:
    explicit Receiver(Channel<T>& chan IB_LIFETIMEBOUND) : m_chan{chan} {}

public:
    auto recv() -> Option<T> { return m_chan.recv(); }

    auto try_recv() -> Option<T> { return m_chan.try_recv(); }
};

}  // namespace ib::sync::mpmc
