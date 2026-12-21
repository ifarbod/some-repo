// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/basic_test.cc to the ib standard library (no STL). Upstream's
// benchmarks spin to take time; these take it on clocks that only they move, which makes what the runner does
// with them the same on every machine. Upstream's test passes when the benchmarks run without tripping an
// assertion; this one also says what they must have reported. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// what one turn of a "spin" loop takes: a power of two, so that the times add up exactly
static constexpr f64 SPIN = 1.0 / 1048576.0;

// what upstream does by counting to `turns`
static void spin(i64 turns)
{
    golden::spend(f64(turns) * SPIN, f64(turns) * SPIN);
}

// MARK: the benchmarks

static void bm_empty(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

static void bm_spin_empty(State& state)
{
    for (auto _ : state)
    {
        spin(state.range(0));
    }
}

static void bm_spin_pause_before(State& state)
{
    spin(state.range(0));
    for (auto _ : state)
    {
        spin(state.range(0));
    }
}

static void bm_spin_pause_during(State& state)
{
    for (auto _ : state)
    {
        state.pause_timing();
        spin(state.range(0));
        state.resume_timing();
        spin(state.range(0));
    }
}

static void bm_pause_during(State& state)
{
    for (auto _ : state)
    {
        state.pause_timing();
        state.resume_timing();

        // upstream's loop has nothing else in it and lives off the time the two calls take
        golden::spend_iteration();
    }
}

static void bm_spin_pause_after(State& state)
{
    for (auto _ : state)
    {
        spin(state.range(0));
    }
    spin(state.range(0));
}

static void bm_spin_pause_before_and_after(State& state)
{
    spin(state.range(0));
    for (auto _ : state)
    {
        spin(state.range(0));
    }
    spin(state.range(0));
}

static void bm_empty_stop_start(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

static void bm_keep_running(State& state)
{
    auto iter_count = IterationCount{0};
    ib::assert_eq(iter_count, state.iterations());
    while (state.keep_running())
    {
        iter_count += 1;
        golden::spend_iteration();
    }
    ib::assert_eq(iter_count, state.iterations());
}

// the iteration counts of the runs of the benchmark below, in order
static auto batch_iteration_counts() -> Vec<IterationCount>&
{
    static auto counts = Vec<IterationCount>{};
    return counts;
}

static void bm_keep_running_batch(State& state)
{
    // Choose a batch size >1000 to skip the typical runs with iteration targets of 10, 100 and 1000. If these
    // are not actually skipped the bug would be detectable as consecutive runs with the same iteration count.
    // Below we assert that this does not happen.
    constexpr auto BATCH_SIZE = IterationCount{1009};

    static auto prior_iter_count = IterationCount{0};
    auto iter_count = IterationCount{0};
    while (state.keep_running_batch(BATCH_SIZE))
    {
        iter_count += BATCH_SIZE;

        // a batch takes about a sixteenth of the time an ordinary iteration takes: three runs fill half a second
        golden::spend(f64(BATCH_SIZE) / 65536.0, f64(BATCH_SIZE) / 65536.0);
    }
    ib::assert_eq(state.iterations(), iter_count);

    // Verify that the iteration count always increases across runs (see comment above).
    ib::assert_(iter_count == BATCH_SIZE               // max_iterations == 1
                    || iter_count > prior_iter_count,  // max_iterations > batch_size
        "the batched run of {} iterations follows one of {}", iter_count, prior_iter_count);
    prior_iter_count = iter_count;
    batch_iteration_counts().push(iter_count);
}

static void bm_ranged_for(State& state)
{
    auto iter_count = IterationCount{0};
    for (auto _ : state)
    {
        iter_count += 1;
        golden::spend_iteration();
    }
    ib::assert_eq(iter_count, state.max_iterations());
}

// what the two templates below add up, for the test to see that they ran with their types
static auto template_sums() -> Vec<f64>&
{
    static auto sums = Vec<f64>{};
    return sums;
}

template <typename T>
static void bm_one_template_func(State& state)
{
    const auto arg = state.range(0);
    auto sum = T{0};
    for (auto _ : state)
    {
        sum += static_cast<T>(arg);
        golden::spend_iteration();
    }
    template_sums().push(f64(sum));
}

template <typename A, typename B>
static void bm_two_template_func(State& state)
{
    const auto arg = state.range(0);
    auto sum = A{0};
    auto prod = B{1};
    for (auto _ : state)
    {
        sum += static_cast<A>(arg);
        prod *= static_cast<B>(arg);
        golden::spend_iteration();
    }
    template_sums().push(f64(sum) + f64(prod));
}

// upstream's BASIC_BENCHMARK_TEST
static auto basic_benchmark_test(Benchmark& b IB_LIFETIMEBOUND) -> Benchmark&
{
    return b.arg(8).arg(512).arg(8192);
}

static void run_basic(golden::Suite& suite)
{
    batch_iteration_counts().clear();
    template_sums().clear();

    suite.reg.add("BM_empty", bm_empty);
    suite.reg.add("BM_empty", bm_empty).thread_per_cpu();

    basic_benchmark_test(suite.reg.add("BM_spin_empty", bm_spin_empty));
    basic_benchmark_test(suite.reg.add("BM_spin_empty", bm_spin_empty)).thread_per_cpu();

    basic_benchmark_test(suite.reg.add("BM_spin_pause_before", bm_spin_pause_before));
    basic_benchmark_test(suite.reg.add("BM_spin_pause_before", bm_spin_pause_before)).thread_per_cpu();

    basic_benchmark_test(suite.reg.add("BM_spin_pause_during", bm_spin_pause_during));
    basic_benchmark_test(suite.reg.add("BM_spin_pause_during", bm_spin_pause_during)).thread_per_cpu();

    suite.reg.add("BM_pause_during", bm_pause_during);
    suite.reg.add("BM_pause_during", bm_pause_during).thread_per_cpu();
    suite.reg.add("BM_pause_during", bm_pause_during).use_real_time();
    suite.reg.add("BM_pause_during", bm_pause_during).use_real_time().thread_per_cpu();

    basic_benchmark_test(suite.reg.add("BM_spin_pause_after", bm_spin_pause_after));
    basic_benchmark_test(suite.reg.add("BM_spin_pause_after", bm_spin_pause_after)).thread_per_cpu();

    basic_benchmark_test(suite.reg.add("BM_spin_pause_before_and_after", bm_spin_pause_before_and_after));
    basic_benchmark_test(suite.reg.add("BM_spin_pause_before_and_after", bm_spin_pause_before_and_after))
        .thread_per_cpu();

    suite.reg.add("BM_empty_stop_start", bm_empty_stop_start);
    suite.reg.add("BM_empty_stop_start", bm_empty_stop_start).thread_per_cpu();

    suite.reg.add("BM_KeepRunning", bm_keep_running);

    // Register with a fixed repetition count to establish the invariant that the iteration count should always
    // change across runs. This overrides the --benchmark_repetitions command line flag, which would otherwise
    // cause this test to fail if set > 1.
    suite.reg.add("BM_KeepRunningBatch", bm_keep_running_batch).repeats(1);

    suite.reg.add("BM_RangedFor", bm_ranged_for);

    suite.reg.add("BM_OneTemplateFunc<int>", bm_one_template_func<i32>).arg(1);
    suite.reg.add("BM_OneTemplateFunc<double>", bm_one_template_func<f64>).arg(1);
    suite.reg.add("BM_TwoTemplateFunc<int, double>", bm_two_template_func<i32, f64>).arg(1);
    suite.reg.add("BM_TwoTemplateFunc<double, int>", bm_two_template_func<f64, i32>).arg(1);

    suite.run();
}

static auto basic_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{};
    static const auto ran = (run_basic(suite), true);
    static_cast<void>(ran);
    return suite;
}

// MARK: the tests

IB_TEST(basic_registers_what_upstream_registers)
{
    // what upstream's test lists, with the CPU count of the machine left open
    const Str expected[] = {
        "BM_empty",
        "BM_empty/threads:{cpus}",
        "BM_spin_empty/8",
        "BM_spin_empty/512",
        "BM_spin_empty/8192",
        "BM_spin_empty/8/threads:{cpus}",
        "BM_spin_empty/512/threads:{cpus}",
        "BM_spin_empty/8192/threads:{cpus}",
        "BM_spin_pause_before/8",
        "BM_spin_pause_before/512",
        "BM_spin_pause_before/8192",
        "BM_spin_pause_before/8/threads:{cpus}",
        "BM_spin_pause_before/512/threads:{cpus}",
        "BM_spin_pause_before/8192/threads:{cpus}",
        "BM_spin_pause_during/8",
        "BM_spin_pause_during/512",
        "BM_spin_pause_during/8192",
        "BM_spin_pause_during/8/threads:{cpus}",
        "BM_spin_pause_during/512/threads:{cpus}",
        "BM_spin_pause_during/8192/threads:{cpus}",
        "BM_pause_during",
        "BM_pause_during/threads:{cpus}",
        "BM_pause_during/real_time",
        "BM_pause_during/real_time/threads:{cpus}",
        "BM_spin_pause_after/8",
        "BM_spin_pause_after/512",
        "BM_spin_pause_after/8192",
        "BM_spin_pause_after/8/threads:{cpus}",
        "BM_spin_pause_after/512/threads:{cpus}",
        "BM_spin_pause_after/8192/threads:{cpus}",
        "BM_spin_pause_before_and_after/8",
        "BM_spin_pause_before_and_after/512",
        "BM_spin_pause_before_and_after/8192",
        "BM_spin_pause_before_and_after/8/threads:{cpus}",
        "BM_spin_pause_before_and_after/512/threads:{cpus}",
        "BM_spin_pause_before_and_after/8192/threads:{cpus}",
        "BM_empty_stop_start",
        "BM_empty_stop_start/threads:{cpus}",
        "BM_KeepRunning",
        "BM_KeepRunningBatch/repeats:1",
        "BM_RangedFor",
        "BM_OneTemplateFunc<int>/1",
        "BM_OneTemplateFunc<double>/1",
        "BM_TwoTemplateFunc<int, double>/1",
        "BM_TwoTemplateFunc<double, int>/1",
    };
    basic_suite().expect_upstream_names(expected);
}

IB_TEST(basic_every_benchmark_runs)
{
    const auto& suite = basic_suite();

    // every instance reports once, and none fails: the assertions in the benchmarks held
    ib::assert_eq(suite.runs.len(), 45U);
    for (const auto& run : suite.runs)
    {
        ib::assert_(run.skipped == Skipped::No, "`{}` ran", run.benchmark_name());
        ib::assert_gt(run.iterations, IterationCount{0});
    }
}

IB_TEST(basic_time_outside_the_loop_is_not_measured)
{
    const auto& suite = basic_suite();

    // Spinning before the loop, after it, or both, costs the benchmark nothing: all of them report what the one
    // that only spins inside the loop reports.
    const Str sizes[] = {"8", "512", "8192"};
    const f64 turns[] = {8.0, 512.0, 8192.0};
    for (auto i = usize{0}; i < 3; ++i)
    {
        const auto per_iteration = turns[i] * SPIN * 1e9;
        const Str families[] = {
            "BM_spin_empty", "BM_spin_pause_before", "BM_spin_pause_after", "BM_spin_pause_before_and_after"};
        for (const auto family : families)
        {
            const auto& run = suite.find(string::format("{}/{}", family, sizes[i]).as_str());
            ib::assert_eq(run.get_adjusted_cpu_time(), per_iteration);
            ib::assert_eq(run.get_adjusted_real_time(), per_iteration);
        }
    }
}

IB_TEST(basic_time_while_paused_is_not_measured)
{
    const auto& suite = basic_suite();

    // every iteration spins twice, once with the timer paused: half of the time is measured
    ib::assert_eq(suite.find("BM_spin_pause_during/8").get_adjusted_cpu_time(), 8.0 * SPIN * 1e9);
    ib::assert_eq(suite.find("BM_spin_pause_during/512").get_adjusted_cpu_time(), 512.0 * SPIN * 1e9);
    ib::assert_eq(suite.find("BM_spin_pause_during/8192").get_adjusted_real_time(), 8192.0 * SPIN * 1e9);

    // and pausing with nothing in between loses nothing
    ib::assert_eq(suite.find("BM_pause_during").get_adjusted_cpu_time(), golden::ITERATION_TIME * 1e9);
    ib::assert_eq(suite.find("BM_pause_during#2/real_time").get_adjusted_real_time(), golden::ITERATION_TIME * 1e9);
}

IB_TEST(basic_keep_running_batch_grows_from_run_to_run)
{
    static_cast<void>(basic_suite());

    // One batch of 1009 iterations, which is far too short. Ten times as many are ten batches, and a tenth of
    // the half second, so the last step is by the rate: 46 batches fill it.
    const IterationCount expected[] = {1009, 10 * 1009, 46 * 1009};
    ib::assert_eq(batch_iteration_counts().as_slice(), Slice<const IterationCount>{expected});
}

IB_TEST(basic_template_functions_run_with_their_types)
{
    const auto& suite = basic_suite();

    // every one of the four is called for 1, 10, 100 and 717 iterations
    ib::assert_eq(template_sums().len(), 16U);
    ib::assert_eq(suite.find("BM_OneTemplateFunc<int>/1").iterations, IterationCount{717});

    // The sum of the argument 1 over the iterations of the last run. The second template adds a product, which
    // stays 1.
    ib::assert_eq(template_sums()[3], 717.0);
    ib::assert_eq(template_sums()[7], 717.0);
    ib::assert_eq(template_sums()[11], 718.0);
    ib::assert_eq(template_sums()[15], 718.0);
}

}  // namespace ib::bench::test
