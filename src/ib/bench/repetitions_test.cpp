// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/repetitions_test.cc to the ib standard library (no STL). The
// benchmarks take their time on clocks that only they move. Upstream matches every line of the three reports
// with a regular expression; here the reports are compared with the text upstream prints for the same results.
// See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// GOLDEN_REPETITIONS_CONSOLE, GOLDEN_REPETITIONS_JSON, GOLDEN_REPETITIONS_CSV
#include "ib/bench/golden/repetitions_golden.inc"

// MARK: basic output

static void bm_explicit_repetitions(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

static void bm_implicit_repetitions(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

// MARK: skipped repetitions

static void bm_skipped_first_repetition(State& state)
{
    static auto repetition_index = 0;
    if (repetition_index++ == 0)
    {
        state.skip_with_error("skipped first repetition");
        return;
    }
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

// Runs the benchmarks as upstream's test is run, with `--benchmark_min_time=0.01s --benchmark_repetitions=3`.
static void run_repetitions(golden::Suite& suite)
{
    suite.reg.add("BM_ExplicitRepetitions", bm_explicit_repetitions).repeats(2);
    suite.reg.add("BM_ImplicitRepetitions", bm_implicit_repetitions);
    suite.reg.add("BM_SkippedFirstRepetition", bm_skipped_first_repetition).repeats(3);

    const Str args[] = {"--benchmark_min_time=0.01s", "--benchmark_repetitions=3"};
    suite.options = bench::parse_options(args).unwrap_unchecked();
    suite.run();
}

// The suite after its run. It runs once, for all the tests of this file: they only read what it reported.
static auto repetitions_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{"repetitions"};
    static const auto ran = (run_repetitions(suite), true);
    static_cast<void>(ran);
    return suite;
}

IB_TEST(repetitions_output_matches_upstream)
{
    repetitions_suite().expect(GOLDEN_REPETITIONS_CONSOLE, GOLDEN_REPETITIONS_JSON, GOLDEN_REPETITIONS_CSV);
}

IB_TEST(repetitions_register_what_upstream_registers)
{
    // The names upstream's test expects in its reports. The repetitions of the flag are not part of a name.
    const Str expected[] = {
        "BM_ExplicitRepetitions/repeats:2",
        "BM_ImplicitRepetitions",
        "BM_SkippedFirstRepetition/repeats:3",
    };
    repetitions_suite().expect_upstream_names(expected);
}

IB_TEST(repetitions_of_the_benchmark_go_before_the_flag)
{
    const auto& suite = repetitions_suite();

    // the benchmark says two, whatever the command line says
    ib::assert_eq(suite.count("BM_ExplicitRepetitions/repeats:2"), 2U);
    ib::assert_eq(suite.find("BM_ExplicitRepetitions/repeats:2").repetitions, i64{2});

    // a benchmark that says nothing is repeated as often as the command line says
    ib::assert_eq(suite.count("BM_ImplicitRepetitions"), 3U);
    ib::assert_eq(suite.find("BM_ImplicitRepetitions").repetitions, i64{3});

    // Every repetition has the iteration count the first one settled on. The aggregates count repetitions.
    for (const auto& run : suite.runs)
    {
        const auto name = run.benchmark_name();
        if (name == "BM_ExplicitRepetitions/repeats:2" || name == "BM_ImplicitRepetitions")
        {
            ib::assert_eq(run.iterations, IterationCount{14});
            ib::assert_eq(run.real_accumulated_time, 14.0 * golden::ITERATION_TIME);
        }
    }
    ib::assert_eq(suite.find("BM_ExplicitRepetitions/repeats:2_mean").iterations, IterationCount{2});
    ib::assert_eq(suite.find("BM_ImplicitRepetitions_mean").iterations, IterationCount{3});
    ib::assert_eq(suite.find("BM_ImplicitRepetitions_median").get_adjusted_real_time(), 1e9 / 1024.0);
    ib::assert_eq(suite.find("BM_ImplicitRepetitions_stddev").get_adjusted_real_time(), 0.0);
}

IB_TEST(repetitions_skipped_first_repetition)
{
    const auto& suite = repetitions_suite();

    // three reports: the failure, and two repetitions that ran
    auto reps = Vec<const Run*>{};
    for (const auto& run : suite.runs)
    {
        if (run.benchmark_name() == "BM_SkippedFirstRepetition/repeats:3")
        {
            reps.push(&run);
        }
    }
    ib::assert_eq(reps.len(), 3U);
    ib::assert_(reps[0]->skipped == Skipped::WithError, "the first repetition failed");
    ib::assert_eq(reps[0]->skip_message, Str{"skipped first repetition"});

    // The iteration count is settled in the first repetition, which ended at its first run of one iteration.
    // The other two are held to that, as they are in upstream.
    ib::assert_(reps[1]->skipped == Skipped::No && reps[2]->skipped == Skipped::No, "the other two ran");
    ib::assert_eq(reps[1]->iterations, IterationCount{1});
    ib::assert_eq(reps[2]->iterations, IterationCount{1});

    // the aggregates are over the two that ran, which is what upstream's test expects of the mean
    const auto& mean = suite.find("BM_SkippedFirstRepetition/repeats:3_mean");
    ib::assert_eq(mean.iterations, IterationCount{2});
    ib::assert_eq(mean.repetitions, i64{3});
    ib::assert_eq(mean.get_adjusted_real_time(), 1e9 / 1024.0);

    ib::assert_(suite.console_out.contains("BM_SkippedFirstRepetition/repeats:3") &&
                    suite.console_out.contains("ERROR OCCURRED: 'skipped first repetition'\n"),
        "the console says what went wrong");
    ib::assert_(suite.csv_out.contains("\"BM_SkippedFirstRepetition/repeats:3_mean\",2,"),
        "the mean of the CSV report counts two repetitions");
}

}  // namespace ib::bench::test
