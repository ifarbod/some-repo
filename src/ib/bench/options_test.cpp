// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/options_test.cc to the ib standard library (no STL). The
// benchmarks take their time on clocks that only they move instead of sleeping. Upstream's test passes when
// every registration runs; this one also compares the instances with the ones upstream lists, and says what the
// options must have done. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// MARK: the benchmarks

static void bm_basic(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

static void bm_basic_slow(State& state)
{
    // upstream sleeps for this many milliseconds
    const auto sleep_duration = f64(state.range(0)) / 1024.0;
    for (auto _ : state)
    {
        golden::spend(sleep_duration, sleep_duration);
    }
}

static void custom_args(Benchmark& b)
{
    for (auto i = 0; i < 10; ++i)
    {
        b.arg(i);
    }
}

// how often the benchmark below was called
static auto explicit_iteration_count_calls() -> i32&
{
    static auto calls = 0;
    return calls;
}

static void bm_explicit_iteration_count(State& state)
{
    // Test that benchmarks specified with an explicit iteration count are only run once.
    explicit_iteration_count_calls() += 1;

    // Test that the requested iteration count is respected.
    ib::assert_eq(state.max_iterations(), IterationCount{42});
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    ib::assert_eq(state.iterations(), state.max_iterations());
    ib::assert_eq(state.iterations(), IterationCount{42});
}

static void run_options(golden::Suite& suite)
{
    explicit_iteration_count_calls() = 0;

    auto& reg = suite.reg;
    reg.add("BM_basic", bm_basic);
    reg.add("BM_basic", bm_basic).arg(42);
    reg.add("BM_basic_slow", bm_basic_slow).arg(10).unit(TimeUnit::Nanosecond);
    reg.add("BM_basic_slow", bm_basic_slow).arg(100).unit(TimeUnit::Microsecond);
    reg.add("BM_basic_slow", bm_basic_slow).arg(1000).unit(TimeUnit::Millisecond);
    reg.add("BM_basic_slow", bm_basic_slow).arg(1000).unit(TimeUnit::Second);
    reg.add("BM_basic", bm_basic).range(1, 8);
    reg.add("BM_basic", bm_basic).range_multiplier(2).range(1, 8);
    reg.add("BM_basic", bm_basic).dense_range(10, 15);
    reg.add("BM_basic", bm_basic).args(42, 42);

    const Tuple<i64, i64> ranges[] = {{64, 512}, {64, 512}};
    reg.add("BM_basic", bm_basic).ranges(ranges);

    reg.add("BM_basic", bm_basic).min_time(0.7);
    reg.add("BM_basic", bm_basic).min_warmup_time(0.8);
    reg.add("BM_basic", bm_basic).min_time(0.1).min_warmup_time(0.2);
    reg.add("BM_basic", bm_basic).use_real_time();
    reg.add("BM_basic", bm_basic).thread_range(2, 4);
    reg.add("BM_basic", bm_basic).thread_range(1, 16, 4);
    reg.add("BM_basic", bm_basic).thread_per_cpu();
    reg.add("BM_basic", bm_basic).repeats(3);
    reg.add("BM_basic", bm_basic).range_multiplier(num::I32::MAX).range(num::I64::MIN, num::I64::MAX);

    // negative ranges
    reg.add("BM_basic", bm_basic).range(-64, -1);
    reg.add("BM_basic", bm_basic).range_multiplier(4).range(-8, 8);
    reg.add("BM_basic", bm_basic).dense_range(-2, 2, 1);

    const Tuple<i64, i64> negative_ranges[] = {{-64, 1}, {-8, -1}};
    reg.add("BM_basic", bm_basic).ranges(negative_ranges);

    reg.add("BM_basic", bm_basic).apply(custom_args);

    reg.add("BM_explicit_iteration_count", bm_explicit_iteration_count).iterations(42);

    suite.run();
}

static auto options_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{};
    static const auto ran = (run_options(suite), true);
    static_cast<void>(ran);
    return suite;
}

// MARK: the tests

