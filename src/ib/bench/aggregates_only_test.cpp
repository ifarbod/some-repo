// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/display_aggregates_only_test.cc and
// test/report_aggregates_only_test.cc to the ib standard library (no STL). The benchmark takes its time on a
// clock that only it moves. Upstream runs its program with --benchmark_out and reads the file back; here the
// JSON reporter of the file writes into a string. This port computes six aggregates where upstream computes
// four, so the counts are two higher. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// how often `pat` occurs in `haystack`: upstream's SubstrCnt
static auto substr_cnt(Str haystack, Str pat) -> usize
{
    if (pat.is_empty())
    {
        return 0;
    }
    auto count = usize{0};
    auto rest = haystack;
    while (const auto offset = rest.find(pat))
    {
        count += 1;
        rest = rest[{*offset + pat.len(), $}];
    }
    return count;
}

static void bm_summary_repeat(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

// Runs the suite as upstream's tests are run, with `--benchmark_min_time=0.01s`.
static void run_summary_repeat(golden::Suite& suite)
{
    const Str args[] = {"--benchmark_min_time=0.01s"};
    suite.options = bench::parse_options(args).unwrap_unchecked();
    suite.run();
}

IB_TEST(substr_cnt_counts_occurrences)
{
    ib::assert_eq(substr_cnt("abcabcab", "abc"), 2U);
    ib::assert_eq(substr_cnt("aaaa", "aa"), 2U);
    ib::assert_eq(substr_cnt("abc", ""), 0U);
    ib::assert_eq(substr_cnt("abc", "x"), 0U);
    ib::assert_eq(substr_cnt("", "x"), 0U);
}

// Ok this test is super ugly. We want to check what happens with the file reporter in the presence of
// display_aggregates_only(). We do not care about console output, the normal tests check that already.
IB_TEST(display_aggregates_only_leaves_the_file_alone)
{
    auto suite = golden::Suite{};
    suite.reg.add("BM_SummaryRepeat", bm_summary_repeat).repeats(3).display_aggregates_only();
    run_summary_repeat(suite);

    // the three repetitions, and the aggregates: upstream's four, and the minimum and the maximum
    const auto output = suite.file_out.as_str();
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3"), 3U + 4U + 2U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3\""), 3U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_mean\""), 1U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_median\""), 1U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_stddev\""), 1U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_cv\""), 1U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_min\""), 1U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_max\""), 1U);

    // the display has the aggregates and nothing else
    ib::assert_eq(suite.count("BM_SummaryRepeat/repeats:3"), 0U);
    ib::assert_eq(suite.runs.len(), 6U);
    ib::assert_eq(substr_cnt(suite.json_out.as_str(), "\"name\": \"BM_SummaryRepeat/repeats:3"), 6U);
}

// Ok this test is super ugly. We want to check what happens with the file reporter in the presence of
// report_aggregates_only(). We do not care about console output, the normal tests check that already.
IB_TEST(report_aggregates_only_holds_for_the_file_too)
{
    auto suite = golden::Suite{};
    suite.reg.add("BM_SummaryRepeat", bm_summary_repeat).repeats(3).report_aggregates_only();
    run_summary_repeat(suite);

    // only the aggregates
    const auto output = suite.file_out.as_str();
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3"), 4U + 2U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3\""), 0U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_mean\""), 1U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_median\""), 1U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_stddev\""), 1U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_cv\""), 1U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_min\""), 1U);
    ib::assert_eq(substr_cnt(output, "\"name\": \"BM_SummaryRepeat/repeats:3_max\""), 1U);

    // and on the display
    ib::assert_eq(suite.count("BM_SummaryRepeat/repeats:3"), 0U);
    ib::assert_eq(suite.runs.len(), 6U);
}

// The command line can ask for the same as the benchmark, for every benchmark of the run.
IB_TEST(aggregates_only_flags_do_what_the_benchmark_can_ask_for)
{
    {
        auto suite = golden::Suite{};
        suite.reg.add("BM_SummaryRepeat", bm_summary_repeat).repeats(3);

        const Str args[] = {"--benchmark_min_time=0.01s", "--benchmark_display_aggregates_only=true"};
        suite.options = bench::parse_options(args).unwrap_unchecked();
        suite.run();

        ib::assert_eq(suite.count("BM_SummaryRepeat/repeats:3"), 0U);
        ib::assert_eq(substr_cnt(suite.file_out.as_str(), "\"name\": \"BM_SummaryRepeat/repeats:3\""), 3U);
    }
    {
        auto suite = golden::Suite{};
        suite.reg.add("BM_SummaryRepeat", bm_summary_repeat).repeats(3);

        const Str args[] = {"--benchmark_min_time=0.01s", "--benchmark_report_aggregates_only=true"};
        suite.options = bench::parse_options(args).unwrap_unchecked();
        suite.run();

        ib::assert_eq(suite.count("BM_SummaryRepeat/repeats:3"), 0U);
        ib::assert_eq(substr_cnt(suite.file_out.as_str(), "\"name\": \"BM_SummaryRepeat/repeats:3\""), 0U);
        ib::assert_eq(substr_cnt(suite.file_out.as_str(), "\"name\": \"BM_SummaryRepeat/repeats:3_mean\""), 1U);
    }
}

}  // namespace ib::bench::test
