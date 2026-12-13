// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include <Windows.h>

#include "ib/core.hpp"

namespace ib::sys::windows
{

class Condvar;

class Mutex
{
    friend class Condvar;
    _RTL_SRWLOCK m_raw;

public:
    explicit Mutex();
    ~Mutex();

    Mutex(const Mutex&) = IB_DECL_DELETE("a Mutex is a native handle");
    Mutex& operator=(const Mutex&) = IB_DECL_DELETE("a Mutex is a native handle");

public:
    void lock();
    void unlock();
    auto try_lock() -> bool;
};

class Condvar
{
    _RTL_CONDITION_VARIABLE m_raw;

public:
    explicit Condvar();
    ~Condvar();

    Condvar(const Condvar&) = IB_DECL_DELETE("a Condvar is a native handle");
    Condvar& operator=(const Condvar&) = IB_DECL_DELETE("a Condvar is a native handle");

public:
    void notify_one();
    void notify_all();
    void wait(Mutex& mtx);
    auto wait_timeout(Mutex& mtx, time::Duration dur) -> bool;
};

}  // namespace ib::sys::windows
