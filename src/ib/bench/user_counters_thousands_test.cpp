// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/user_counters_thousands_test.cc to the ib standard library (no
// STL). The benchmark takes its time on a clock that only it moves. Upstream matches every line of the three
// reports with a regular expression; here the reports are compared with the text upstream prints for the same
// results. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// GOLDEN_USER_COUNTERS_THOUSANDS_CONSOLE, GOLDEN_USER_COUNTERS_THOUSANDS_JSON, GOLDEN_USER_COUNTERS_THOUSANDS_CSV
#include "ib/bench/golden/user_counters_thousands_golden.inc"

// MARK: thousands customisation

static void bm_counters_thousands(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_counter("t0_1000000DefaultBase", 1000 * 1000, Counter::DEFAULTS);
    state.set_counter("t1_1000000Base1000", 1000 * 1000, Counter::DEFAULTS, Counter::OneK::Is1000);
    state.set_counter("t2_1000000Base1024", 1000 * 1000, Counter::DEFAULTS, Counter::OneK::Is1024);
    state.set_counter("t3_1048576Base1000", 1024 * 1024, Counter::DEFAULTS, Counter::OneK::Is1000);
    state.set_counter("t4_1048576Base1024", 1024 * 1024, Counter::DEFAULTS, Counter::OneK::Is1024);
}

// Runs the benchmark as upstream's test is run, with `--benchmark_min_time=0.01s`.
static void run_user_counters_thousands(golden::Suite& suite)
{
    suite.reg.add("BM_Counters_Thousands", bm_counters_thousands).repeats(2);

    const Str args[] = {"--benchmark_min_time=0.01s"};
    suite.options = bench::parse_options(args).unwrap_unchecked();
    suite.run();
}

// The suite after its run. It runs once, for all the tests of this file: they only read what it reported.
static auto user_counters_thousands_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{"user_counters_thousands"};
    static const auto ran = (run_user_counters_thousands(suite), true);
    static_cast<void>(ran);
    return suite;
}

IB_TEST(user_counters_thousands_output)
{
    const auto& suite = user_counters_thousands_suite();

    // Two repetitions and the aggregates over them. Upstream has four aggregates, this port has the minimum and
    // the maximum on top: to the oracle they are statistics the benchmark added.
    ib::assert_eq(suite.count("BM_Counters_Thousands/repeats:2"), 2U);
    ib::assert_eq(suite.runs.len(), 8U);

    suite.expect(GOLDEN_USER_COUNTERS_THOUSANDS_CONSOLE, GOLDEN_USER_COUNTERS_THOUSANDS_JSON,
        GOLDEN_USER_COUNTERS_THOUSANDS_CSV);
}

IB_TEST(user_counters_thousands_values)
{
    const auto& suite = user_counters_thousands_suite();

    // do not check the aggregates!
    for (const auto& e : suite.runs)
    {
        if (e.run_type != Run::RunType::Iteration)
        {
            continue;
        }
        ib::assert_eq(e.benchmark_name(), Str{"BM_Counters_Thousands/repeats:2"});

        // what "k" means changes how a value is written, never the value
        ib::assert_eq(e.counters.find("t0_1000000DefaultBase")->value, 1000.0 * 1000.0);
        ib::assert_eq(e.counters.find("t1_1000000Base1000")->value, 1000.0 * 1000.0);
        ib::assert_eq(e.counters.find("t2_1000000Base1024")->value, 1000.0 * 1000.0);
        ib::assert_eq(e.counters.find("t3_1048576Base1000")->value, 1024.0 * 1024.0);
        ib::assert_eq(e.counters.find("t4_1048576Base1024")->value, 1024.0 * 1024.0);
    }
}

IB_TEST(user_counters_thousands_are_written_in_their_base)
{
    const auto& suite = user_counters_thousands_suite();

    // the line upstream's test expects for a repetition, with the digit it leaves open settled: 10^6 / 1024 is
    // 976.5625, which rounds to the even 976.562
    ib::assert_(
        suite.console_out.contains("t0_1000000DefaultBase=1M t1_1000000Base1000=1M t2_1000000Base1024=976.562Ki "
                                   "t3_1048576Base1000=1.04858M t4_1048576Base1024=1Mi\n"),
        "the counters of a repetition: {}", suite.console_out);

    // every repetition reported the same, so nothing deviates
    ib::assert_(suite.console_out.contains("t0_1000000DefaultBase=0 t1_1000000Base1000=0 t2_1000000Base1024=0 "
                                           "t3_1048576Base1000=0 t4_1048576Base1024=0\n"),
        "the counters of the standard deviation: {}", suite.console_out);
}

}  // namespace ib::bench::test
