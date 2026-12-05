// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/sync/mutex.hpp"
#include "ib/time.hpp"
#include "ib/alloc.hpp"

namespace ib::sync
{

class Condvar
{
    class Inn;
    Box<Inn> m_inn{};

public:
    explicit Condvar();
    ~Condvar();

    Condvar(Condvar&&);
    Condvar& operator=(Condvar&&);

    void notify_one();
    void notify_all();

    void wait(Mutex::Guard& lock);
    auto wait_timeout(Mutex::Guard& lock, time::Duration dur) -> bool;

    void wait_while(Mutex::Guard& lock, auto&& cond)
    {
        while (auto x = cond())
        {
            this->wait(lock);
        }
    }
};

}  // namespace ib::sync
