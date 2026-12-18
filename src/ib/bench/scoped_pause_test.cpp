// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/scoped_pause_test.cc to the ib standard library (no STL). The
// benchmark "sleeps" on a clock that only it moves, so the reported time is not merely much less than the
// sleep, as upstream has to put it, but none at all. Upstream's benchmark reports its own time, which would be
// zero whether or not the pause worked; a second benchmark here is timed by the runner. See
// docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// 10 ms, give or take: the nearest time that a sum of them stays exact with
static constexpr f64 PAUSED_SLEEP = 10.0 / 1024.0;

// BM_ScopedPause sleeps for 10ms in a ScopedPauseTiming block. The reported time should be much less than 10ms.
static void bm_scoped_pause(State& state)
{
    for (auto _ : state)
    {
        const auto pause = ScopedPauseTiming{state};
        golden::spend(PAUSED_SLEEP, PAUSED_SLEEP);
        state.set_iteration_time(0.0);
    }
}

// the same, timed by the runner, with something to time after the pause
static void bm_scoped_pause_timed(State& state)
{
    for (auto _ : state)
    {
        {
            const auto pause = ScopedPauseTiming{state};
            golden::spend(PAUSED_SLEEP, PAUSED_SLEEP);
        }
        golden::spend_iteration();
    }
}

IB_TEST(scoped_pause_time_is_not_measured)
{
    auto suite = golden::Suite{};
    suite.reg.add("BM_ScopedPause", bm_scoped_pause).use_manual_time().iterations(1);
    suite.reg.add("BM_ScopedPauseTimed", bm_scoped_pause_timed);

    const Str names[] = {
        "BM_ScopedPause/iterations:1/manual_time",
        "BM_ScopedPauseTimed",
    };
    suite.expect_upstream_names(names);

    suite.run();
    ib::assert_eq(suite.runs.len(), 2U);

    // Check that the real time is much less than the 10ms sleep time: upstream allows for up to 1ms of timing
    // noise and overhead, in nanoseconds.
    const auto& manual = suite.find("BM_ScopedPause/iterations:1/manual_time");
    ib::assert_lt(manual.get_adjusted_real_time(), 1e6);
    ib::assert_eq(manual.get_adjusted_real_time(), 0.0);
    ib::assert_eq(manual.get_adjusted_cpu_time(), 0.0);

    // an iteration of the other one takes what it spends outside of the pause, and nothing of the ten times
    // as much that it spends inside
    const auto& timed = suite.find("BM_ScopedPauseTimed");
    ib::assert_eq(timed.iterations, IterationCount{717});
    ib::assert_eq(timed.get_adjusted_real_time(), golden::ITERATION_TIME * 1e9);
    ib::assert_eq(timed.get_adjusted_cpu_time(), golden::ITERATION_TIME * 1e9);
}

}  // namespace ib::bench::test
