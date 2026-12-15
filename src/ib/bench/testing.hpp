// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

// Helpers for tests of code that uses ib::bench. They make a run deterministic: with a clock that only moves
// when the test says so, the iteration counts the runner settles on and every number in a report are exact.

#include "ib/bench/timer.hpp"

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

}  // namespace ib::bench::testing
