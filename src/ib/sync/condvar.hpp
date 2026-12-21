// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"
#include "ib/sync/mutex.hpp"
#include "ib/time.hpp"

namespace ib::sync
{

class IB_GSL_OWNER Condvar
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

    IB_REQUIRES(lock) void wait(const Mutex::Guard& lock);
    IB_REQUIRES(lock) auto wait_timeout(const Mutex::Guard& lock, time::Duration dur) -> bool;

    IB_REQUIRES(lock) void wait_while(Mutex::Guard& lock, auto&& cond)
    {
        while (auto x = cond())
        {
            this->wait(lock);
        }
    }
};

}  // namespace ib::sync
