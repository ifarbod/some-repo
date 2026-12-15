// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/skip_with_error_test.cc to the ib standard library (no STL). The
// benchmarks take their time on clocks that only they move. The message for a benchmark that never ran names
// the functions of this port. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// what a benchmark is expected to report
struct SkipCase
{
    Str name;
    bool error_occurred;
    Str error_message;
};

// MARK: the benchmarks

static void bm_error_no_running(State& state)
{
    state.skip_with_error("error message");
}

static void bm_error_before_running(State& state)
{
    state.skip_with_error("error message");
    while (state.keep_running())
    {
        ib::assert_(false, "a benchmark that failed before its loop does not enter it");
    }
}

static void bm_error_before_running_batch(State& state)
{
    state.skip_with_error("error message");
    while (state.keep_running_batch(17))
    {
        ib::assert_(false, "a benchmark that failed before its loop does not enter it");
    }
}

static void bm_error_before_running_range_for(State& state)
{
    state.skip_with_error("error message");
    for (auto _ : state)
    {
        ib::assert_(false, "a benchmark that failed before its loop does not enter it");
    }
}

static void bm_error_during_running(State& state)
{
    auto first_iter = true;
    while (state.keep_running())
    {
        if (state.range(0) == 1 && state.thread_index() <= (state.threads() / 2))
        {
            ib::assert_(first_iter, "the loop ends at the check that follows the error");
            first_iter = false;
            state.skip_with_error("error message");
        }
        else
        {
            state.pause_timing();
            state.resume_timing();

            // upstream's loop lives off the time the two calls take
            golden::spend_iteration();
        }
    }
}

static void bm_error_during_running_ranged_for(State& state)
{
    ib::assert_(state.max_iterations() > 3, "test requires at least a few iterations");
    auto first_iter = true;

    // NOTE: Users should not write the for loop explicitly.
    for (auto it = state.begin(), end = state.end(); it != end; ++it)
    {
        if (state.range(0) == 1)
        {
            ib::assert_(first_iter, "the loop is left after the error");
            first_iter = false;
            state.skip_with_error("error message");

            // Test the unfortunate but documented behavior that the ranged-for loop doesn't automatically
            // terminate when skip_with_error is set.
            ib::assert_(++it != end, "the ranged-for loop goes on after an error");
            break;  // Required behavior
        }
    }
}

static void bm_error_after_running(State& state)
{
    for (auto _ : state)
    {
        auto iterations = f64(state.iterations()) * f64(state.iterations());
        bench::do_not_optimize(iterations);
        golden::spend_iteration();
    }
    if (state.thread_index() <= (state.threads() / 2))
    {
        state.skip_with_error("error message");
    }
}

static void bm_error_while_paused(State& state)
{
    auto first_iter = true;
    while (state.keep_running())
    {
        if (state.range(0) == 1 && state.thread_index() <= (state.threads() / 2))
        {
            ib::assert_(first_iter, "the loop ends at the check that follows the error");
            first_iter = false;
            state.pause_timing();
            state.skip_with_error("error message");
        }
        else
        {
            state.pause_timing();
            state.resume_timing();
            golden::spend_iteration();
        }
    }
}

static void bm_malformed(State& /*unused*/)
{
    // NOTE: empty body wanted. Nothing else.
}

static constexpr Str DID_NOT_RUN =
    "The benchmark didn't run, nor was it explicitly skipped. Please call `State::skip` or "
    "`State::skip_with_error` in your benchmark as appropriate.";

static void run_skip_with_error(golden::Suite& suite)
{
    auto& reg = suite.reg;
    reg.add("BM_error_no_running", bm_error_no_running);
    reg.add("BM_error_before_running", bm_error_before_running);
    reg.add("BM_error_before_running_batch", bm_error_before_running_batch);
    reg.add("BM_error_before_running_range_for", bm_error_before_running_range_for);
    reg.add("BM_error_during_running", bm_error_during_running).arg(1).arg(2).thread_range(1, 8);
    reg.add("BM_error_during_running_ranged_for", bm_error_during_running_ranged_for).arg(1).arg(2).iterations(5);
    reg.add("BM_error_after_running", bm_error_after_running).thread_range(1, 8);
    reg.add("BM_error_while_paused", bm_error_while_paused).arg(1).arg(2).thread_range(1, 8);
    reg.add("BM_malformed", bm_malformed);

    suite.run();
}

