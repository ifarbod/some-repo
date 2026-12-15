// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// The entry point of `ib-bench-upstream`: the benchmark suites of `ib`, measured by upstream Google Benchmark.
// See shim/ib/bench.hpp for how the suites get there.

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "ib/bench.hpp"

// `ib-bench` has one flag that upstream does not have, `--benchmark_stack_offset=<bytes>`. It is taken off the
// command line here, before upstream reads it, and its value goes to the stand-in for ib/bench.hpp, which moves
// the frames of the benchmark functions by it. Returns false for a value that `ib-bench` turns down too.
static bool take_stack_offset(int& argc, char** argv)
{
    static constexpr char FLAG[] = "--benchmark_stack_offset=";
    static constexpr unsigned long MAX_STACK_OFFSET = 4096;

    auto ok = true;
    auto kept = 1;
    for (auto i = 1; i < argc; ++i)
    {
        if (std::strncmp(argv[i], FLAG, sizeof(FLAG) - 1) != 0)
        {
            argv[kept++] = argv[i];
            continue;
        }

        const char* text = argv[i] + sizeof(FLAG) - 1;
        char* end = nullptr;
        const auto value = std::strtoul(text, &end, 10);
        if (*text < '0' || *text > '9' || *end != '\0' || value > MAX_STACK_OFFSET)
        {
            std::fprintf(stderr,
                "The value of flag --benchmark_stack_offset is expected to be a number of bytes from 0 to %lu, but "
                "actually has value \"%s\".\n",
                MAX_STACK_OFFSET, text);
            ok = false;
            continue;
        }
        ib::bench::stack_offset = value;
    }
    argc = kept;
    argv[argc] = nullptr;
    return ok;
}

int main(int argc, char** argv)
{
    if (!take_stack_offset(argc, argv))
    {
        return 1;
    }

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
