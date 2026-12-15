// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"

// The harness measuring itself. docs/BENCHMARKING.md uses these to show that the harness is not the bottleneck
// of what it measures.

namespace ib::bench::suites
{

static void empty(State& state)
{
    static_cast<void>(state);
}
BENCHMARK(empty).name("bench/empty");

}  // namespace ib::bench::suites
