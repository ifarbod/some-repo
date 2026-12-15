// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/user_counters_test.cc to the ib standard library (no STL). The
// benchmarks take their time on a clock that only they move. Upstream matches every line of the three reports
// with a regular expression; here the reports are compared with the text upstream prints for the same results.
// See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// GOLDEN_USER_COUNTERS_CONSOLE, GOLDEN_USER_COUNTERS_JSON, GOLDEN_USER_COUNTERS_CSV
#include "ib/bench/golden/user_counters_golden.inc"

// MARK: the benchmarks

static void bm_counters_simple(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0);
    state.set_counter("bar", 2.0 * f64(state.iterations()));
}

// how many times the benchmark below was called
static auto num_calls1() -> i32&
{
    static auto calls = 0;
    return calls;
}

static void bm_counters_with_bytes_and_items_p_sec(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    num_calls1() += 1;
    state.set_counter("foo", 1.0);
    state.set_counter("bar", f64(num_calls1()));
    state.set_bytes_processed(364);
    state.set_items_processed(150);
}

static void bm_counters_rate(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::IS_RATE);
    state.set_counter("bar", 2.0, Counter::IS_RATE);
}

static void bm_invert(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 0.0001, Counter::INVERT);
    state.set_counter("bar", 10000.0, Counter::INVERT);
}

static void bm_counters_inverted_rate(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::IS_RATE | Counter::INVERT);
    state.set_counter("bar", 8192.0, Counter::IS_RATE | Counter::INVERT);
}

static void bm_counters_iteration_invariant(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::IS_ITERATION_INVARIANT);
    state.set_counter("bar", 2.0, Counter::IS_ITERATION_INVARIANT);
}

static void bm_counters_k_is_iteration_invariant_rate(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::IS_ITERATION_INVARIANT_RATE);
    state.set_counter("bar", 2.0, Counter::IS_RATE | Counter::IS_ITERATION_INVARIANT);
}

static void bm_counters_avg_iterations(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::AVG_ITERATIONS);
    state.set_counter("bar", 2.0, Counter::AVG_ITERATIONS);
}

static void bm_counters_k_avg_iterations_rate(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.0, Counter::AVG_ITERATIONS_RATE);
    state.set_counter("bar", 2.0, Counter::IS_RATE | Counter::AVG_ITERATIONS);
}

static void bm_counters_k_stringify_exponent(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("foo", 1.2345e-4, Counter::STRINGIFY_EXPONENT);
    state.set_counter("bar", 2.3456e4, Counter::STRINGIFY_EXPONENT | Counter::IS_RATE);
}

// Registers the benchmarks in upstream's order and runs them as upstream's test is run, with
// `--benchmark_min_time=0.2s`. Upstream has three more between the fifth and the sixth, which run on up to
// eight threads; they are ported with the multi-threaded runner.
static void run_user_counters(golden::Suite& suite)
{
    num_calls1() = 0;

    suite.reg.add("BM_Counters_Simple", bm_counters_simple);
    suite.reg.add("BM_Counters_WithBytesAndItemsPSec", bm_counters_with_bytes_and_items_p_sec);
    suite.reg.add("BM_Counters_Rate", bm_counters_rate);
    suite.reg.add("BM_Invert", bm_invert);
    suite.reg.add("BM_Counters_InvertedRate", bm_counters_inverted_rate);
    suite.reg.add("BM_Counters_IterationInvariant", bm_counters_iteration_invariant);
    suite.reg.add("BM_Counters_kIsIterationInvariantRate", bm_counters_k_is_iteration_invariant_rate);
    suite.reg.add("BM_Counters_AvgIterations", bm_counters_avg_iterations);
    suite.reg.add("BM_Counters_kAvgIterationsRate", bm_counters_k_avg_iterations_rate);
    suite.reg.add("BM_Counters_kStringifyExponent", bm_counters_k_stringify_exponent);

    const Str args[] = {"--benchmark_min_time=0.2s"};
    suite.options = bench::parse_options(args).unwrap_unchecked();
    suite.run();
}

// MARK: helpers for the checks

// the value the report `e` has for the counter `name`
static auto counter_of(const Run& e, Str name, ib::test::Loc loc = ib::test::Loc::current()) -> f64
{
    const auto counter = e.counters.find(name);
    ib::assert_(counter.is_some(), "`{}` reports a counter called `{}` (from {})", e.benchmark_name(), name, loc);
    return counter->value;
}

// whether `actual` is `expected` to within the fraction `eps` of it, which is how upstream's checks compare
static void assert_close(f64 actual, f64 expected, f64 eps, ib::test::Loc loc = ib::test::Loc::current())
{
    const auto diff = actual > expected ? actual - expected : expected - actual;
    const auto scale = expected < 0.0 ? -expected : expected;
    ib::assert_(diff <= eps * scale, "{} is not within {} of {} (from {})", actual, eps, expected, loc);
}

// MARK: the reports

