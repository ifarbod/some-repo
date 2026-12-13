// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sys/windows/sync.hpp"
#include <Windows.h>

namespace ib::sys::windows
{

Mutex::Mutex()
{
    ::InitializeSRWLock(&m_raw);
}

Mutex::~Mutex() = default;

void Mutex::lock()
{
    ::AcquireSRWLockExclusive(&m_raw);
}

void Mutex::unlock()
{
    ::ReleaseSRWLockExclusive(&m_raw);
}

auto Mutex::try_lock() -> bool
{
    const auto ret = ::TryAcquireSRWLockExclusive(&m_raw);
    return bool(ret);
}

Condvar::Condvar()
{
    ::InitializeConditionVariable(&m_raw);
}

Condvar::~Condvar() = default;

void Condvar::notify_one()
{
    ::WakeConditionVariable(&m_raw);
}

void Condvar::notify_all()
{
    ::WakeAllConditionVariable(&m_raw);
}

void Condvar::wait(Mutex& mtx)
{
    static_cast<void>(::SleepConditionVariableSRW(&m_raw, &mtx.m_raw, INFINITE, 0));
}

auto Condvar::wait_timeout(Mutex& mtx, time::Duration dur) -> bool
{
    const auto ms_u64 = dur.as_millis();
    const auto ms_u32 = ms_u64 < INFINITE ? u32(ms_u64) : INFINITE;

    const auto ret = ::SleepConditionVariableSRW(&m_raw, &mtx.m_raw, ms_u32, 0);
    return bool(ret);
}

}  // namespace ib::sys::windows
