// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::sync
{

class Mutex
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
    auto lock() const -> Guard;
    auto try_lock() const -> Option<Guard>;
};

class ReentrantLock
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
    auto lock() const -> Guard;
    auto try_lock() const -> Option<Guard>;
};

class Mutex::Guard
{
    Inn* m_inn{nullptr};

public:
    Guard(Inn& mtx);
    Guard(Guard&&);
    ~Guard();
    Guard& operator=(Guard&&) = IB_DECL_DELETE("a Guard unlocks on destruction");

public:
    auto inner() const -> Inn&;
};

class ReentrantLock::Guard
{
    Inn* m_inn{nullptr};

public:
    Guard(Inn& inn);
    Guard(Guard&&);
    ~Guard();
    Guard& operator=(Guard&&) = IB_DECL_DELETE("a Guard unlocks on destruction");
};

}  // namespace ib::sync