IB_TEST(user_counters_output)
{
    auto suite = golden::Suite{"user_counters"};
    run_user_counters(suite);

    // at 1/1024 s an iteration and a fifth of a second to fill, the runner tries 1, 10 and 100 iterations and
    // settles on 287: every benchmark is called four times
    ib::assert_eq(suite.runs.len(), 10U);
    ib::assert_eq(suite.find("BM_Counters_Simple").iterations, IterationCount{287});
    ib::assert_eq(num_calls1(), 4);

    suite.expect(GOLDEN_USER_COUNTERS_CONSOLE, GOLDEN_USER_COUNTERS_JSON, GOLDEN_USER_COUNTERS_CSV);
}

// MARK: the values, as upstream checks them

IB_TEST(user_counters_simple)
{
    auto suite = golden::Suite{"user_counters"};
    run_user_counters(suite);

    const auto& e = suite.find("BM_Counters_Simple");
    const auto its = f64(e.iterations);
    ib::assert_eq(counter_of(e, "foo"), 1.0);

    // check that the value of bar is within 0.1% of the expected value
    assert_close(counter_of(e, "bar"), 2.0 * its, 0.001);
}

IB_TEST(user_counters_with_bytes_and_items_p_sec)
{
    auto suite = golden::Suite{"user_counters"};
    run_user_counters(suite);

    const auto& e = suite.find("BM_Counters_WithBytesAndItemsPSec");

    // this (and not real time) is the time used
    const auto t = e.cpu_accumulated_time;
    ib::assert_eq(counter_of(e, "foo"), 1.0);
    ib::assert_eq(counter_of(e, "bar"), f64(num_calls1()));

    // check that the values are within 0.1% of the expected values
    assert_close(counter_of(e, "bytes_per_second"), 364.0 / t, 0.001);
    assert_close(counter_of(e, "items_per_second"), 150.0 / t, 0.001);
}

IB_TEST(user_counters_rate)
{
    auto suite = golden::Suite{"user_counters"};
    run_user_counters(suite);

    const auto& e = suite.find("BM_Counters_Rate");
    const auto t = e.cpu_accumulated_time;
    assert_close(counter_of(e, "foo"), 1.0 / t, 0.001);
    assert_close(counter_of(e, "bar"), 2.0 / t, 0.001);
}

IB_TEST(user_counters_invert)
{
    auto suite = golden::Suite{"user_counters"};
    run_user_counters(suite);

    const auto& e = suite.find("BM_Invert");
    assert_close(counter_of(e, "foo"), 10000.0, 0.0001);
    assert_close(counter_of(e, "bar"), 0.0001, 0.0001);
}

IB_TEST(user_counters_inverted_rate)
{
    auto suite = golden::Suite{"user_counters"};
    run_user_counters(suite);

    const auto& e = suite.find("BM_Counters_InvertedRate");
    const auto t = e.cpu_accumulated_time;
    assert_close(counter_of(e, "foo"), t, 0.001);
    assert_close(counter_of(e, "bar"), t / 8192.0, 0.001);
}

IB_TEST(user_counters_iteration_invariant)
{
    auto suite = golden::Suite{"user_counters"};
    run_user_counters(suite);

    const auto& e = suite.find("BM_Counters_IterationInvariant");
    const auto its = f64(e.iterations);
    assert_close(counter_of(e, "foo"), its, 0.001);
    assert_close(counter_of(e, "bar"), 2.0 * its, 0.001);
}

IB_TEST(user_counters_is_iteration_invariant_rate)
{
    auto suite = golden::Suite{"user_counters"};
    run_user_counters(suite);

    const auto& e = suite.find("BM_Counters_kIsIterationInvariantRate");
    const auto its = f64(e.iterations);
    const auto t = e.cpu_accumulated_time;
    assert_close(counter_of(e, "foo"), its * 1.0 / t, 0.001);
    assert_close(counter_of(e, "bar"), its * 2.0 / t, 0.001);
}

IB_TEST(user_counters_avg_iterations)
{
    auto suite = golden::Suite{"user_counters"};
    run_user_counters(suite);

    const auto& e = suite.find("BM_Counters_AvgIterations");
    const auto its = f64(e.iterations);
    assert_close(counter_of(e, "foo"), 1.0 / its, 0.001);
    assert_close(counter_of(e, "bar"), 2.0 / its, 0.001);
}

IB_TEST(user_counters_avg_iterations_rate)
{
    auto suite = golden::Suite{"user_counters"};
    run_user_counters(suite);

    const auto& e = suite.find("BM_Counters_kAvgIterationsRate");
    const auto its = f64(e.iterations);
    const auto t = e.cpu_accumulated_time;
    assert_close(counter_of(e, "foo"), 1.0 / its / t, 0.001);
    assert_close(counter_of(e, "bar"), 2.0 / its / t, 0.001);
}

IB_TEST(user_counters_stringify_exponent)
{
    auto suite = golden::Suite{"user_counters"};
    run_user_counters(suite);

    const auto& e = suite.find("BM_Counters_kStringifyExponent");
    const auto t = e.cpu_accumulated_time;
    assert_close(counter_of(e, "foo"), 1.2345e-4, 0.001);
    assert_close(counter_of(e, "bar"), 2.3456e4 / t, 0.001);
}

}  // namespace ib::bench::test
