// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/user_counters_tabular_test.cc to the ib standard library (no
// STL). The benchmarks take their time on clocks that only they move, one for every thread. Upstream matches
// every line of the three reports with a regular expression; here the reports are compared with the text
// upstream prints for the same results. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// GOLDEN_USER_COUNTERS_TABULAR_CONSOLE, GOLDEN_USER_COUNTERS_TABULAR_JSON, GOLDEN_USER_COUNTERS_TABULAR_CSV
#include "ib/bench/golden/user_counters_tabular_golden.inc"

// MARK: tabular counters output

static void bm_counters_tabular(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("Foo", 1.0, Counter::AVG_THREADS);
    state.set_counter("Bar", 2.0, Counter::AVG_THREADS);
    state.set_counter("Baz", 4.0, Counter::AVG_THREADS);
    state.set_counter("Bat", 8.0, Counter::AVG_THREADS);
    state.set_counter("Frob", 16.0, Counter::AVG_THREADS);
    state.set_counter("Lob", 32.0, Counter::AVG_THREADS);
}

// MARK: tabular+rate counters output

static void bm_counter_rates_tabular(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("Foo", 1.0, Counter::AVG_THREADS_RATE);
    state.set_counter("Bar", 2.0, Counter::AVG_THREADS_RATE);
    state.set_counter("Baz", 4.0, Counter::AVG_THREADS_RATE);
    state.set_counter("Bat", 8.0, Counter::AVG_THREADS_RATE);
    state.set_counter("Frob", 16.0, Counter::AVG_THREADS_RATE);
    state.set_counter("Lob", 32.0, Counter::AVG_THREADS_RATE);
}

// MARK: tabular counters output, with other sets of counters

// set only some of the counters
static void bm_counter_set0_tabular(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("Foo", 10.0, Counter::AVG_THREADS);
    state.set_counter("Bar", 20.0, Counter::AVG_THREADS);
    state.set_counter("Baz", 40.0, Counter::AVG_THREADS);
}

// again
static void bm_counter_set1_tabular(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("Foo", 15.0, Counter::AVG_THREADS);
    state.set_counter("Bar", 25.0, Counter::AVG_THREADS);
    state.set_counter("Baz", 45.0, Counter::AVG_THREADS);
}

// set only some of the counters, different set now
static void bm_counter_set2_tabular(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("Foo", 10.0, Counter::AVG_THREADS);
    state.set_counter("Bat", 30.0, Counter::AVG_THREADS);
    state.set_counter("Baz", 40.0, Counter::AVG_THREADS);
}

// Registers the benchmarks in upstream's order and runs them as upstream's test is run, with
// `--benchmark_counters_tabular=true --benchmark_min_time=0.2s`.
static void run_user_counters_tabular(golden::Suite& suite)
{
    suite.reg.add("BM_Counters_Tabular", bm_counters_tabular).thread_range(1, 2).repeats(2);
    suite.reg.add("BM_CounterRates_Tabular", bm_counter_rates_tabular).thread_range(1, 16);
    suite.reg.add("BM_CounterSet0_Tabular", bm_counter_set0_tabular).thread_range(1, 16);
    suite.reg.add("BM_CounterSet1_Tabular", bm_counter_set1_tabular).thread_range(1, 16);
    suite.reg.add("BM_CounterSet2_Tabular", bm_counter_set2_tabular).thread_range(1, 16);

    const Str args[] = {"--benchmark_counters_tabular=true", "--benchmark_min_time=0.2s"};
    suite.options = bench::parse_options(args).unwrap_unchecked();
    suite.run();
}

// The suite after its run. It runs once, for all the tests of this file: they only read what it reported.
static auto user_counters_tabular_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{"user_counters_tabular"};
    static const auto ran = (run_user_counters_tabular(suite), true);
    static_cast<void>(ran);
    return suite;
}

// MARK: helpers for the checks

// the value the report `e` has for the counter `name`
static auto tabular_counter(const Run& e, Str name, ib::test::Loc loc = ib::test::Loc::current()) -> f64
{
    const auto counter = e.counters.find(name);
    ib::assert_(counter.is_some(), "`{}` reports a counter called `{}` (from {})", e.benchmark_name(), name, loc);
    return counter->value;
}

// the reports of the repetitions of the benchmark `function`, not of their aggregates
static auto tabular_runs(const golden::Suite& suite, Str function, usize expected,
    ib::test::Loc loc = ib::test::Loc::current()) -> Vec<const Run*>
{
    auto res = Vec<const Run*>{};
    for (const auto& run : suite.runs)
    {
        if (run.run_name.function_name == function && run.run_type == Run::RunType::Iteration)
        {
            res.push(&run);
        }
    }
    ib::assert_eq(res.len(), expected, loc);
    return res;
}

