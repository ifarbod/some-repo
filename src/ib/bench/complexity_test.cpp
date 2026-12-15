// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/complexity_test.cc to the ib standard library (no STL). Upstream
// matches the lines of the three reports with regular expressions; here the reports are compared with the text
// upstream prints for the same results, and upstream's code computes the fit they hold. For that every number
// has to be exact, so the constants differ from upstream's: an entry takes 2^-24 s where upstream has 42 ns, the
// captured N is 128 instead of 100, the benchmark with a declared unit is skewed at two sizes instead of one,
// and a run has 8 iterations instead of a million. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// GOLDEN_COMPLEXITY_CONSOLE, GOLDEN_COMPLEXITY_JSON, GOLDEN_COMPLEXITY_CSV
#include "ib/bench/golden/complexity_golden.inc"

// What one entry costs, in seconds: a power of two, so that sums and products of it are exact.
static constexpr f64 PER_ENTRY = 1.0 / 16777216.0;

// Takes the time of one iteration: `seconds` are reported as its manual time, and half of that is spent as CPU
// time. Upstream burns real CPU time here and can only say that its fit is some number; this one is known.
static void take(State& state, f64 seconds)
{
    golden::spend(seconds, seconds / 2.0);
    state.set_iteration_time(seconds);
}

// MARK: testing BigO O(1)

static void bm_complexity_o1(State& state)
{
    for (auto _ : state)
    {
        // always the same time per iteration
        take(state, PER_ENTRY);
    }
    state.set_complexity_n(state.range(0));
}

static auto curve_one(ComplexityN) -> f64
{
    return 1.0;
}

// MARK: testing BigO O(N)

static void bm_complexity_o_n(State& state)
{
    for (auto _ : state)
    {
        // the same time per iteration per entry
        take(state, f64(state.range(0)) * PER_ENTRY);
    }
    state.set_complexity_n(state.range(0));
}

static auto curve_n(ComplexityN n) -> f64
{
    return f64(n);
}

// MARK: testing BigO O(N lg N)

// The sizes are powers of two, whose logarithm to the base 2 is a whole number.
static auto log2_of(i64 n) -> f64
{
    auto res = 0.0;
    while (n > 1)
    {
        n /= 2;
        res += 1.0;
    }
    return res;
}

static void bm_complexity_o_n_log_n(State& state)
{
    for (auto _ : state)
    {
        take(state, f64(state.range(0)) * log2_of(state.range(0)) * PER_ENTRY);
    }
    state.set_complexity_n(state.range(0));
}

static auto curve_n_log2_n(ComplexityN n) -> f64
{
    return f64(n) * log2_of(n);
}

// MARK: testing formatting of Complexity with captured args

static void bm_complexity_capture_args(State& state, i64 n)
{
    for (auto _ : state)
    {
        take(state, f64(state.range(0)) * PER_ENTRY);
    }
    state.set_complexity_n(n);
}

// what `BENCHMARK_CAPTURE(BM_ComplexityCaptureArgs, capture_test, 128)` makes of the function above
static void bm_complexity_capture_args_capture_test(State& state)
{
    bm_complexity_capture_args(state, 128);
}

// MARK: testing BigO with a declared unit

static void bm_complexity_o_n_ms(State& state)
{
    for (auto _ : state)
    {
        // The same time per iteration per entry, but twice that at 1024 and three quarters of it at 2048, so the
        // RMS is above zero. The two cancel out in the coefficient, which stays what it is without them.
        auto skew = 1.0;
        if (state.range(0) == 1024)
        {
            skew = 2.0;
        }
        if (state.range(0) == 2048)
        {
            skew = 0.75;
        }
        take(state, f64(state.range(0)) * PER_ENTRY * skew);
    }
    state.set_complexity_n(state.range(0));
}

// MARK: testing BigO of times that are zero

static void bm_complexity_o1_zero_time(State& state)
{
    for (auto _ : state)
    {
        take(state, 0.0);
    }
    state.set_complexity_n(state.range(0));
}

