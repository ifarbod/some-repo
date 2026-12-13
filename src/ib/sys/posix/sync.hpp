// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include <pthread.h>

#include "ib/core.hpp"

namespace ib::sys::posix
{

class Condvar;

class Mutex
{
    friend class Condvar;
    pthread_mutex_t m_raw;

public:
    explicit Mutex();
    ~Mutex();

    Mutex(const Mutex&) = delete;
    Mutex& operator=(const Mutex&) = delete;

public:
    void lock();
    void unlock();
    auto try_lock() -> bool;
};

class Condvar
{
    pthread_cond_t m_raw;

public:
    explicit Condvar();
    ~Condvar();

    Condvar(const Condvar&) = delete;
    Condvar& operator=(const Condvar&) = delete;

public:
    void notify_one();
    void notify_all();
    void wait(Mutex& mtx);
    auto wait_timeout(Mutex& mtx, time::Duration dur) -> bool;
};

}  // namespace ib::sys::posix