// MARK: the reports

IB_TEST(user_counters_tabular_output)
{
    const auto& suite = user_counters_tabular_suite();

    suite.expect(
        GOLDEN_USER_COUNTERS_TABULAR_CONSOLE, GOLDEN_USER_COUNTERS_TABULAR_JSON, GOLDEN_USER_COUNTERS_TABULAR_CSV);
}

IB_TEST(user_counters_tabular_header_follows_the_counters)
{
    const auto& suite = user_counters_tabular_suite();

    // A table has a column for every counter, so a benchmark with other counters starts a new one. Upstream's
    // test expects three headers: for the six counters of the first two benchmarks, for the three of the next
    // two, which have the same ones, and for the three of the last.
    auto headers = usize{0};
    auto rest = suite.console_out.as_str();
    while (const auto pos = rest.find("\nBenchmark "))
    {
        headers += 1;
        rest = rest[{*pos + 1, $}];
    }
    ib::assert_eq(headers, 3U);

    ib::assert_(
        suite.console_out.contains(" Iterations        Bar        Bat        Baz        Foo       Frob        Lob\n"),
        "the six counters are columns in the order of their names: {}", suite.console_out);
    ib::assert_(suite.console_out.contains(" Iterations        Bar        Baz        Foo\n"),
        "then the three of the first set: {}", suite.console_out);
    ib::assert_(suite.console_out.contains(" Iterations        Bat        Baz        Foo\n"),
        "then the three of the other set: {}", suite.console_out);
}

// MARK: the values, as upstream checks them

IB_TEST(user_counters_tabular_values)
{
    const auto& suite = user_counters_tabular_suite();

    // two repetitions on one thread and two on two
    for (const auto* e : tabular_runs(suite, "BM_Counters_Tabular", 4))
    {
        ib::assert_eq(tabular_counter(*e, "Foo"), 1.0);
        ib::assert_eq(tabular_counter(*e, "Bar"), 2.0);
        ib::assert_eq(tabular_counter(*e, "Baz"), 4.0);
        ib::assert_eq(tabular_counter(*e, "Bat"), 8.0);
        ib::assert_eq(tabular_counter(*e, "Frob"), 16.0);
        ib::assert_eq(tabular_counter(*e, "Lob"), 32.0);
    }
}

IB_TEST(user_counters_tabular_rates)
{
    const auto& suite = user_counters_tabular_suite();

    // on 1, 2, 4, 8 and 16 threads
    for (const auto* e : tabular_runs(suite, "BM_CounterRates_Tabular", 5))
    {
        // the CPU time of one thread
        const auto t = e->cpu_accumulated_time / f64(e->threads);
        ib::assert_eq(tabular_counter(*e, "Foo"), 1.0 / t);
        ib::assert_eq(tabular_counter(*e, "Bar"), 2.0 / t);
        ib::assert_eq(tabular_counter(*e, "Baz"), 4.0 / t);
        ib::assert_eq(tabular_counter(*e, "Bat"), 8.0 / t);
        ib::assert_eq(tabular_counter(*e, "Frob"), 16.0 / t);
        ib::assert_eq(tabular_counter(*e, "Lob"), 32.0 / t);
    }
}

IB_TEST(user_counters_tabular_sets)
{
    const auto& suite = user_counters_tabular_suite();

    for (const auto* e : tabular_runs(suite, "BM_CounterSet0_Tabular", 5))
    {
        ib::assert_eq(e->counters.len(), 3U);
        ib::assert_eq(tabular_counter(*e, "Foo"), 10.0);
        ib::assert_eq(tabular_counter(*e, "Bar"), 20.0);
        ib::assert_eq(tabular_counter(*e, "Baz"), 40.0);
    }
    for (const auto* e : tabular_runs(suite, "BM_CounterSet1_Tabular", 5))
    {
        ib::assert_eq(e->counters.len(), 3U);
        ib::assert_eq(tabular_counter(*e, "Foo"), 15.0);
        ib::assert_eq(tabular_counter(*e, "Bar"), 25.0);
        ib::assert_eq(tabular_counter(*e, "Baz"), 45.0);
    }
    for (const auto* e : tabular_runs(suite, "BM_CounterSet2_Tabular", 5))
    {
        ib::assert_eq(e->counters.len(), 3U);
        ib::assert_eq(tabular_counter(*e, "Foo"), 10.0);
        ib::assert_eq(tabular_counter(*e, "Bat"), 30.0);
        ib::assert_eq(tabular_counter(*e, "Baz"), 40.0);
    }
}

}  // namespace ib::bench::test