// Registers the families in upstream's order and runs them. Upstream registers a function three times under
// one name; this port tells the later ones apart with "#1" and "#2".
static void run_complexity(golden::Suite& suite)
{
    suite.name_curve(curve_one, "one");
    suite.name_curve(curve_n, "n");
    suite.name_curve(curve_n_log2_n, "n_log2_n");

    // the enum, the automatic fit and the curve of the test's own, three times over
    suite.reg.add("BM_Complexity_O1", bm_complexity_o1).range(1, 1 << 18).use_manual_time().complexity(BigO::O1);
    suite.reg.add("BM_Complexity_O1", bm_complexity_o1).range(1, 1 << 18).use_manual_time().complexity();
    suite.reg.add("BM_Complexity_O1", bm_complexity_o1).range(1, 1 << 18).use_manual_time().complexity(curve_one);

    suite.reg.add("BM_Complexity_O_N", bm_complexity_o_n)
        .range_multiplier(2)
        .range(1 << 10, 1 << 20)
        .use_manual_time()
        .complexity(BigO::N);
    suite.reg.add("BM_Complexity_O_N", bm_complexity_o_n)
        .range_multiplier(2)
        .range(1 << 10, 1 << 20)
        .use_manual_time()
        .complexity();
    suite.reg.add("BM_Complexity_O_N", bm_complexity_o_n)
        .range_multiplier(2)
        .range(1 << 10, 1 << 20)
        .use_manual_time()
        .complexity(curve_n);

    suite.reg.add("BM_Complexity_O_N_log_N", bm_complexity_o_n_log_n)
        .range_multiplier(2)
        .range(1 << 10, 1 << 24)
        .use_manual_time()
        .complexity(BigO::NLogN);
    suite.reg.add("BM_Complexity_O_N_log_N", bm_complexity_o_n_log_n)
        .range_multiplier(2)
        .range(1 << 10, 1 << 24)
        .use_manual_time()
        .complexity();
    suite.reg.add("BM_Complexity_O_N_log_N", bm_complexity_o_n_log_n)
        .range_multiplier(2)
        .range(1 << 10, 1 << 24)
        .use_manual_time()
        .complexity(curve_n_log2_n);

    const Tuple<i64, i64> capture_ranges[] = {{1, 2}, {3, 4}};
    suite.reg.add("BM_ComplexityCaptureArgs/capture_test", bm_complexity_capture_args_capture_test)
        .use_manual_time()
        .complexity(BigO::N)
        .ranges(capture_ranges);

    suite.reg.add("BM_Complexity_O_N_ms", bm_complexity_o_n_ms)
        .range_multiplier(2)
        .range(1 << 10, 1 << 16)
        .use_manual_time()
        .unit(TimeUnit::Millisecond)
        .complexity(BigO::N);

    suite.reg.add("BM_Complexity_O1_ZeroTime", bm_complexity_o1_zero_time)
        .range(1, 2)
        .use_manual_time()
        .complexity(BigO::O1);
    suite.reg.add("BM_Complexity_O1_ZeroTime", bm_complexity_o1_zero_time).range(1, 2).use_manual_time().complexity();
    suite.reg.add("BM_Complexity_O1_ZeroTime", bm_complexity_o1_zero_time)
        .range(1, 2)
        .use_manual_time()
        .complexity(curve_one);

    // upstream's test is run with a million iterations, which a clock that is set by hand has no use for
    const Str args[] = {"--benchmark_min_time=8x"};
    suite.options = bench::parse_options(args).unwrap_unchecked();
    suite.run();
}

// The suite after its run. It runs once, for all the tests of this file: they only read what it reported.
static auto complexity_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{"complexity"};
    static const auto ran = (run_complexity(suite), true);
    static_cast<void>(ran);
    return suite;
}

// MARK: the reports

IB_TEST(complexity_output)
{
    const auto& suite = complexity_suite();

    suite.expect(GOLDEN_COMPLEXITY_CONSOLE, GOLDEN_COMPLEXITY_JSON, GOLDEN_COMPLEXITY_CSV);
}

// MARK: the two reports of every family