IB_TEST(options_register_what_upstream_registers)
{
    // what upstream's test lists, with the CPU count of the machine left open
    const Str expected[] = {
        "BM_basic",
        "BM_basic/42",
        "BM_basic_slow/10",
        "BM_basic_slow/100",
        "BM_basic_slow/1000",
        "BM_basic_slow/1000",
        "BM_basic/1",
        "BM_basic/8",
        "BM_basic/1",
        "BM_basic/2",
        "BM_basic/4",
        "BM_basic/8",
        "BM_basic/10",
        "BM_basic/11",
        "BM_basic/12",
        "BM_basic/13",
        "BM_basic/14",
        "BM_basic/15",
        "BM_basic/42/42",
        "BM_basic/64/64",
        "BM_basic/512/64",
        "BM_basic/64/512",
        "BM_basic/512/512",
        "BM_basic/min_time:0.700",
        "BM_basic/min_warmup_time:0.800",
        "BM_basic/min_time:0.100/min_warmup_time:0.200",
        "BM_basic/real_time",
        "BM_basic/threads:2",
        "BM_basic/threads:4",
        "BM_basic/threads:1",
        "BM_basic/threads:4",
        "BM_basic/threads:16",
        "BM_basic/threads:{cpus}",
        "BM_basic/repeats:3",
        "BM_basic/-9223372036854775808",
        "BM_basic/-4611686014132420609",
        "BM_basic/-2147483647",
        "BM_basic/-1",
        "BM_basic/0",
        "BM_basic/1",
        "BM_basic/2147483647",
        "BM_basic/4611686014132420609",
        "BM_basic/9223372036854775807",
        "BM_basic/-64",
        "BM_basic/-8",
        "BM_basic/-1",
        "BM_basic/-8",
        "BM_basic/-4",
        "BM_basic/-1",
        "BM_basic/0",
        "BM_basic/1",
        "BM_basic/4",
        "BM_basic/8",
        "BM_basic/-2",
        "BM_basic/-1",
        "BM_basic/0",
        "BM_basic/1",
        "BM_basic/2",
        "BM_basic/-64/-8",
        "BM_basic/-8/-8",
        "BM_basic/-1/-8",
        "BM_basic/0/-8",
        "BM_basic/1/-8",
        "BM_basic/-64/-1",
        "BM_basic/-8/-1",
        "BM_basic/-1/-1",
        "BM_basic/0/-1",
        "BM_basic/1/-1",
        "BM_basic/0",
        "BM_basic/1",
        "BM_basic/2",
        "BM_basic/3",
        "BM_basic/4",
        "BM_basic/5",
        "BM_basic/6",
        "BM_basic/7",
        "BM_basic/8",
        "BM_basic/9",
        "BM_explicit_iteration_count/iterations:42",
    };
    options_suite().expect_upstream_names(expected);
}

IB_TEST(options_every_registration_runs)
{
    const auto& suite = options_suite();

    // 79 instances. One of them is repeated three times and has six aggregates on top.
    ib::assert_eq(suite.runs.len(), 78U + 3U + 6U);
    for (const auto& run : suite.runs)
    {
        ib::assert_(run.skipped == Skipped::No, "`{}` ran", run.benchmark_name());
    }
}

IB_TEST(options_explicit_iteration_count)
{
    const auto& suite = options_suite();

    // called once, for the 42 iterations it asked for
    ib::assert_eq(explicit_iteration_count_calls(), 1);
    ib::assert_eq(suite.find("BM_explicit_iteration_count/iterations:42").iterations, IterationCount{42});
}

IB_TEST(options_time_unit_is_the_one_that_was_set)
{
    const auto& suite = options_suite();

    // the four registrations of the slow benchmark, in order: the last two differ only in their unit
    auto slow = Vec<const Run*>{};
    for (const auto& run : suite.runs)
    {
        if (run.run_name.function_name.as_str().starts_with("BM_basic_slow"))
        {
            slow.push(&run);
        }
    }
    ib::assert_eq(slow.len(), 4U);
    ib::assert_(slow[0]->time_unit == TimeUnit::Nanosecond, "ns");
    ib::assert_(slow[1]->time_unit == TimeUnit::Microsecond, "us");
    ib::assert_(slow[2]->time_unit == TimeUnit::Millisecond, "ms");
    ib::assert_(slow[3]->time_unit == TimeUnit::Second, "s");

    // an iteration "sleeps" for the argument in 1024ths of a second, which the report states in the unit
    ib::assert_eq(slow[0]->get_adjusted_real_time(), 10.0 / 1024.0 * 1e9);
    ib::assert_eq(slow[1]->get_adjusted_real_time(), 100.0 / 1024.0 * 1e6);
    ib::assert_eq(slow[2]->get_adjusted_real_time(), 1000.0 / 1024.0 * 1e3);
    ib::assert_eq(slow[3]->get_adjusted_real_time(), 1000.0 / 1024.0);
}

IB_TEST(options_min_time_decides_how_long_a_benchmark_runs)
{
    const auto& suite = options_suite();

    // At 1/1024 s an iteration: half a second by default, 0.7 s and 0.1 s where the benchmark says so. The runner
    // aims 40% past the mark, from the last run that fell short. (The benchmark is registered many times over,
    // and this port numbers the registrations after the first.)
    ib::assert_eq(suite.find("BM_basic").iterations, IterationCount{717});
    ib::assert_eq(suite.find("BM_basic#7/min_time:0.700").iterations, IterationCount{1004});

    // a warm-up runs first and is not part of what is reported
    ib::assert_eq(suite.find("BM_basic#9/min_time:0.100/min_warmup_time:0.200").iterations, IterationCount{143});

    // and it only runs for a benchmark that also says how long it wants to be measured, as upstream has it
    ib::assert_eq(suite.find("BM_basic#8/min_warmup_time:0.800").iterations, IterationCount{717});
}

IB_TEST(options_threads_and_repetitions)
{
    const auto& suite = options_suite();

    ib::assert_eq(suite.find("BM_basic#11/threads:2").threads, i64{2});
    ib::assert_eq(suite.find("BM_basic#12/threads:16").threads, i64{16});
    ib::assert_eq(suite.count("BM_basic#14/repeats:3"), 3U);
    ib::assert_eq(suite.count("BM_basic#14/repeats:3_mean"), 1U);
    ib::assert_eq(suite.find("BM_basic#10/real_time").get_adjusted_real_time(), golden::ITERATION_TIME * 1e9);
}

}  // namespace ib::bench::test
