// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::sync
{

class IB_CAPABILITY("mutex") IB_GSL_OWNER Mutex
{
    class Inn;
    Box<Inn> m_inn{};

public:
    explicit Mutex();
    ~Mutex();
    Mutex(Mutex&& other);
    Mutex& operator=(Mutex&&);

public:
    class Guard;
    IB_ACQUIRE() auto lock() const -> Guard;
    // Option<Guard> is not a bool return, so clang's try_acquire annotation cannot describe it
    IB_NO_THREAD_SAFETY_ANALYSIS auto try_lock() const -> Option<Guard>;
};

class IB_CAPABILITY("mutex") IB_REENTRANT_CAPABILITY IB_GSL_OWNER ReentrantLock
{
    class Inn;
    Box<Inn> m_inn{};

public:
    explicit ReentrantLock();
    ~ReentrantLock();
    ReentrantLock(ReentrantLock&&);
    ReentrantLock& operator=(ReentrantLock&&);

public:
    class Guard;
    IB_ACQUIRE() auto lock() const -> Guard;
    // Option<Guard> is not a bool return, so clang's try_acquire annotation cannot describe it
    IB_NO_THREAD_SAFETY_ANALYSIS auto try_lock() const -> Option<Guard>;
};

class IB_CAPABILITY("mutex") IB_SCOPED_CAPABILITY Mutex::Guard
{
    Inn* m_inn{nullptr};

public:
    Guard(Inn& mtx IB_LIFETIMEBOUND);
    Guard(Guard&&);
    IB_RELEASE() ~Guard();
    Guard& operator=(Guard&&) = IB_DECL_DELETE("a Guard unlocks on destruction");

public:
    auto inner() const -> Inn&;
};

class IB_CAPABILITY("mutex") IB_SCOPED_CAPABILITY ReentrantLock::Guard
{
    Inn* m_inn{nullptr};

public:
    Guard(Inn& inn IB_LIFETIMEBOUND);
    Guard(Guard&&);
    IB_RELEASE() ~Guard();
    Guard& operator=(Guard&&) = IB_DECL_DELETE("a Guard unlocks on destruction");
};

}  // namespace ib::sync
