// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// The entry point of `ib-bench-upstream`: the benchmark suites of `ib`, measured by upstream Google Benchmark.
// See shim/ib/bench.hpp for how the suites get there.

#include <benchmark/benchmark.h>

int main(int argc, char** argv)
{
    // BENCHMARK_MAIN of upstream would do the same, after starting the program again with the randomization of
    // its address space switched off where the system can do that. `ib-bench` does no such thing, and the two
    // programs are to run under the same conditions.
    benchmark::Initialize(&argc, argv);
    if (benchmark::ReportUnrecognizedArguments(argc, argv))
    {
        return 1;
    }
    benchmark::RunSpecifiedBenchmarks();
    benchmark::Shutdown();
    return 0;
}
