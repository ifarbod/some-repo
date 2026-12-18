// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/reporter_output_test.cc to the ib standard library (no STL). The
// benchmarks take their time on clocks that only they move. Upstream matches every line of the three reports
// with a regular expression; here the reports are compared with the text upstream prints for the same results.
// A manual iteration time is 2^-23 s, the power of two nearest to upstream's 150 ns, so that the times add up
// exactly. The benchmark that upstream has switched off, because its regular expressions cannot follow a field
// over several lines, is switched on. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// GOLDEN_REPORTER_OUTPUT_CONSOLE, GOLDEN_REPORTER_OUTPUT_JSON, GOLDEN_REPORTER_OUTPUT_CSV
#include "ib/bench/golden/reporter_output_golden.inc"

// what most of the benchmarks below are
static void bm_plain(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

// MARK: bytes per second output

static constexpr f64 MANUAL_ITERATION_TIME = 1.0 / 8388608.0;

static void bm_bytes_per_second(State& state)
{
    for (auto _ : state)
    {
        state.set_iteration_time(MANUAL_ITERATION_TIME);
    }
    state.set_bytes_processed(1);
}

// MARK: items per second output

static void bm_items_per_second(State& state)
{
    for (auto _ : state)
    {
        state.set_iteration_time(MANUAL_ITERATION_TIME);
    }
    state.set_items_processed(1);
}

// MARK: label output

static void bm_label(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
    state.set_label("some label");
}

// MARK: error output

static void bm_error(State& state)
{
    state.skip_with_error("message");
    for (auto _ : state)
    {
    }
}

// MARK: complexity output

static void bm_complexity_o1(State& state)
{
    for (auto _ : state)
    {
        // This test requires a non-zero CPU time to avoid divide-by-zero
        auto iterations = f64(state.iterations()) * f64(state.iterations());
        bench::do_not_optimize(iterations);
        golden::spend_iteration();
    }
    state.set_complexity_n(state.range(0));
}

// MARK: user-provided statistics

static auto user_statistics(Slice<const f64> v) -> f64
{
    return v[v.len() - 1];
}

static void bm_user_stats(State& state)
{
    for (auto _ : state)
    {
        state.set_iteration_time(MANUAL_ITERATION_TIME);
    }
}

// MARK: relative standard deviation statistics

static auto user_percent_statistics(Slice<const f64>) -> f64
{
    return 1. / 100.;
}

// MARK: StrEscape JSON

static void bm_json_format(State& state)
{
    state.skip_with_error("val\b\f\n\r\t\\\"with\"es,capes");
    for (auto _ : state)
    {
    }
}

// MARK: CsvEscape

static void bm_csv_format(State& state)
{
    state.skip_with_error("\"freedom\"");
    for (auto _ : state)
    {
    }
}

// Runs the benchmarks as upstream's test is run, with `--benchmark_min_time=0.01s`.
static void run_reporter_output(golden::Suite& suite)
{
    auto& reg = suite.reg;

    // basic output
    reg.add("BM_basic", bm_plain);

    reg.add("BM_bytes_per_second", bm_bytes_per_second).use_manual_time();
    reg.add("BM_items_per_second", bm_items_per_second).use_manual_time();
    reg.add("BM_label", bm_label);

    // time label output
    reg.add("BM_time_label_nanosecond", bm_plain).unit(TimeUnit::Nanosecond);
    reg.add("BM_time_label_microsecond", bm_plain).unit(TimeUnit::Microsecond);
    reg.add("BM_time_label_millisecond", bm_plain).unit(TimeUnit::Millisecond);
    reg.add("BM_time_label_second", bm_plain).unit(TimeUnit::Second);

    reg.add("BM_error", bm_error);

    // no arg name, arg name and arg names output
    reg.add("BM_no_arg_name", bm_plain).arg(3);
    reg.add("BM_arg_name", bm_plain).arg_name("first").arg(3);
    const Str names[] = {"first", "", "third"};
    reg.add("BM_arg_names", bm_plain).args(2, 5, 4).arg_names(names);

    // name output
    reg.add("BM_name", bm_plain).name("BM_custom_name");

    // big args output
    reg.add("BM_BigArgs", bm_plain).range_multiplier(2).range(i64{1} << 30U, i64{1} << 31U);

    reg.add("BM_Complexity_O1", bm_complexity_o1).range(1, 1 << 18).complexity(BigO::O1);

    // Aggregate output. Test that non-aggregate data is printed by default: need two repetitions min to be able
    // to output any aggregate output,
    reg.add("BM_Repeat", bm_plain).repeats(2);
    // but for two repetitions, mean and median is the same, so let's repeat..
    reg.add("BM_Repeat", bm_plain).repeats(3);
    // median differs between even/odd number of repetitions, so just to be sure
    reg.add("BM_Repeat", bm_plain).repeats(4);

    // Test that a non-repeated test still prints non-aggregate results even when only-aggregate reports have
    // been requested
    reg.add("BM_RepeatOnce", bm_plain).repeats(1).report_aggregates_only();

    // Test that non-aggregate data is not reported
    reg.add("BM_SummaryRepeat", bm_plain).repeats(3).report_aggregates_only();

    // Test that non-aggregate data is not displayed. Upstream notes that its test only looks at the display;
    // the file is looked at below.
    reg.add("BM_SummaryDisplay", bm_plain).repeats(2).display_aggregates_only();

    // Test repeats with custom time unit.
    reg.add("BM_RepeatTimeUnit", bm_plain).repeats(3).report_aggregates_only().unit(TimeUnit::Microsecond);

    // Check that a user-provided statistic is calculated, and is after the default ones. The empty string as
    // its name is intentional, it would sort before anything else.
    reg.add("BM_UserStats", bm_user_stats)
        .repeats(3)
        .iterations(5)
        .use_manual_time()
        .compute_statistics("", user_statistics);

    reg.add("BM_UserPercentStats", bm_user_stats)
        .repeats(3)
        .iterations(5)
        .use_manual_time()
        .unit(TimeUnit::Nanosecond)
        .compute_statistics("", user_percent_statistics, StatisticUnit::Percentage);

    reg.add("BM_JSON_Format", bm_json_format);
    reg.add("BM_CSV_Format", bm_csv_format);

    const Str args[] = {"--benchmark_min_time=0.01s"};
    suite.options = bench::parse_options(args).unwrap_unchecked();
    suite.run();
}

// The suite after its run. It runs once, for all the tests of this file: they only read what it reported.
static auto reporter_output_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{"reporter_output"};
    static const auto ran = (run_reporter_output(suite), true);
    static_cast<void>(ran);
    return suite;
}

