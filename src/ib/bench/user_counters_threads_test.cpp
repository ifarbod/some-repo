// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/user_counters_threads_test.cc to the ib standard library (no
// STL). The benchmarks take their time on clocks that only they move, one for every thread. Upstream matches
// every line of the three reports with a regular expression; here the reports are compared with the text
// upstream prints for the same results. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// GOLDEN_USER_COUNTERS_THREADS_CONSOLE, GOLDEN_USER_COUNTERS_THREADS_JSON, GOLDEN_USER_COUNTERS_THREADS_CSV
#include "ib/bench/golden/user_counters_threads_golden.inc"

// MARK: the benchmarks

// Every benchmark of user_counters_test once more, on one, two, four and eight threads. Each thread sets the
// counters, so what is reported is the sum over the threads, before whatever the flags of a counter do to it.

static void threaded_counters_simple(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0);
    state.set_counter("bar", 2.0 * f64(state.iterations()));
}

static void threaded_counters_with_bytes_and_items_p_sec(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0);
    state.set_bytes_processed(364);
    state.set_items_processed(150);
}

static void threaded_counters_rate(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::IS_RATE);
    state.set_counter("bar", 2.0, Counter::IS_RATE);
}

static void threaded_invert(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 0.0001, Counter::INVERT);
    state.set_counter("bar", 10000.0, Counter::INVERT);
}

static void threaded_counters_inverted_rate(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::IS_RATE | Counter::INVERT);
    state.set_counter("bar", 8192.0, Counter::IS_RATE | Counter::INVERT);
}

static void threaded_counters_threads(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0);
    state.set_counter("bar", 2.0);
}

static void threaded_counters_avg_threads(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::AVG_THREADS);
    state.set_counter("bar", 2.0, Counter::AVG_THREADS);
}

static void threaded_counters_avg_threads_rate(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::AVG_THREADS_RATE);
    state.set_counter("bar", 2.0, Counter::AVG_THREADS_RATE);
}

static void threaded_counters_iteration_invariant(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::IS_ITERATION_INVARIANT);
    state.set_counter("bar", 2.0, Counter::IS_ITERATION_INVARIANT);
}

static void threaded_counters_k_is_iteration_invariant_rate(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::IS_ITERATION_INVARIANT_RATE);
    state.set_counter("bar", 2.0, Counter::IS_RATE | Counter::IS_ITERATION_INVARIANT);
}

static void threaded_counters_avg_iterations(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::AVG_ITERATIONS);
    state.set_counter("bar", 2.0, Counter::AVG_ITERATIONS);
}

static void threaded_counters_k_avg_iterations_rate(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::AVG_ITERATIONS_RATE);
    state.set_counter("bar", 2.0, Counter::IS_RATE | Counter::AVG_ITERATIONS);
}

// Registers the benchmarks in upstream's order and runs them as upstream's test is run, with
// `--benchmark_min_time=0.2s`.
static void run_user_counters_threads(golden::Suite& suite)
{
    suite.reg.add("BM_Counters_Simple", threaded_counters_simple).thread_range(1, 8);
    suite.reg.add("BM_Counters_WithBytesAndItemsPSec", threaded_counters_with_bytes_and_items_p_sec).thread_range(1, 8);
    suite.reg.add("BM_Counters_Rate", threaded_counters_rate).thread_range(1, 8);
    suite.reg.add("BM_Invert", threaded_invert).thread_range(1, 8);
    suite.reg.add("BM_Counters_InvertedRate", threaded_counters_inverted_rate).thread_range(1, 8);
    suite.reg.add("BM_Counters_Threads", threaded_counters_threads).thread_range(1, 8);
    suite.reg.add("BM_Counters_AvgThreads", threaded_counters_avg_threads).thread_range(1, 8);
    suite.reg.add("BM_Counters_AvgThreadsRate", threaded_counters_avg_threads_rate).thread_range(1, 8);
    suite.reg.add("BM_Counters_IterationInvariant", threaded_counters_iteration_invariant).thread_range(1, 8);
    suite.reg.add("BM_Counters_kIsIterationInvariantRate", threaded_counters_k_is_iteration_invariant_rate)
        .thread_range(1, 8);
    suite.reg.add("BM_Counters_AvgIterations", threaded_counters_avg_iterations).thread_range(1, 8);
    suite.reg.add("BM_Counters_kAvgIterationsRate", threaded_counters_k_avg_iterations_rate).thread_range(1, 8);

    const Str args[] = {"--benchmark_min_time=0.2s"};
    suite.options = bench::parse_options(args).unwrap_unchecked();
    suite.run();
}

