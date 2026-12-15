// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/mutex.h and src/thread_manager.h to the ib standard library
// (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/bench/registry.hpp"
#include "ib/bench/state.hpp"
#include "ib/bench/timer.hpp"
#include "ib/sync/condvar.hpp"
#include "ib/sync/mutex.hpp"

namespace ib::bench
{

// The point where the threads of a run meet: `wait` returns once every thread of the run has called it. The
// threads meet twice, before they start their timers and after they stopped them, so that all of them measure
// while all of them work.
class Barrier
{
    sync::Mutex m_lock;
    sync::Condvar m_phase_condition;
    i32 m_running_threads;

    i32 m_phase_number = 0;

    // how many threads have entered the barrier in this phase
    i32 m_entered = 0;

public:
    explicit Barrier(i32 num_threads);

    Barrier(const Barrier&) = IB_DECL_DELETE("the threads of a run share one Barrier");
    Barrier& operator=(const Barrier&) = IB_DECL_DELETE("the threads of a run share one Barrier");

public:
    // Called by each thread. Returns true in the last thread to arrive, false in the others.
    auto wait() -> bool;

    // Called by a thread that leaves the run for good, so that the others stop waiting for it.
    void remove_thread();

private:
    auto create_barrier(sync::Mutex::Guard& guard) -> bool;
};

// What the threads of one run share: the barrier they start and stop at, and the results they add up.
class ThreadManager
{
public:
    struct Result
    {
        IterationCount iterations = 0;
        f64 real_time_used = 0.0;
        f64 cpu_time_used = 0.0;
        f64 manual_time_used = 0.0;
        i64 complexity_n = 0;
        String report_label;
        String skip_message;
        Skipped skipped = Skipped::No;
        UserCounters counters;
    };

private:
    sync::Mutex m_benchmark_mutex;
    Barrier m_start_stop_barrier;

public:
    // only read and written with `benchmark_mutex` held
    Result results;

public:
    explicit ThreadManager(i32 num_threads);

    auto benchmark_mutex() const -> const sync::Mutex& { return m_benchmark_mutex; }

    auto start_stop_barrier() -> bool { return m_start_stop_barrier.wait(); }

    void notify_thread_complete() { m_start_stop_barrier.remove_thread(); }
};

}  // namespace ib::bench
