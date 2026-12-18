// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

// Helpers for tests of code that uses ib::bench. They make a run deterministic: with a clock that only moves
// when the test says so, the iteration counts the runner settles on and every number in a report are exact.

#include "ib/bench/timer.hpp"
#include "ib/sync/atomic.hpp"

namespace ib::bench::testing
{

// A clock that stands still until it is advanced. A benchmark body under test calls `advance` once per
// iteration to "take" a known amount of time.
struct FakeClock
{
    f64 real = 1000.0;
    f64 thread_cpu = 100.0;
    f64 process_cpu = 500.0;

public:
    // the clock to hand to the code under test, it reads this object
    auto clock() -> Clock
    {
        return Clock{
            .real = [](void* self) { return static_cast<FakeClock*>(self)->real; },
            .thread_cpu = [](void* self) { return static_cast<FakeClock*>(self)->thread_cpu; },
            .process_cpu = [](void* self) { return static_cast<FakeClock*>(self)->process_cpu; },
            .ctx = this,
        };
    }

    // moves the wall clock by `real_secs` and both CPU clocks by `cpu_secs`
    void advance(f64 real_secs, f64 cpu_secs)
    {
        real += real_secs;
        thread_cpu += cpu_secs;
        process_cpu += cpu_secs;
    }

    // moves every clock by `secs`
    void advance(f64 secs) { this->advance(secs, secs); }
};

// A clock for benchmarks that run on several threads. Every thread has a wall clock and a CPU clock of its
// own, and each stands still until that thread advances it. The threads of a run take their time side by side:
// none sees the time another one took, as on a machine with a core for each, and what a thread measures does
// not depend on how the threads were scheduled.
//
// The clocks belong to the threads, not to an object: every `FakeThreadClock` shows the same ones. The CPU time
// of the process is the sum over all threads. It does depend on the scheduling, since a thread reads it while
// the others are still at work.
struct FakeThreadClock
{
    // the clock to hand to the code under test
    static auto clock() -> Clock
    {
        return Clock{
            .real = [](void*) { return times().real; },
            .thread_cpu = [](void*) { return times().cpu; },
            .process_cpu = [](void*) { return f64(process_ticks().load()) / TICKS_PER_SECOND; },
            .ctx = nullptr,
        };
    }

    // Moves the clocks of the calling thread: its wall clock by `real_secs` and its CPU clock by `cpu_secs`.
    static void advance(f64 real_secs, f64 cpu_secs)
    {
        auto& t = times();
        t.real += real_secs;
        t.cpu += cpu_secs;
        process_ticks().fetch_add(u64(cpu_secs * TICKS_PER_SECOND));
    }

    static void advance(f64 secs) { FakeThreadClock::advance(secs, secs); }

private:
    struct Times
    {
        f64 real = 1000.0;
        f64 cpu = 100.0;
    };

    static auto times() -> Times&
    {
        static thread_local auto times = Times{};
        return times;
    }

    // The CPU time of the process is added to by every thread, so it is a count of ticks that can be added to
    // atomically. A tick is 2^-40 s, which holds the binary fractions of a second that the tests deal in.
    static constexpr f64 TICKS_PER_SECOND = 1099511627776.0;

    static auto process_ticks() -> sync::Atomic<u64>&
    {
        static auto ticks = sync::Atomic<u64>{};
        return ticks;
    }
};

}  // namespace ib::bench::testing