// The suite after its run. It runs once, for all the tests of this file: they only read what it reported.
static auto user_counters_threads_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{"user_counters_threads"};
    static const auto ran = (run_user_counters_threads(suite), true);
    static_cast<void>(ran);
    return suite;
}

// MARK: helpers for the checks

// what upstream's checks read off a report
struct ThreadedReport
{
    const Run* run;

    // the iterations of all threads together
    f64 its;

    f64 threads;

    // the CPU time of one thread: this (and not real time) is the time a rate is taken over
    f64 t;

public:
    auto counter(Str name, ib::test::Loc loc = ib::test::Loc::current()) const -> f64
    {
        const auto found = run->counters.find(name);
        ib::assert_(found.is_some(), "`{}` reports a counter called `{}` (from {})", run->benchmark_name(), name, loc);
        return found->value;
    }
};

// the reports of the benchmark `function`, which ran on one, two, four and eight threads
static auto checked_runs(const golden::Suite& suite, Str function, ib::test::Loc loc = ib::test::Loc::current())
    -> Vec<ThreadedReport>
{
    auto res = Vec<ThreadedReport>{};
    for (const auto& run : suite.runs)
    {
        if (run.run_name.function_name == function)
        {
            const auto threads = f64(run.threads);
            res.push(ThreadedReport{&run, f64(run.iterations), threads, run.cpu_accumulated_time / threads});
        }
    }

    ib::assert_eq(res.len(), 4U, loc);
    const f64 thread_counts[] = {1.0, 2.0, 4.0, 8.0};
    for (auto i = usize{0}; i < 4; ++i)
    {
        ib::assert_eq(res[i].threads, thread_counts[i], loc);
    }
    return res;
}

// whether `actual` is `expected` to within the fraction `eps` of it, which is how upstream's checks compare
static void assert_near(f64 actual, f64 expected, f64 eps, ib::test::Loc loc = ib::test::Loc::current())
{
    const auto diff = actual > expected ? actual - expected : expected - actual;
    const auto scale = expected < 0.0 ? -expected : expected;
    ib::assert_(diff <= eps * scale, "{} is not within {} of {} (from {})", actual, eps, expected, loc);
}

// MARK: the reports

IB_TEST(user_counters_threads_output)
{
    const auto& suite = user_counters_threads_suite();

    // twelve benchmarks on four thread counts each
    ib::assert_eq(suite.runs.len(), 48U);

    // The least time is CPU time of all threads together, so with more threads every one of them has less to
    // do: 287 iterations alone, 143 each as two, 72 as four, 36 as eight.
    ib::assert_eq(suite.find("BM_Counters_Simple/threads:1").iterations, IterationCount{287});
    ib::assert_eq(suite.find("BM_Counters_Simple/threads:2").iterations, IterationCount{2 * 143});
    ib::assert_eq(suite.find("BM_Counters_Simple/threads:4").iterations, IterationCount{4 * 72});
    ib::assert_eq(suite.find("BM_Counters_Simple/threads:8").iterations, IterationCount{8 * 36});

    suite.expect(
        GOLDEN_USER_COUNTERS_THREADS_CONSOLE, GOLDEN_USER_COUNTERS_THREADS_JSON, GOLDEN_USER_COUNTERS_THREADS_CSV);
}