IB_TEST(reporter_output_matches_upstream)
{
    reporter_output_suite().expect(
        GOLDEN_REPORTER_OUTPUT_CONSOLE, GOLDEN_REPORTER_OUTPUT_JSON, GOLDEN_REPORTER_OUTPUT_CSV);
}

IB_TEST(reporter_output_registers_what_upstream_registers)
{
    // the names upstream's test expects in its reports, and the one of the benchmark it has switched off
    const Str expected[] = {
        "BM_basic",
        "BM_bytes_per_second/manual_time",
        "BM_items_per_second/manual_time",
        "BM_label",
        "BM_time_label_nanosecond",
        "BM_time_label_microsecond",
        "BM_time_label_millisecond",
        "BM_time_label_second",
        "BM_error",
        "BM_no_arg_name/3",
        "BM_arg_name/first:3",
        "BM_arg_names/first:2/5/third:4",
        "BM_custom_name",
        "BM_BigArgs/1073741824",
        "BM_BigArgs/2147483648",
        "BM_Complexity_O1/1",
        "BM_Complexity_O1/8",
        "BM_Complexity_O1/64",
        "BM_Complexity_O1/512",
        "BM_Complexity_O1/4096",
        "BM_Complexity_O1/32768",
        "BM_Complexity_O1/262144",
        "BM_Repeat/repeats:2",
        "BM_Repeat/repeats:3",
        "BM_Repeat/repeats:4",
        "BM_RepeatOnce/repeats:1",
        "BM_SummaryRepeat/repeats:3",
        "BM_SummaryDisplay/repeats:2",
        "BM_RepeatTimeUnit/repeats:3",
        "BM_UserStats/iterations:5/repeats:3/manual_time",
        "BM_UserPercentStats/iterations:5/repeats:3/manual_time",
        "BM_JSON_Format",
        "BM_CSV_Format",
    };
    reporter_output_suite().expect_upstream_names(expected);
}