// What upstream's ADD_COMPLEXITY_CASES expects of a family: the names of the two reports, the family they
// belong to, the curve, and the unit.
static void check_family(const golden::Suite& suite, Str name, Str big_o, i64 family_index, TimeUnit unit,
    ib::test::Loc loc = ib::test::Loc::current())
{
    const auto big_o_name = string::format("{}_BigO", name);
    const auto rms_name = string::format("{}_RMS", name);

    // one of each, and the error right after the coefficients
    ib::assert_eq(suite.count(big_o_name.as_str()), 1U, loc);
    ib::assert_eq(suite.count(rms_name.as_str()), 1U, loc);
    for (auto i = usize{0}; i + 1 < suite.runs.len(); ++i)
    {
        if (suite.runs[i].benchmark_name() == big_o_name.as_str())
        {
            ib::assert_eq(suite.runs[i + 1].benchmark_name(), rms_name, loc);
        }
    }

    const auto& coefficients = suite.find(big_o_name.as_str(), loc);
    ib::assert_eq(coefficients.run_name.str(), name, loc);
    ib::assert_eq(coefficients.family_index, family_index, loc);
    ib::assert_eq(coefficients.per_family_instance_index, i64{0}, loc);
    ib::assert_(coefficients.run_type == Run::RunType::Aggregate, "an aggregate (from {})", loc);
    ib::assert_eq(coefficients.threads, i64{1}, loc);
    ib::assert_eq(coefficients.aggregate_name, Str{"BigO"}, loc);
    ib::assert_(coefficients.aggregate_unit == StatisticUnit::Time, "a time (from {})", loc);
    ib::assert_eq(bench::big_o_str(coefficients.complexity), big_o, loc);
    ib::assert_(coefficients.time_unit == unit, "the unit of the family (from {})", loc);

    const auto& error = suite.find(rms_name.as_str(), loc);
    ib::assert_eq(error.run_name.str(), name, loc);
    ib::assert_eq(error.family_index, family_index, loc);
    ib::assert_eq(error.per_family_instance_index, i64{0}, loc);
    ib::assert_(error.run_type == Run::RunType::Aggregate, "an aggregate (from {})", loc);
    ib::assert_eq(error.threads, i64{1}, loc);
    ib::assert_eq(error.aggregate_name, Str{"RMS"}, loc);
    ib::assert_(error.aggregate_unit == StatisticUnit::Percentage, "a fraction (from {})", loc);
}

IB_TEST(complexity_o1)
{
    const auto& suite = complexity_suite();

    // the enum, the automatic fit, and the curve of the test's own
    check_family(suite, "BM_Complexity_O1/manual_time", "(1)", 0, TimeUnit::Nanosecond);
    check_family(suite, "BM_Complexity_O1#1/manual_time", "(1)", 1, TimeUnit::Nanosecond);
    check_family(suite, "BM_Complexity_O1#2/manual_time", "f(N)", 2, TimeUnit::Nanosecond);

    // every run took the same time: that time is the coefficient, and nothing is off it
    const Str names[] = {
        "BM_Complexity_O1/manual_time", "BM_Complexity_O1#1/manual_time", "BM_Complexity_O1#2/manual_time"};
    for (const auto name : names)
    {
        const auto& coefficients = suite.find(string::format("{}_BigO", name).as_str());
        ib::assert_eq(coefficients.real_accumulated_time, PER_ENTRY);
        ib::assert_eq(coefficients.cpu_accumulated_time, PER_ENTRY / 2.0);

        const auto& error = suite.find(string::format("{}_RMS", name).as_str());
        ib::assert_eq(error.real_accumulated_time, 0.0);
        ib::assert_eq(error.cpu_accumulated_time, 0.0);
    }
}

IB_TEST(complexity_o_n)
{
    const auto& suite = complexity_suite();

    check_family(suite, "BM_Complexity_O_N/manual_time", "N", 3, TimeUnit::Nanosecond);
    check_family(suite, "BM_Complexity_O_N#1/manual_time", "N", 4, TimeUnit::Nanosecond);
    check_family(suite, "BM_Complexity_O_N#2/manual_time", "f(N)", 5, TimeUnit::Nanosecond);

    // the time of an entry is the coefficient
    const Str names[] = {
        "BM_Complexity_O_N/manual_time", "BM_Complexity_O_N#1/manual_time", "BM_Complexity_O_N#2/manual_time"};
    for (const auto name : names)
    {
        const auto& coefficients = suite.find(string::format("{}_BigO", name).as_str());
        ib::assert_eq(coefficients.real_accumulated_time, PER_ENTRY);
        ib::assert_eq(coefficients.cpu_accumulated_time, PER_ENTRY / 2.0);
        ib::assert_eq(suite.find(string::format("{}_RMS", name).as_str()).real_accumulated_time, 0.0);
    }
}

