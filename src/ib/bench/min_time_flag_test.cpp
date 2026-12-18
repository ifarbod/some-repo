// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/benchmark_min_time_flag_iters_test.cc,
// test/benchmark_min_time_flag_time_test.cc and test/spec_arg_test.cc to the ib standard library (no STL). The
// three are about what the command line does to a run. Upstream keeps the flags in globals that its tests set
// through a made-up argv; here the command line is parsed into an `Options` that the run is handed. The
// benchmarks take their time on clocks that only they move. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

static void bm_my_bench(State& state)
{
    for (auto s : state)
    {
        golden::spend_iteration();
    }
}

// Runs "BM_MyBench" as a command line with `flag` on it would.
static void run_with_flag(golden::Suite& suite, Str flag)
{
    suite.reg.add("BM_MyBench", bm_my_bench);

    const Str args[] = {flag};
    auto parsed = bench::parse_options(args);
    ib::assert_(parsed.is_ok(), "`{}` is a flag", flag);
    suite.options = mem::move(parsed).unwrap();

    // upstream passes the name to RunSpecifiedBenchmarks
    suite.options.filter = String::from("BM_MyBench");
    suite.run();
}

// MARK: benchmark_min_time_flag_iters_test.cc

IB_TEST(min_time_flag_takes_a_number_of_iterations)
{
    auto suite = golden::Suite{};
    run_with_flag(suite, "--benchmark_min_time=4x");

    ib::assert_eq(suite.ran, 1U);

    // check the executed iters
    ib::assert_eq(suite.runs.len(), 1U);
    ib::assert_eq(suite.runs[0].iterations, IterationCount{4});

    // the reporter is told that the count was given, and the least time is left at its default
    ib::assert_eq(suite.configs.len(), 1U);
    ib::assert_(suite.configs[0].has_explicit_iters, "the flag gave the count");
    ib::assert_eq(suite.configs[0].iters, IterationCount{4});
    ib::assert_eq(suite.configs[0].min_time, DEFAULT_MIN_TIME);
}

// MARK: benchmark_min_time_flag_time_test.cc

static void check_min_time(Str flag, f64 expected)
{
    auto suite = golden::Suite{};
    run_with_flag(suite, flag);

    ib::assert_eq(suite.ran, 1U);
    ib::assert_eq(suite.runs.len(), 1U);

    // check the min_time
    ib::assert_(!suite.configs.is_empty(), "the reporter is told how the run was set up");
    ib::assert_eq(suite.configs[0].min_time, expected);
    ib::assert_(!suite.configs[0].has_explicit_iters, "the count is searched for");

    // And the run took that long. At 1/1024 s an iteration, 1000 iterations are the first to take a tenth of
    // four seconds, and the count that follows aims 40% past them.
    const auto& run = suite.runs[0];
    ib::assert_eq(run.iterations, IterationCount{5734});
    ib::assert_eq(suite.configs[0].iters, IterationCount{5734});
    ib::assert_ge(run.real_accumulated_time, expected);
}

IB_TEST(min_time_flag_takes_a_time)
{
    const auto expected = 4.0;

    // without the suffix, and with it
    check_min_time("--benchmark_min_time=4", expected);
    check_min_time("--benchmark_min_time=4.0s", expected);
}

// MARK: spec_arg_test.cc

static void bm_not_chosen(State& state)
{
    ib::assert_(false, "SHOULD NOT BE CALLED");
    for (auto _ : state)
    {
    }
}

static void bm_chosen(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

IB_TEST(spec_arg_overrides_the_filter_flag)
{
    auto suite = golden::Suite{};
    suite.reg.add("BM_NotChosen", bm_not_chosen);
    suite.reg.add("BM_Chosen", bm_chosen);

    // the command line specifies --benchmark_filter=BM_NotChosen
    const auto flag = Str{"BM_NotChosen"};
    const Str args[] = {"--benchmark_filter=BM_NotChosen"};
    auto parsed = bench::parse_options(args);
    ib::assert_(parsed.is_ok(), "the filter is a flag");
    suite.options = mem::move(parsed).unwrap();

    // Check that the current flag value is reported accurately: upstream reads it with GetBenchmarkFilter(),
    // here it is a field of the options.
    ib::assert_eq(suite.options.filter, flag);

    // The spec upstream passes to RunSpecifiedBenchmarks goes before the flag. Here the run has no second
    // place to take a filter from: whoever wants another one than the command line's puts it in the options.
    const auto spec = Str{"BM_Chosen"};
    suite.options.filter = String::from(spec);
    suite.run();

    ib::assert_eq(suite.ran, 1U);
    ib::assert_eq(suite.runs.len(), 1U);
    ib::assert_eq(suite.runs[0].run_name.function_name, spec);

    // Test that setting the filter works: upstream's SetBenchmarkFilter().
    const auto golden_value = Str{"golden_value"};
    suite.options.filter = String::from(golden_value);
    ib::assert_eq(suite.options.filter, golden_value);
}

}  // namespace ib::bench::test