IB_TEST(reporter_output_runs_are_what_the_runner_made_of_the_benchmarks)
{
    const auto& suite = reporter_output_suite();

    // At 1/1024 s an iteration, one iteration is short of a tenth of the 0.01 s, ten are not, and 40% past the
    // mark from there are 14.
    const auto& basic = suite.find("BM_basic");
    ib::assert_eq(basic.iterations, IterationCount{14});
    ib::assert_eq(basic.real_accumulated_time, 14.0 * golden::ITERATION_TIME);
    ib::assert_eq(basic.cpu_accumulated_time, 14.0 * golden::ITERATION_TIME);

    // the unit changes how a time is written, not the time
    ib::assert_eq(suite.find("BM_time_label_nanosecond").get_adjusted_real_time(), 1e9 / 1024.0);
    ib::assert_eq(suite.find("BM_time_label_microsecond").get_adjusted_real_time(), 1e6 / 1024.0);
    ib::assert_eq(suite.find("BM_time_label_millisecond").get_adjusted_real_time(), 1e3 / 1024.0);
    ib::assert_eq(suite.find("BM_time_label_second").get_adjusted_real_time(), 1.0 / 1024.0);

    ib::assert_eq(suite.find("BM_label").report_label, Str{"some label"});

    // a benchmark that reports its own times runs until those add up: the 10000 iterations that first reach
    // a tenth of the 0.01 s, and then 40% past the mark
    const auto& manual = suite.find("BM_bytes_per_second/manual_time");
    ib::assert_eq(manual.iterations, IterationCount{117441});
    ib::assert_eq(manual.real_accumulated_time, 117441.0 * MANUAL_ITERATION_TIME);
    ib::assert_eq(manual.cpu_accumulated_time, 0.0);

    // a given count is the count of every repetition
    ib::assert_eq(suite.count("BM_UserStats/iterations:5/repeats:3/manual_time"), 3U);
    ib::assert_eq(suite.find("BM_UserStats/iterations:5/repeats:3/manual_time").iterations, IterationCount{5});
}

IB_TEST(reporter_output_bytes_and_items_per_second)
{
    const auto& suite = reporter_output_suite();

    // upstream allows for a thousandth here; the two are the same division
    const auto& bytes = suite.find("BM_bytes_per_second/manual_time");
    ib::assert_eq(
        bytes.counters.find("bytes_per_second")->value, 1.0 / (f64(bytes.iterations) * MANUAL_ITERATION_TIME));

    const auto& items = suite.find("BM_items_per_second/manual_time");
    ib::assert_eq(
        items.counters.find("items_per_second")->value, 1.0 / (f64(items.iterations) * MANUAL_ITERATION_TIME));
}

IB_TEST(reporter_output_errors)
{
    const auto& suite = reporter_output_suite();

    ib::assert_(suite.find("BM_error").skipped == Skipped::WithError, "the benchmark failed");
    ib::assert_eq(suite.find("BM_error").skip_message, Str{"message"});
    ib::assert_eq(suite.find("BM_CSV_Format").skip_message, Str{"\"freedom\""});
    ib::assert_eq(suite.find("BM_JSON_Format").skip_message, Str{"val\b\f\n\r\t\\\"with\"es,capes"});

    // the lines upstream's test expects for them
    ib::assert_(suite.console_out.contains("ERROR OCCURRED: 'message'\n"), "the console says what went wrong");
    ib::assert_(suite.console_out.contains("ERROR OCCURRED: '\"freedom\"'\n"), "the console quotes nothing");
    ib::assert_(suite.csv_out.contains("\"BM_error\",,,,,,,,true,\"message\"\n"), "the row of an error");
    ib::assert_(suite.csv_out.contains("\"BM_CSV_Format\",,,,,,,,true,\"\"\"freedom\"\"\"\n"),
        "CSV doubles the quotes of a field");
    ib::assert_(suite.json_out.contains("\"error_message\": \"val\\b\\f\\n\\r\\t\\\\\\\"with\\\"es,capes\","),
        "JSON escapes what it has to");
}

IB_TEST(reporter_output_complexity)
{
    const auto& suite = reporter_output_suite();

    // Every size takes the same time, so the constant fits without a remainder. Upstream can only expect some
    // number here.
    const auto& big_o = suite.find("BM_Complexity_O1_BigO");
    ib::assert_(big_o.report_big_o, "the fit is reported");
    ib::assert_eq(big_o.get_adjusted_cpu_time(), 1e9 / 1024.0);
    ib::assert_eq(suite.find("BM_Complexity_O1_RMS").get_adjusted_cpu_time(), 0.0);
}

