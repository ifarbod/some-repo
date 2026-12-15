// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"

// The harness measuring itself. docs/BENCHMARKING.md uses these to show that the harness is not the bottleneck
// of what it measures.

namespace ib::bench::suites
{

// the loop with nothing in it: what one iteration of the harness itself costs
static void empty(State& state)
{
    for (auto _ : state)
    {
    }
}
BENCHMARK(empty).name("bench/empty");

// the same through `keep_running`, the form that pays for a call into the state on every iteration
static void keep_running(State& state)
{
    while (state.keep_running())
    {
    }
}
BENCHMARK(keep_running).name("bench/keep_running");

}  // namespace ib::bench::suites
