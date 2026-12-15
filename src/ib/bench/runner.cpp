// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/mutex.h and src/thread_manager.h to the ib standard library
// (no STL). See docs/THIRD_PARTY.md.

#include "ib/bench/runner.hpp"

namespace ib::bench
{

// MARK: Barrier

Barrier::Barrier(i32 num_threads) : m_running_threads{num_threads} {}

auto Barrier::wait() -> bool
{
    auto guard = m_lock.lock();
    const auto last_thread = this->create_barrier(guard);
    if (last_thread)
    {
        m_phase_condition.notify_all();
    }
    return last_thread;
}

void Barrier::remove_thread()
{
    const auto guard = m_lock.lock();
    m_running_threads -= 1;
    if (m_entered != 0)
    {
        m_phase_condition.notify_all();
    }
}

// Enters the barrier and waits until every other thread has entered it too. Returns true in the last thread to
// enter.
auto Barrier::create_barrier(sync::Mutex::Guard& guard) -> bool
{
    ib::assert_(m_entered < m_running_threads, "Barrier: more threads entered({}) than are running({})", m_entered,
        m_running_threads);
    m_entered += 1;

    if (m_entered < m_running_threads)
    {
        // wait for the other threads to enter
        const auto phase_number_cp = m_phase_number;
        m_phase_condition.wait_while(
            guard, [&] { return !(m_phase_number > phase_number_cp || m_entered == m_running_threads); });

        if (m_phase_number > phase_number_cp)
        {
            return false;
        }
        // else a thread has left in error, and this one turned out to be the last
    }

    // the last thread has reached the barrier
    m_phase_number += 1;
    m_entered = 0;
    return true;
}

// MARK: ThreadManager

ThreadManager::ThreadManager(i32 num_threads) : m_start_stop_barrier{num_threads} {}

}  // namespace ib::bench