IB_TEST(reporter_output_aggregates)
{
    const auto& suite = reporter_output_suite();

    // Non-aggregate data is printed by default. This port tells the three registrations of the benchmark apart,
    // which upstream does not.
    ib::assert_eq(suite.count("BM_Repeat/repeats:2"), 2U);
    ib::assert_eq(suite.count("BM_Repeat#1/repeats:3"), 3U);
    ib::assert_eq(suite.count("BM_Repeat#2/repeats:4"), 4U);

    // upstream's four aggregates, and the minimum and the maximum of this port
    const Str aggregates[] = {"mean", "median", "stddev", "cv", "min", "max"};
    for (const auto aggregate : aggregates)
    {
        ib::assert_eq(suite.count(string::format("BM_Repeat/repeats:2_{}", aggregate).as_str()), 1U);
        ib::assert_eq(suite.count(string::format("BM_Repeat#1/repeats:3_{}", aggregate).as_str()), 1U);
        ib::assert_eq(suite.count(string::format("BM_Repeat#2/repeats:4_{}", aggregate).as_str()), 1U);
    }

    // an aggregate counts the repetitions it was computed over, not their iterations
    ib::assert_eq(suite.find("BM_Repeat#1/repeats:3_mean").iterations, IterationCount{3});
    ib::assert_eq(suite.find("BM_Repeat#1/repeats:3_mean").get_adjusted_real_time(), 1e9 / 1024.0);
    ib::assert_eq(suite.find("BM_Repeat#1/repeats:3_stddev").get_adjusted_real_time(), 0.0);

    // a non-repeated test still prints non-aggregate results even when only-aggregate reports have been
    // requested
    ib::assert_eq(suite.count("BM_RepeatOnce/repeats:1"), 1U);
    ib::assert_eq(suite.count("BM_RepeatOnce/repeats:1_mean"), 0U);

    // non-aggregate data is not reported, on the display or in the file
    ib::assert_eq(suite.count("BM_SummaryRepeat/repeats:3"), 0U);
    ib::assert_eq(suite.count("BM_SummaryRepeat/repeats:3_mean"), 1U);
    ib::assert_(!suite.file_out.contains("\"name\": \"BM_SummaryRepeat/repeats:3\""), "nor in the file");
    ib::assert_(suite.file_out.contains("\"name\": \"BM_SummaryRepeat/repeats:3_mean\""), "the file has the mean");

    // non-aggregate data is not displayed, and the file still has it
    ib::assert_eq(suite.count("BM_SummaryDisplay/repeats:2"), 0U);
    ib::assert_eq(suite.count("BM_SummaryDisplay/repeats:2_mean"), 1U);
    ib::assert_(suite.file_out.contains("\"name\": \"BM_SummaryDisplay/repeats:2\""), "the file has the runs");

    // repeats with a custom time unit
    ib::assert_(suite.find("BM_RepeatTimeUnit/repeats:3_mean").time_unit == TimeUnit::Microsecond, "us");
    ib::assert_eq(suite.find("BM_RepeatTimeUnit/repeats:3_mean").get_adjusted_real_time(), 1e6 / 1024.0);
}

IB_TEST(reporter_output_user_statistics)
{
    const auto& suite = reporter_output_suite();

    // the statistic of the benchmark comes after the default ones, under its empty name
    const auto& user = suite.find("BM_UserStats/iterations:5/repeats:3/manual_time_");
    ib::assert_(user.run_type == Run::RunType::Aggregate, "an aggregate");
    ib::assert_eq(user.aggregate_name, Str{""});
    ib::assert_eq(user.iterations, IterationCount{3});

    // the last value, which is what every repetition took: five manual iteration times
    ib::assert_eq(user.get_adjusted_real_time(), MANUAL_ITERATION_TIME * 1e9);

    // a statistic that is a percentage is not scaled like a time: it is the hundredth its function returns
    const auto& percent = suite.find("BM_UserPercentStats/iterations:5/repeats:3/manual_time_");
    ib::assert_(percent.aggregate_unit == StatisticUnit::Percentage, "a percentage");
    ib::assert_eq(percent.real_accumulated_time, 1. / 100.);
    ib::assert_eq(percent.cpu_accumulated_time, 1. / 100.);
}

}  // namespace ib::bench::test
