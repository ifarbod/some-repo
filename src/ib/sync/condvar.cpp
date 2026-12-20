// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sync/condvar.hpp"

#include "ib/sys/sync.hpp"

namespace ib::sync
{

class Mutex::Inn : public sys::Mutex
{
};

class Condvar::Inn : public sys::Condvar
{
public:
    using sys::Condvar::Condvar;
};

Condvar::Condvar() : m_inn{Box<Inn>::new_()} {}
Condvar::~Condvar() = default;

Condvar::Condvar(Condvar&&) = default;
Condvar& Condvar::operator=(Condvar&&) = default;

void Condvar::notify_one()
{
    m_inn->notify_one();
}

void Condvar::notify_all()
{
    m_inn->notify_all();
}

// the analysis tracks the public Mutex capability, while the native wait takes the Mutex::Inn sys capability
IB_NO_THREAD_SAFETY_ANALYSIS void Condvar::wait(const Mutex::Guard& guard)
{
    auto& lock = guard.inner();
    m_inn->wait(lock);
}

IB_NO_THREAD_SAFETY_ANALYSIS auto Condvar::wait_timeout(const Mutex::Guard& guard, time::Duration dur) -> bool
{
    auto& lock = guard.inner();
    return m_inn->wait_timeout(lock, dur);
}

}  // namespace ib::sync