static auto skip_with_error_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{};
    static const auto ran = (run_skip_with_error(suite), true);
    static_cast<void>(ran);
    return suite;
}

// MARK: the tests

static constexpr SkipCase SKIP_CASES[] = {
    {"BM_error_no_running", true, "error message"},
    {"BM_error_before_running", true, "error message"},
    {"BM_error_before_running_batch", true, "error message"},
    {"BM_error_before_running_range_for", true, "error message"},
    {"BM_error_during_running/1/threads:1", true, "error message"},
    {"BM_error_during_running/1/threads:2", true, "error message"},
    {"BM_error_during_running/1/threads:4", true, "error message"},
    {"BM_error_during_running/1/threads:8", true, "error message"},
    {"BM_error_during_running/2/threads:1", false, ""},
    {"BM_error_during_running/2/threads:2", false, ""},
    {"BM_error_during_running/2/threads:4", false, ""},
    {"BM_error_during_running/2/threads:8", false, ""},
    {"BM_error_during_running_ranged_for/1/iterations:5", true, "error message"},
    {"BM_error_during_running_ranged_for/2/iterations:5", false, ""},
    {"BM_error_after_running/threads:1", true, "error message"},
    {"BM_error_after_running/threads:2", true, "error message"},
    {"BM_error_after_running/threads:4", true, "error message"},
    {"BM_error_after_running/threads:8", true, "error message"},
    {"BM_error_while_paused/1/threads:1", true, "error message"},
    {"BM_error_while_paused/1/threads:2", true, "error message"},
    {"BM_error_while_paused/1/threads:4", true, "error message"},
    {"BM_error_while_paused/1/threads:8", true, "error message"},
    {"BM_error_while_paused/2/threads:1", false, ""},
    {"BM_error_while_paused/2/threads:2", false, ""},
    {"BM_error_while_paused/2/threads:4", false, ""},
    {"BM_error_while_paused/2/threads:8", false, ""},
    {"BM_malformed", true, DID_NOT_RUN},
};

IB_TEST(skip_with_error_registers_what_upstream_registers)
{
    // the names of the cases are the ones upstream's test lists
    auto names = Vec<Str>{};
    for (const auto& expected : SKIP_CASES)
    {
        names.push(expected.name);
    }
    skip_with_error_suite().expect_upstream_names(names.as_slice());
}

IB_TEST(skip_with_error_reports_every_benchmark_as_it_ended)
{
    const auto& suite = skip_with_error_suite();

    const auto expected = Slice<const SkipCase>{SKIP_CASES};
    for (auto i = usize{0}; i < cmp::min(suite.runs.len(), expected.len()); ++i)
    {
        const auto& run = suite.runs[i];
        const auto& want = expected[i];

        ib::assert_(run.benchmark_name() == want.name, "expected `{}`, got `{}`", want.name, run.benchmark_name());
        ib::assert_((run.skipped == Skipped::WithError) == want.error_occurred, "`{}` {}", want.name,
            want.error_occurred ? "fails" : "does not fail");
        ib::assert_(run.skip_message == want.error_message, "`{}` says `{}`, not `{}`", want.name, run.skip_message,
            want.error_message);
        if (!want.error_occurred)
        {
            ib::assert_(run.iterations != 0, "`{}` ran", want.name);
        }
    }
    ib::assert_eq(suite.runs.len(), expected.len());
}

IB_TEST(skip_with_error_run_that_goes_on_is_reported_in_full)
{
    const auto& suite = skip_with_error_suite();

    // The benchmarks that pause and resume without failing lose nothing by it: an iteration is what it spends.
    ib::assert_eq(
        suite.find("BM_error_during_running/2/threads:1").get_adjusted_cpu_time(), golden::ITERATION_TIME * 1e9);
    ib::assert_eq(
        suite.find("BM_error_while_paused/2/threads:1").get_adjusted_cpu_time(), golden::ITERATION_TIME * 1e9);

    // with a given count and nothing to spend, the five iterations take no time at all
    const auto& ranged = suite.find("BM_error_during_running_ranged_for/2/iterations:5");
    ib::assert_eq(ranged.iterations, IterationCount{5});
    ib::assert_eq(ranged.real_accumulated_time, 0.0);
}

}  // namespace ib::bench::test
