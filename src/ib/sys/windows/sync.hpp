// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

#ifndef _WINDOWS_
struct _RTL_SRWLOCK
{
    void* Ptr;
};

struct _RTL_CONDITION_VARIABLE
{
    void* Ptr;
};
#endif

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

    Mutex(const Mutex&) = delete;
    Mutex& operator=(const Mutex&) = delete;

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

    Condvar(const Condvar&) = delete;
    Condvar& operator=(const Condvar&) = delete;

public:
    void notify_one();
    void notify_all();
    void wait(Mutex& mtx);
    auto wait_timeout(Mutex& mtx, time::Duration dur) -> bool;
};

}  // namespace ib::sys::windows
