// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include <pthread.h>

#include "ib/core.hpp"

namespace ib::sys::posix
{

class Condvar;

class IB_CAPABILITY("mutex") Mutex
{
    friend class Condvar;
    pthread_mutex_t m_raw;

public:
    explicit Mutex();
    ~Mutex();

    Mutex(const Mutex&) = IB_DECL_DELETE("a Mutex is a native handle");
    Mutex& operator=(const Mutex&) = IB_DECL_DELETE("a Mutex is a native handle");

public:
    IB_ACQUIRE() void lock();
    IB_RELEASE() void unlock();
    IB_TRY_ACQUIRE(true) auto try_lock() -> bool;
};

class Condvar
{
    pthread_cond_t m_raw;

public:
    explicit Condvar();
    ~Condvar();

    Condvar(const Condvar&) = IB_DECL_DELETE("a Condvar is a native handle");
    Condvar& operator=(const Condvar&) = IB_DECL_DELETE("a Condvar is a native handle");

public:
    void notify_one();
    void notify_all();
    IB_REQUIRES(mtx) void wait(Mutex& mtx);
    IB_REQUIRES(mtx) auto wait_timeout(Mutex& mtx, time::Duration dur) -> bool;
};

}  // namespace ib::sys::posix