// MARK: the values, as upstream checks them

IB_TEST(user_counters_threads_simple)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Counters_Simple"))
    {
        ib::assert_eq(e.counter("foo"), 1.0 * e.threads);

        // check that the value of bar is within 0.1% of the expected value
        assert_near(e.counter("bar"), 2.0 * e.its, 0.001);
    }
}

IB_TEST(user_counters_threads_with_bytes_and_items_p_sec)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Counters_WithBytesAndItemsPSec"))
    {
        ib::assert_eq(e.counter("foo"), 1.0 * e.threads);

        // check that the values are within 0.1% of the expected values
        assert_near(e.counter("bytes_per_second"), (364.0 * e.threads) / e.t, 0.001);
        assert_near(e.counter("items_per_second"), (150.0 * e.threads) / e.t, 0.001);
    }
}

IB_TEST(user_counters_threads_rate)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Counters_Rate"))
    {
        assert_near(e.counter("foo"), (1.0 * e.threads) / e.t, 0.001);
        assert_near(e.counter("bar"), (2.0 * e.threads) / e.t, 0.001);
    }
}

IB_TEST(user_counters_threads_invert)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Invert"))
    {
        assert_near(e.counter("foo"), 1.0 / (0.0001 * e.threads), 0.0001);
        assert_near(e.counter("bar"), 1.0 / (10000.0 * e.threads), 0.0001);
    }
}

IB_TEST(user_counters_threads_inverted_rate)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Counters_InvertedRate"))
    {
        assert_near(e.counter("foo"), e.t / e.threads, 0.001);
        assert_near(e.counter("bar"), e.t / (8192.0 * e.threads), 0.001);
    }
}

IB_TEST(user_counters_threads_threads)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Counters_Threads"))
    {
        ib::assert_eq(e.counter("foo"), e.threads);
        ib::assert_eq(e.counter("bar"), 2.0 * e.threads);
    }
}

IB_TEST(user_counters_threads_avg_threads)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Counters_AvgThreads"))
    {
        ib::assert_eq(e.counter("foo"), 1.0);
        ib::assert_eq(e.counter("bar"), 2.0);
    }
}

IB_TEST(user_counters_threads_avg_threads_rate)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Counters_AvgThreadsRate"))
    {
        assert_near(e.counter("foo"), 1.0 / e.t, 0.001);
        assert_near(e.counter("bar"), 2.0 / e.t, 0.001);
    }
}

IB_TEST(user_counters_threads_iteration_invariant)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Counters_IterationInvariant"))
    {
        assert_near(e.counter("foo"), e.its * e.threads, 0.001);
        assert_near(e.counter("bar"), 2.0 * e.its * e.threads, 0.001);
    }
}

IB_TEST(user_counters_threads_is_iteration_invariant_rate)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Counters_kIsIterationInvariantRate"))
    {
        assert_near(e.counter("foo"), e.its * 1.0 * e.threads / e.t, 0.001);
        assert_near(e.counter("bar"), e.its * 2.0 * e.threads / e.t, 0.001);
    }
}

IB_TEST(user_counters_threads_avg_iterations)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Counters_AvgIterations"))
    {
        assert_near(e.counter("foo"), 1.0 * e.threads / e.its, 0.001);
        assert_near(e.counter("bar"), 2.0 * e.threads / e.its, 0.001);
    }
}

IB_TEST(user_counters_threads_avg_iterations_rate)
{
    const auto& suite = user_counters_threads_suite();

    for (const auto& e : checked_runs(suite, "BM_Counters_kAvgIterationsRate"))
    {
        assert_near(e.counter("foo"), 1.0 * e.threads / e.its / e.t, 0.001);
        assert_near(e.counter("bar"), 2.0 * e.threads / e.its / e.t, 0.001);
    }
}

}  // namespace ib::bench::test
