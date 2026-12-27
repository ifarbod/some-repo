// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sys/posix/sync.hpp"

#include <errno.h>
#include <pthread.h>

#include "ib/macros.hpp"

namespace ib::sys::posix
{

class CondAttr
{
    friend class Condvar;
    pthread_condattr_t m_raw;

public:
#if OS(MACOS) || OS(IOS) || OS(TVOS)
    static constexpr auto CLOCK_ID = CLOCK_REALTIME;
#else
    static constexpr auto CLOCK_ID = CLOCK_MONOTONIC;
#endif

public:
    explicit CondAttr()
    {
        static_cast<void>(::pthread_condattr_init(&m_raw));

#if !(OS(MACOS) || OS(IOS) || OS(TVOS))
        static_cast<void>(::pthread_condattr_setclock(&m_raw, CLOCK_ID));
#endif
    }

    ~CondAttr() { static_cast<void>(::pthread_condattr_destroy(&m_raw)); }

    CondAttr(const CondAttr&) = IB_DECL_DELETE("a CondAttr is a native handle");
    CondAttr& operator=(const CondAttr&) = IB_DECL_DELETE("a CondAttr is a native handle");
};

Mutex::Mutex()
{
    static_cast<void>(::pthread_mutex_init(&m_raw, nullptr));
}

Mutex::~Mutex()
{
    static_cast<void>(::pthread_mutex_destroy(&m_raw));
}

void Mutex::lock()
{
    const auto err = ::pthread_mutex_lock(&m_raw);
    ib::assert_(err == 0, "sync::Mutex::lock: failed, err={}", err);
}

void Mutex::unlock()
{
    const auto err = ::pthread_mutex_unlock(&m_raw);
    ib::assert_(err == 0, "sync::Mutex::unlock: failed, err={}", err);
}

auto Mutex::try_lock() -> bool
{
    const auto err = ::pthread_mutex_trylock(&m_raw);
    ib::assert_(err == 0 || err == EBUSY, "sync::Mutex::try_lock: failed, err={}", err);
    return err == 0;
}

Condvar::Condvar()
{
    auto attr = CondAttr{};
    static_cast<void>(::pthread_cond_init(&m_raw, &attr.m_raw));
}

Condvar::~Condvar()
{
    static_cast<void>(::pthread_cond_destroy(&m_raw));
}

void Condvar::notify_one()
{
    const auto err = ::pthread_cond_signal(&m_raw);
    ib::assert_(err == 0, "sync::Condvar::notify_one: failed, err={}", err);
}

void Condvar::notify_all()
{
    const auto err = ::pthread_cond_broadcast(&m_raw);
    ib::assert_(err == 0, "sync::Condvar::notify_all: failed, err={}", err);
}

void Condvar::wait(Mutex& mtx)
{
    const auto err = ::pthread_cond_wait(&m_raw, &mtx.m_raw);
    ib::assert_(err == 0, "sync::Condvar::wait: failed, err={}", err);
}

auto Condvar::wait_timeout(Mutex& mtx, time::Duration dur) -> bool
{
    struct timespec sys_time{};
    if (::clock_gettime(CondAttr::CLOCK_ID, &sys_time) == -1)
    {
        ib::assert_(false, "sync::Condvar::wait_timeout: clock_gettime failed, err={}", errno);
    }

    sys_time.tv_sec += time_t(dur.as_secs());
    sys_time.tv_nsec += dur.subsec_nanos();
    if (sys_time.tv_nsec >= i64(time::NANOS_PER_SEC))
    {
        sys_time.tv_sec += 1;
        sys_time.tv_nsec -= i64(time::NANOS_PER_SEC);
    }

    const auto err = ::pthread_cond_timedwait(&m_raw, &mtx.m_raw, &sys_time);
    ib::assert_(err == 0 || err == ETIMEDOUT, "sync::Condvar::wait_timeout: failed, err={}", err);
    return err == 0;
}

}  // namespace ib::sys::posix
