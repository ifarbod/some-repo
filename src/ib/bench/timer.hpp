// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/timers.h and src/thread_timer.h to the ib standard library
// (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"

namespace ib::bench
{

// The wall clock, in seconds since an arbitrary origin. Monotonic: only differences mean anything.
auto real_time_now() -> f64;

// The CPU time the calling thread has used, in seconds.
auto thread_cpu_usage() -> f64;

// The CPU time the process has used, in seconds.
auto process_cpu_usage() -> f64;

// The clocks a benchmark is timed with. `system` reads the real ones. A test passes its own, so that what the
// runner decides from the elapsed time does not depend on the machine.
struct Clock
{
    using Fun = f64 (* IB_NONNULL)(void* IB_NULLABLE ctx);

    Fun real;
    Fun thread_cpu;
    Fun process_cpu;
    void* IB_NULLABLE ctx = nullptr;

public:
    static auto system() -> Clock;

    auto real_now() const -> f64 { return real(ctx); }

    auto thread_cpu_now() const -> f64 { return thread_cpu(ctx); }

    auto process_cpu_now() const -> f64 { return process_cpu(ctx); }
};

// Accumulates the time one thread spends in the measured part of a benchmark. The clocks are read when the
// timer starts and stops, never per iteration.
class ThreadTimer
{
    Clock m_clock;

    // whether the CPU time of the whole process is measured, rather than of the thread
    bool m_measure_process_cpu_time;

    bool m_running = false;
    f64 m_start_real_time = 0.0;  // while running
    f64 m_start_cpu_time = 0.0;   // while running

    // the time accumulated so far, without the current slice while running
    f64 m_real_time_used = 0.0;
    f64 m_cpu_time_used = 0.0;

    // the time the benchmark reported itself, with `State::set_iteration_time`
    f64 m_manual_time_used = 0.0;

public:
    ThreadTimer(const Clock& clock, bool measure_process_cpu_time);

public:
    void start_timer();
    void stop_timer();
    void set_iteration_time(f64 seconds);

    auto running() const -> bool;

    // the three below require a stopped timer
    auto real_time_used() const -> f64;
    auto cpu_time_used() const -> f64;
    auto manual_time_used() const -> f64;

private:
    auto read_cpu_timer_of_choice() const -> f64;
};

}  // namespace ib::bench
