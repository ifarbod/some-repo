// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sync/mutex.hpp"

#include "ib/sync/atomic.hpp"
#include "ib/sys/sync.hpp"
#include "ib/thread.hpp"

namespace ib::sync
{

struct Tid
{
    Atomic<u32> m_0{0};

public:
    auto contains(u32 owner) const -> bool { return owner == m_0.load(Ordering::Relaxed); }

    void set(u32 owner) { return m_0.store(owner, Ordering::Relaxed); }
};

class Mutex::Inn : public sys::Mutex
{
public:
    using sys::Mutex::Mutex;
};

class IB_CAPABILITY("mutex") IB_REENTRANT_CAPABILITY ReentrantLock::Inn
{
    sys::Mutex m_mutex;
    Tid m_owner{0};
    u32 m_lock_count{0};

public:
    IB_ACQUIRE() void lock()
    {
        const auto current_id = thread::current_id();
        if (m_owner.contains(current_id))
        {
            m_lock_count += 1;
        }
        else
        {
            m_mutex.lock();
            m_owner.set(current_id);
            m_lock_count = 1;
        }
    }

    // the native mutex is held only by the outer lock level, which the capability model tracks on `this`
    IB_TRY_ACQUIRE(true) IB_NO_THREAD_SAFETY_ANALYSIS bool try_lock()
    {
        if (const auto current_id = thread::current_id(); m_owner.contains(current_id))
        {
            m_lock_count += 1;
        }
        else if (m_mutex.try_lock())
        {
            m_owner.set(current_id);
            m_lock_count = 1;
        }
        else
        {
            return false;
        }
        return true;
    }

    IB_RELEASE() void unlock()
    {
        m_lock_count -= 1;
        if (m_lock_count == 0)
        {
            m_owner.set(0);
            m_mutex.unlock();
        }
    }
};

Mutex::Mutex() : m_inn{Box<Inn>::new_()} {}
Mutex::~Mutex() = default;

Mutex::Mutex(Mutex&& other) = default;
Mutex& Mutex::operator=(Mutex&& other) = default;

auto Mutex::lock() const -> Guard
{
    auto inn = ptr::cast_mut(&*m_inn);
    inn->lock();
    return Guard{*inn};
}

auto Mutex::try_lock() const -> Option<Guard>
{
    auto inn = ptr::cast_mut(&*m_inn);
    if (!inn->try_lock())
    {
        return None{};
    }
    return Guard{*inn};
}

Mutex::Guard::Guard(Inn& mtx) : m_inn{&mtx} {}

Mutex::Guard::Guard(Guard&& other) : m_inn{mem::take(other.m_inn)} {}

Mutex::Guard::~Guard()
{
    if (m_inn == nullptr)
    {
        return;
    }
    m_inn->unlock();
}

auto Mutex::Guard::inner() const -> Inn&
{
    return *m_inn;
}

ReentrantLock::ReentrantLock() : m_inn{Box<Inn>::new_()} {}

ReentrantLock::~ReentrantLock() = default;

ReentrantLock::ReentrantLock(ReentrantLock&& other) = default;
ReentrantLock& ReentrantLock::operator=(ReentrantLock&& other) = default;

auto ReentrantLock::lock() const -> Guard
{
    auto inn = ptr::cast_mut(&*m_inn);
    inn->lock();
    return Guard{*inn};
}

auto ReentrantLock::try_lock() const -> Option<Guard>
{
    auto inn = ptr::cast_mut(&*m_inn);
    if (const auto ret = inn->try_lock(); !ret)
    {
        return None{};
    }
    return Guard{*inn};
}

ReentrantLock::Guard::Guard(Inn& inn) : m_inn{&inn} {}

ReentrantLock::Guard::Guard(Guard&& other) : m_inn{mem::take(other.m_inn)} {}

ReentrantLock::Guard::~Guard()
{
    if (m_inn == nullptr)
    {
        return;
    }

    m_inn->unlock();
}

}  // namespace ib::sync