IB_TEST(complexity_o_n_log_n)
{
    const auto& suite = complexity_suite();

    // Upstream notes that its automatic fit gets this family wrong. With times that follow N lg N exactly it
    // gets it right, here and in upstream's own code: the expected reports say so.
    check_family(suite, "BM_Complexity_O_N_log_N/manual_time", "NlgN", 6, TimeUnit::Nanosecond);
    check_family(suite, "BM_Complexity_O_N_log_N#1/manual_time", "NlgN", 7, TimeUnit::Nanosecond);
    check_family(suite, "BM_Complexity_O_N_log_N#2/manual_time", "f(N)", 8, TimeUnit::Nanosecond);

    const Str names[] = {"BM_Complexity_O_N_log_N/manual_time", "BM_Complexity_O_N_log_N#1/manual_time",
        "BM_Complexity_O_N_log_N#2/manual_time"};
    for (const auto name : names)
    {
        const auto& coefficients = suite.find(string::format("{}_BigO", name).as_str());
        ib::assert_eq(coefficients.real_accumulated_time, PER_ENTRY);
        ib::assert_eq(coefficients.cpu_accumulated_time, PER_ENTRY / 2.0);
        ib::assert_eq(suite.find(string::format("{}_RMS", name).as_str()).real_accumulated_time, 0.0);
    }
}

IB_TEST(complexity_capture_args)
{
    const auto& suite = complexity_suite();

    // the arguments of an instance are left out of the name of the fit, what was captured stays
    check_family(suite, "BM_ComplexityCaptureArgs/capture_test/manual_time", "N", 9, TimeUnit::Nanosecond);
    ib::assert_eq(suite.count("BM_ComplexityCaptureArgs/capture_test/1/3/manual_time"), 1U);
    ib::assert_eq(suite.count("BM_ComplexityCaptureArgs/capture_test/2/4/manual_time"), 1U);

    // Four runs at the same N of 128, two that took one entry's time and two that took two: the line through
    // them is at one and a half, 3/256 of an entry's time per N, and each run is half an entry's time off it,
    // a third of the mean.
    const auto& coefficients = suite.find("BM_ComplexityCaptureArgs/capture_test/manual_time_BigO");
    ib::assert_eq(coefficients.real_accumulated_time, 3.0 / 256.0 * PER_ENTRY);

    const auto& error = suite.find("BM_ComplexityCaptureArgs/capture_test/manual_time_RMS");
    ib::assert_flt_eq(error.get_adjusted_real_time(), 1.0 / 3.0);
    ib::assert_flt_eq(error.get_adjusted_cpu_time(), 1.0 / 3.0);
}

IB_TEST(complexity_o_n_ms)
{
    const auto& suite = complexity_suite();

    check_family(suite, "BM_Complexity_O_N_ms/manual_time", "N", 10, TimeUnit::Millisecond);

    // the coefficient is reported in the unit of the family, the error is a fraction in any unit
    const auto& coefficients = suite.find("BM_Complexity_O_N_ms/manual_time_BigO");
    ib::assert_eq(coefficients.real_accumulated_time, PER_ENTRY);
    ib::assert_flt_eq(coefficients.get_adjusted_real_time(), PER_ENTRY * 1e3);

    // the two skewed sizes are 1024 and 512 entries' times off the line, over a mean of 130560 / 7
    const auto& error = suite.find("BM_Complexity_O_N_ms/manual_time_RMS");
    ib::assert_flt_eq(error.get_adjusted_real_time(), 0.023200312874900455);
    ib::assert_(error.get_adjusted_real_time() > 0.0, "the skew shows");
}

IB_TEST(complexity_o1_zero_time)
{
    const auto& suite = complexity_suite();

    check_family(suite, "BM_Complexity_O1_ZeroTime/manual_time", "(1)", 11, TimeUnit::Nanosecond);
    check_family(suite, "BM_Complexity_O1_ZeroTime#1/manual_time", "(1)", 12, TimeUnit::Nanosecond);
    check_family(suite, "BM_Complexity_O1_ZeroTime#2/manual_time", "f(N)", 13, TimeUnit::Nanosecond);

    // no time at all: the coefficient is zero, and so is the error, which has nothing to be a fraction of
    const auto& coefficients = suite.find("BM_Complexity_O1_ZeroTime/manual_time_BigO");
    ib::assert_eq(coefficients.real_accumulated_time, 0.0);
    ib::assert_eq(coefficients.cpu_accumulated_time, 0.0);

    const auto& error = suite.find("BM_Complexity_O1_ZeroTime/manual_time_RMS");
    ib::assert_eq(error.real_accumulated_time, 0.0);
    ib::assert_eq(error.cpu_accumulated_time, 0.0);
}

}  // namespace ib::bench::test
