// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/bench.hpp"
#include "ib/bench/complexity.hpp"
#include "ib/bench/testing.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

// MARK: the curves

IB_TEST(complexity_curves)
{
    ib::assert_flt_eq(detail::fitting_curve(BigO::O1)(1024), 1.0);
    ib::assert_flt_eq(detail::fitting_curve(BigO::N)(1024), 1024.0);
    ib::assert_flt_eq(detail::fitting_curve(BigO::NSquared)(1024), 1048576.0);
    ib::assert_flt_eq(detail::fitting_curve(BigO::NCubed)(1024), 1073741824.0);
    ib::assert_flt_eq(detail::fitting_curve(BigO::LogN)(1024), 10.0);
    ib::assert_flt_eq(detail::fitting_curve(BigO::NLogN)(1024), 10240.0);
    ib::assert_flt_eq(detail::fitting_curve(BigO::TwoPowN)(10), 1024.0);
    ib::assert_flt_eq(detail::fitting_curve(BigO::Factorial)(5), 120.0);
}

IB_TEST(complexity_curve_of_no_class_is_constant)
{
    // these name no curve of their own
    const BigO classes[] = {BigO::None, BigO::Auto, BigO::Lambda};
    for (const auto big_o : classes)
    {
        ib::assert_flt_eq(detail::fitting_curve(big_o)(1), 1.0);
        ib::assert_flt_eq(detail::fitting_curve(big_o)(4096), 1.0);
    }
}

IB_TEST(complexity_two_pow_n_and_factorial_leave_the_range_of_a_float)
{
    const auto two_pow_n = detail::fitting_curve(BigO::TwoPowN);
    ib::assert_flt_eq(two_pow_n(0), 1.0);
    ib::assert_flt_eq(two_pow_n(1), 2.0);
    ib::assert_(!__builtin_isinf(two_pow_n(1023)), "2^1023 is the largest power of two there is");
    ib::assert_(__builtin_isinf(two_pow_n(1024)), "2^1024 is past the largest float");
    ib::assert_(__builtin_isinf(two_pow_n(1 << 20)), "and so is everything after it");

    const auto factorial = detail::fitting_curve(BigO::Factorial);
    ib::assert_flt_eq(factorial(0), 1.0);
    ib::assert_flt_eq(factorial(1), 1.0);
    ib::assert_flt_eq(factorial(10), 3628800.0);
    ib::assert_flt_eq(factorial(20), 2432902008176640000.0);
    ib::assert_(!__builtin_isinf(factorial(170)), "170! is the largest factorial there is");
    ib::assert_(__builtin_isinf(factorial(171)), "171! is past the largest float");
}

// MARK: the fit

static auto fit(Slice<const ComplexityN> n, Slice<const f64> time, BigO complexity) -> LeastSq
{
    return detail::minimal_least_sq(n, time, complexity);
}

IB_TEST(complexity_fit_of_an_exact_line)
{
    const ComplexityN n[] = {1, 2, 4, 8};
    const f64 time[] = {3.0, 6.0, 12.0, 24.0};

    const auto res = fit(n, time, BigO::N);
    ib::assert_(res.complexity == BigO::N, "the curve is the one that was asked for");
    ib::assert_eq(res.coef, 3.0);
    ib::assert_eq(res.rms, 0.0);
}

IB_TEST(complexity_fit_of_every_curve)
{
    // the times follow the curve exactly: the coefficient comes back, and nothing is missed
    const ComplexityN n[] = {2, 4, 8, 16};

    {
        const f64 time[] = {5.0, 5.0, 5.0, 5.0};
        const auto res = fit(n, time, BigO::O1);
        ib::assert_flt_eq(res.coef, 5.0);
        ib::assert_flt_eq(res.rms, 0.0);
    }
    {
        // 7 * lg N
        const f64 time[] = {7.0, 14.0, 21.0, 28.0};
        const auto res = fit(n, time, BigO::LogN);
        ib::assert_flt_eq(res.coef, 7.0);
        ib::assert_flt_eq(res.rms, 0.0);
    }
    {
        // 0.25 * N lg N
        const f64 time[] = {0.5, 2.0, 6.0, 16.0};
        const auto res = fit(n, time, BigO::NLogN);
        ib::assert_flt_eq(res.coef, 0.25);
        ib::assert_flt_eq(res.rms, 0.0);
    }
    {
        // 0.5 * N^2
        const f64 time[] = {2.0, 8.0, 32.0, 128.0};
        const auto res = fit(n, time, BigO::NSquared);
        ib::assert_flt_eq(res.coef, 0.5);
        ib::assert_flt_eq(res.rms, 0.0);
    }
    {
        // 2 * N^3
        const f64 time[] = {16.0, 128.0, 1024.0, 8192.0};
        const auto res = fit(n, time, BigO::NCubed);
        ib::assert_flt_eq(res.coef, 2.0);
        ib::assert_flt_eq(res.rms, 0.0);
    }
    {
        // 3 * 2^N
        const f64 time[] = {12.0, 48.0, 768.0, 196608.0};
        const auto res = fit(n, time, BigO::TwoPowN);
        ib::assert_flt_eq(res.coef, 3.0);
        ib::assert_flt_eq(res.rms, 0.0);
    }
    {
        // 0.5 * N!
        const ComplexityN small_n[] = {2, 3, 4, 5};
        const f64 time[] = {1.0, 3.0, 12.0, 60.0};
        const auto res = fit(small_n, time, BigO::Factorial);
        ib::assert_flt_eq(res.coef, 0.5);
        ib::assert_flt_eq(res.rms, 0.0);
    }
}

IB_TEST(complexity_fit_reports_what_the_curve_misses)
{
    // a constant through 1, 2, 3, 2 is 2, and misses by 1, 0, 1, 0: the root of the mean square is the root of
    // a half, which is 35% of the mean
    const ComplexityN n[] = {1, 2, 4, 8};
    {
        const f64 time[] = {1.0, 2.0, 3.0, 2.0};
        const auto res = fit(n, time, BigO::O1);
        ib::assert_eq(res.coef, 2.0);
        ib::assert_flt_eq(res.rms, 0.35355339059327373);
    }

    // a line through 6, 2, 4, 18 at 1, 2, 4, 8 has the slope 2, and misses by 4, 2, 4, 2: the root of the mean
    // square is the root of ten, the mean is 7.5
    {
        const f64 time[] = {6.0, 2.0, 4.0, 18.0};
        const auto res = fit(n, time, BigO::N);
        ib::assert_eq(res.coef, 2.0);
        ib::assert_flt_eq(res.rms, 0.42163702135578393);
    }
}

IB_TEST(complexity_fit_of_times_that_are_all_zero)
{
    // nothing to normalize the error by: it is reported as zero, not as a division by zero
    const ComplexityN n[] = {1, 2, 4};
    const f64 time[] = {0.0, 0.0, 0.0};

    const auto res = fit(n, time, BigO::N);
    ib::assert_eq(res.coef, 0.0);
    ib::assert_eq(res.rms, 0.0);
}

static auto half_of_n_plus_one(ComplexityN n) -> f64
{
    return (f64(n) + 1.0) / 2.0;
}

IB_TEST(complexity_fit_of_a_curve_of_the_users)
{
    const ComplexityN n[] = {1, 3, 7, 15};
    const f64 time[] = {4.0, 8.0, 16.0, 32.0};

    const auto res = detail::minimal_least_sq(n, time, half_of_n_plus_one);
    ib::assert_(res.complexity == BigO::Lambda, "a curve that is passed in has no name");
    ib::assert_flt_eq(res.coef, 4.0);
    ib::assert_flt_eq(res.rms, 0.0);
}

// MARK: the automatic fit

// the curve the automatic fit picks for the times `curve` gives at `n`
static auto auto_fit_of(Slice<const ComplexityN> n, BigO curve) -> BigO
{
    const auto curve_fn = detail::fitting_curve(curve);
    auto time = Vec<f64>{};
    for (const auto n_i : n)
    {
        time.push(0.125 * curve_fn(n_i));
    }
    return fit(n, time.as_slice(), BigO::Auto).complexity;
}

IB_TEST(complexity_auto_finds_the_curve_the_times_follow)
{
    const ComplexityN n[] = {2, 4, 8, 16, 32};

    ib::assert_(auto_fit_of(n, BigO::O1) == BigO::O1, "constant");
    ib::assert_(auto_fit_of(n, BigO::LogN) == BigO::LogN, "lgN");
    ib::assert_(auto_fit_of(n, BigO::N) == BigO::N, "N");
    ib::assert_(auto_fit_of(n, BigO::NLogN) == BigO::NLogN, "NlgN");
    ib::assert_(auto_fit_of(n, BigO::NSquared) == BigO::NSquared, "N^2");
    ib::assert_(auto_fit_of(n, BigO::NCubed) == BigO::NCubed, "N^3");
    ib::assert_(auto_fit_of(n, BigO::TwoPowN) == BigO::TwoPowN, "2^N");

    const ComplexityN small_n[] = {2, 3, 4, 5, 6};
    ib::assert_(auto_fit_of(small_n, BigO::Factorial) == BigO::Factorial, "N!");
}

IB_TEST(complexity_auto_reports_the_coefficient_of_the_curve_it_found)
{
    const ComplexityN n[] = {1024, 2048, 4096, 8192};
    const f64 time[] = {512.0, 1024.0, 2048.0, 4096.0};

    const auto res = fit(n, time, BigO::Auto);
    ib::assert_(res.complexity == BigO::N, "the times are half of N");
    ib::assert_eq(res.coef, 0.5);
    ib::assert_eq(res.rms, 0.0);
}

IB_TEST(complexity_auto_leaves_out_a_curve_that_is_not_finite)
{
    // at these sizes 2^N and N! are infinite. A fit to them would be all NaN; they are not tried.
    const ComplexityN n[] = {1024, 2048, 4096, 8192};

    ib::assert_(auto_fit_of(n, BigO::NSquared) == BigO::NSquared, "N^2");
    ib::assert_(auto_fit_of(n, BigO::O1) == BigO::O1, "constant");

    // asked for by name the curve is fitted as it is, and the result says that it does not fit
    const f64 time[] = {1.0, 2.0, 3.0, 4.0};
    const auto res = fit(n, time, BigO::TwoPowN);
    ib::assert_(res.complexity == BigO::TwoPowN, "the curve that was asked for");
    ib::assert_(__builtin_isnan(res.rms), "an infinite curve has no error to speak of");
}

IB_TEST(complexity_auto_keeps_the_constant_when_nothing_is_better)
{
    // every curve fits times that are all zero: the first one tried stays
    const ComplexityN n[] = {1, 2, 4};
    const f64 time[] = {0.0, 0.0, 0.0};
    ib::assert_(fit(n, time, BigO::Auto).complexity == BigO::O1, "the constant is the default");
}

// MARK: the reports of a fit

// a run of the family "family" at `n`, one iteration that took `real` and `cpu` seconds
static auto complexity_run(ComplexityN n, f64 real, f64 cpu, BigO complexity) -> Run
{
    auto res = Run{};
    res.run_name.function_name = String::from("family");
    res.run_name.args = string::format("{}", n);
    res.family_index = 3;
    res.per_family_instance_index = 0;
    res.iterations = 1;
    res.threads = 1;
    res.repetitions = 1;
    res.repetition_index = 0;
    res.real_accumulated_time = real;
    res.cpu_accumulated_time = cpu;
    res.complexity = complexity;
    res.complexity_n = n;
    return res;
}

// runs at 1, 2, 4 and 8 whose real time is `real_per_n` * N and whose CPU time is `cpu_per_n` * N
static auto linear_runs(f64 real_per_n, f64 cpu_per_n, BigO complexity) -> Vec<Run>
{
    auto res = Vec<Run>{};
    const ComplexityN sizes[] = {1, 2, 4, 8};
    for (const auto n : sizes)
    {
        res.push(complexity_run(n, real_per_n * f64(n), cpu_per_n * f64(n), complexity));
    }
    return res;
}

IB_TEST(compute_big_o_needs_two_runs)
{
    ib::assert_eq(bench::compute_big_o({}).len(), 0U);

    auto one = Vec<Run>{};
    one.push(complexity_run(8, 1.0, 1.0, BigO::N));
    ib::assert_eq(bench::compute_big_o(one.as_slice()).len(), 0U);
}

IB_TEST(compute_big_o_reports_the_coefficients)
{
    const auto runs = linear_runs(0.5, 0.25, BigO::N);
    const auto reports = bench::compute_big_o(runs.as_slice());
    ib::assert_eq(reports.len(), 2U);

    const auto& big_o = reports[0];
    ib::assert_eq(big_o.benchmark_name(), Str{"family_BigO"});
    ib::assert_eq(big_o.run_name.str(), Str{"family"});
    ib::assert_eq(big_o.aggregate_name, Str{"BigO"});
    ib::assert_(big_o.run_type == Run::RunType::Aggregate, "the fit is an aggregate");
    ib::assert_(big_o.aggregate_unit == StatisticUnit::Time, "the coefficients are times");
    ib::assert_(big_o.report_big_o, "it is the report of the coefficients");
    ib::assert_(!big_o.report_rms, "and not the one of the error");
    ib::assert_(big_o.complexity == BigO::N, "the curve");
    ib::assert_eq(big_o.real_accumulated_time, 0.5);
    ib::assert_eq(big_o.cpu_accumulated_time, 0.25);
    ib::assert_eq(big_o.iterations, IterationCount{0});
    ib::assert_eq(big_o.family_index, i64{3});
    ib::assert_eq(big_o.per_family_instance_index, i64{0});
    ib::assert_eq(big_o.repetitions, i64{1});
    ib::assert_eq(big_o.repetition_index, Run::NO_REPETITION_INDEX);
    ib::assert_eq(big_o.threads, i64{1});
}

IB_TEST(compute_big_o_reports_the_error)
{
    // a constant through 1, 2, 3, 2 misses by the root of a half, 35% of the mean, see above
    auto runs = Vec<Run>{};
    const f64 times[] = {1.0, 2.0, 3.0, 2.0};
    const ComplexityN sizes[] = {1, 2, 4, 8};
    for (auto i = usize{0}; i < 4; ++i)
    {
        runs.push(complexity_run(sizes[i], times[i], 2.0 * times[i], BigO::O1));
    }

    const auto reports = bench::compute_big_o(runs.as_slice());
    ib::assert_eq(reports.len(), 2U);

    const auto& rms = reports[1];
    ib::assert_eq(rms.benchmark_name(), Str{"family_RMS"});
    ib::assert_eq(rms.aggregate_name, Str{"RMS"});
    ib::assert_(rms.run_type == Run::RunType::Aggregate, "the error is an aggregate");
    ib::assert_(rms.aggregate_unit == StatisticUnit::Percentage, "the error is a fraction");
    ib::assert_(rms.report_rms, "it is the report of the error");
    ib::assert_(!rms.report_big_o, "and not the one of the coefficients");
    ib::assert_(rms.complexity == BigO::O1, "the curve");
    ib::assert_eq(rms.iterations, IterationCount{0});
    ib::assert_eq(rms.repetition_index, Run::NO_REPETITION_INDEX);

    // twice the time is twice the miss: the fraction is the same
    ib::assert_flt_eq(rms.get_adjusted_real_time(), 0.35355339059327373);
    ib::assert_flt_eq(rms.get_adjusted_cpu_time(), 0.35355339059327373);

    ib::assert_eq(reports[0].real_accumulated_time, 2.0);
    ib::assert_eq(reports[0].cpu_accumulated_time, 4.0);
}

IB_TEST(compute_big_o_keeps_the_time_unit)
{
    auto runs = linear_runs(0.5, 0.25, BigO::N);
    for (auto& run : runs)
    {
        run.time_unit = TimeUnit::Millisecond;
    }

    const auto reports = bench::compute_big_o(runs.as_slice());
    ib::assert_(reports[0].time_unit == TimeUnit::Millisecond, "the coefficients are in the unit of the family");
    ib::assert_(reports[1].time_unit == TimeUnit::Millisecond, "and the error keeps it too");

    // the coefficient is a time and is converted, the error is a fraction and is not
    ib::assert_flt_eq(reports[0].get_adjusted_real_time(), 500.0);
    ib::assert_flt_eq(reports[0].get_adjusted_cpu_time(), 250.0);
    ib::assert_flt_eq(reports[1].get_adjusted_real_time(), 0.0);
}

IB_TEST(compute_big_o_takes_the_label_of_the_first_run)
{
    auto runs = linear_runs(1.0, 1.0, BigO::N);
    runs[0].report_label = String::from("first");
    runs[1].report_label = String::from("second");

    const auto reports = bench::compute_big_o(runs.as_slice());
    ib::assert_eq(reports[0].report_label, Str{"first"});
    ib::assert_eq(reports[1].report_label, Str{"first"});
}

IB_TEST(compute_big_o_with_a_curve_of_the_users)
{
    auto runs = Vec<Run>{};
    const ComplexityN sizes[] = {1, 3, 7, 15};
    for (const auto n : sizes)
    {
        auto run = complexity_run(n, 4.0 * half_of_n_plus_one(n), 2.0 * half_of_n_plus_one(n), BigO::Lambda);
        run.complexity_lambda = half_of_n_plus_one;
        runs.push(mem::move(run));
    }

    const auto reports = bench::compute_big_o(runs.as_slice());
    ib::assert_eq(reports.len(), 2U);
    ib::assert_(reports[0].complexity == BigO::Lambda, "the curve has no name");
    ib::assert_eq(bench::big_o_str(reports[0].complexity), Str{"f(N)"});
    ib::assert_flt_eq(reports[0].real_accumulated_time, 4.0);
    ib::assert_flt_eq(reports[0].cpu_accumulated_time, 2.0);
    ib::assert_flt_eq(reports[1].real_accumulated_time, 0.0);
}

// runs whose CPU time is linear in N and whose real time is quadratic
static auto mixed_runs() -> Vec<Run>
{
    auto res = Vec<Run>{};
    const ComplexityN sizes[] = {2, 4, 8, 16};
    for (const auto n : sizes)
    {
        res.push(complexity_run(n, f64(n) * f64(n), f64(n), BigO::Auto));
    }
    return res;
}

IB_TEST(compute_big_o_auto_is_decided_by_the_cpu_time)
{
    const auto runs = mixed_runs();
    const auto reports = bench::compute_big_o(runs.as_slice());

    // the CPU time picks the curve, and the real time is fitted with the same one, however badly
    ib::assert_(reports[0].complexity == BigO::N, "the CPU time is linear");
    ib::assert_eq(reports[0].cpu_accumulated_time, 1.0);
    ib::assert_eq(reports[1].cpu_accumulated_time, 0.0);
    ib::assert_(reports[1].real_accumulated_time > 0.0, "the real time is no line");
}

IB_TEST(compute_big_o_auto_is_decided_by_the_real_time_of_a_manual_benchmark)
{
    auto runs = mixed_runs();
    for (auto& run : runs)
    {
        run.use_real_time_for_initial_big_o = true;
    }
    const auto reports = bench::compute_big_o(runs.as_slice());

    ib::assert_(reports[0].complexity == BigO::NSquared, "the real time is quadratic");
    ib::assert_eq(reports[0].real_accumulated_time, 1.0);
    ib::assert_eq(reports[1].real_accumulated_time, 0.0);
    ib::assert_(reports[1].cpu_accumulated_time > 0.0, "the CPU time is no parabola");
}

IB_TEST(compute_big_o_divides_by_the_iterations)
{
    // the fit is over the time of one iteration
    auto runs = linear_runs(0.5, 0.25, BigO::N);
    for (auto& run : runs)
    {
        run.iterations = 8;
        run.real_accumulated_time *= 8.0;
        run.cpu_accumulated_time *= 8.0;
    }

    const auto reports = bench::compute_big_o(runs.as_slice());
    ib::assert_eq(reports[0].real_accumulated_time, 0.5);
    ib::assert_eq(reports[0].cpu_accumulated_time, 0.25);
}

// MARK: a family that is run

// the clock of the run that is going on, for the benchmark bodies
static auto complexity_clock() -> testing::FakeClock*&
{
    static testing::FakeClock* clock = nullptr;
    return clock;
}

// an iteration at N takes N / 2^24 seconds of wall time and half of that of CPU time
static constexpr f64 REAL_PER_N = 1.0 / 16777216.0;

static void linear_in_n(State& state)
{
    for (auto _ : state)
    {
        const auto real = f64(state.range(0)) * REAL_PER_N;
        complexity_clock()->advance(real, real / 2.0);
    }
    state.set_complexity_n(state.range(0));
}

static void linear_in_n_and_fails_at_2048(State& state)
{
    if (state.range(0) == 2048)
    {
        state.skip_with_error("no result at 2048");
        return;
    }
    linear_in_n(state);
}

// keeps a copy of everything it is handed, group by group
struct ComplexityCollector
{
    Vec<Vec<Run>> groups;

public:
    auto report_context(const Context&) -> bool { return true; }

    void report_runs(Slice<const Run> reports)
    {
        auto group = Vec<Run>{};
        for (const auto& run : reports)
        {
            group.push(run.clone());
        }
        groups.push(mem::move(group));
    }

    void finalize() {}

    void list(Slice<const Instance>) {}

    // the reports of all groups in the order they came
    auto names() const -> Vec<String>
    {
        auto res = Vec<String>{};
        for (const auto& group : groups)
        {
            for (const auto& run : group)
            {
                res.push(run.benchmark_name());
            }
        }
        return res;
    }

    // the report called `name`, which has to be there
    auto find(Str name) const -> const Run&
    {
        for (const auto& group : groups)
        {
            for (const auto& run : group)
            {
                if (run.benchmark_name() == name)
                {
                    return run;
                }
            }
        }
        ib::assert_(false, "there is no report called `{}`", name);
        return groups[0][0];
    }
};

// runs every benchmark of `reg` on a fake clock, one iteration each unless the benchmark says otherwise
static auto run_family(const Registry& reg, i32 repetitions = 1) -> ComplexityCollector
{
    auto fake = testing::FakeClock{};
    complexity_clock() = &fake;

    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err), "the registry expands");

    auto opts = RunOptions{};
    opts.min_time = BenchTime::of_iters(1);
    opts.repetitions = repetitions;
    opts.clock = fake.clock();

    auto collector = ComplexityCollector{};
    bench::run_benchmarks(instances.as_slice(), opts, Context{}, Dyn<Reporter>{collector}, nullptr);

    complexity_clock() = nullptr;
    return collector;
}

template <usize N>
static void assert_report_names(
    const ComplexityCollector& collector, const Str (&expected)[N], ib::test::Loc loc = ib::test::Loc::current())
{
    const auto names = collector.names();
    ib::assert_eq(names.len(), N, loc);
    for (auto i = usize{0}; i < N; ++i)
    {
        ib::assert_eq(names[i], expected[i], loc);
    }
}

IB_TEST(complexity_of_a_family_follows_its_last_run)
{
    auto reg = Registry{};
    reg.add("linear", linear_in_n).range_multiplier(2).range(1024, 8192).complexity(BigO::N);

    const auto collector = run_family(reg);

    const Str expected[] = {"linear/1024", "linear/2048", "linear/4096", "linear/8192", "linear_BigO", "linear_RMS"};
    assert_report_names(collector, expected);

    // the two reports of the fit come as the aggregates of the last instance
    ib::assert_eq(collector.groups.len(), 5U);
    ib::assert_eq(collector.groups[4].len(), 2U);

    const auto& big_o = collector.find("linear_BigO");
    ib::assert_(big_o.complexity == BigO::N, "the curve that was asked for");
    ib::assert_eq(big_o.real_accumulated_time, REAL_PER_N);
    ib::assert_eq(big_o.cpu_accumulated_time, REAL_PER_N / 2.0);
    ib::assert_eq(big_o.family_index, i64{0});

    const auto& rms = collector.find("linear_RMS");
    ib::assert_eq(rms.real_accumulated_time, 0.0);
    ib::assert_eq(rms.cpu_accumulated_time, 0.0);
}

IB_TEST(complexity_of_a_family_finds_the_curve)
{
    auto reg = Registry{};
    reg.add("linear", linear_in_n).range_multiplier(2).range(1024, 8192).complexity();

    const auto collector = run_family(reg);
    ib::assert_(collector.find("linear_BigO").complexity == BigO::N, "the automatic fit finds the line");
    ib::assert_eq(collector.find("linear_BigO").cpu_accumulated_time, REAL_PER_N / 2.0);
}

IB_TEST(complexity_is_fitted_per_family)
{
    auto reg = Registry{};
    reg.add("plain", linear_in_n).arg(8);
    reg.add("first", linear_in_n).arg(1024).arg(2048).complexity(BigO::N);
    reg.add("second", linear_in_n).arg(16).arg(32).arg(64).complexity(BigO::N);

    const auto collector = run_family(reg);

    // a family without a complexity gets no fit, the others get theirs after their own last run
    const Str expected[] = {
        "plain/8",
        "first/1024",
        "first/2048",
        "first_BigO",
        "first_RMS",
        "second/16",
        "second/32",
        "second/64",
        "second_BigO",
        "second_RMS",
    };
    assert_report_names(collector, expected);

    ib::assert_eq(collector.find("first_BigO").family_index, i64{1});
    ib::assert_eq(collector.find("second_BigO").family_index, i64{2});
    ib::assert_eq(collector.find("second_BigO").real_accumulated_time, REAL_PER_N);
}

IB_TEST(complexity_of_a_repeated_family_is_fitted_over_all_repetitions)
{
    auto reg = Registry{};
    reg.add("linear", linear_in_n).arg(1024).arg(2048).complexity(BigO::N);

    const auto collector = run_family(reg, 2);

    // every instance reports its two repetitions and its aggregates; the fit closes the last instance
    ib::assert_eq(collector.groups.len(), 4U);
    ib::assert_eq(collector.groups[0].len(), 2U);
    ib::assert_eq(collector.groups[2].len(), 2U);

    const auto& last = collector.groups[3];
    ib::assert_eq(last[last.len() - 2].benchmark_name(), Str{"linear_BigO"});
    ib::assert_eq(last[last.len() - 1].benchmark_name(), Str{"linear_RMS"});
    ib::assert_eq(last[0].benchmark_name(), Str{"linear/2048_mean"});

    // the first instance has its own aggregates and no fit yet
    for (const auto& run : collector.groups[1])
    {
        ib::assert_(!run.report_big_o && !run.report_rms, "the fit waits for the last instance");
    }

    ib::assert_eq(collector.find("linear_BigO").repetitions, i64{2});
    ib::assert_eq(collector.find("linear_BigO").real_accumulated_time, REAL_PER_N);
}

IB_TEST(complexity_leaves_out_a_run_that_failed)
{
    auto reg = Registry{};
    reg.add("linear", linear_in_n_and_fails_at_2048).range_multiplier(2).range(1024, 8192).complexity(BigO::N);

    const auto collector = run_family(reg);

    // the failed run is reported as such, and the fit is over the three that are left
    const Str expected[] = {"linear/1024", "linear/2048", "linear/4096", "linear/8192", "linear_BigO", "linear_RMS"};
    assert_report_names(collector, expected);
    ib::assert_(collector.find("linear/2048").skipped == Skipped::WithError, "the run at 2048 failed");
    ib::assert_eq(collector.find("linear_BigO").real_accumulated_time, REAL_PER_N);
    ib::assert_eq(collector.find("linear_RMS").real_accumulated_time, 0.0);
}

IB_TEST(complexity_needs_two_runs_that_succeeded)
{
    auto reg = Registry{};
    reg.add("linear", linear_in_n_and_fails_at_2048).arg(1024).arg(2048).complexity(BigO::N);

    const auto collector = run_family(reg);

    const Str expected[] = {"linear/1024", "linear/2048"};
    assert_report_names(collector, expected);
}

}  // namespace ib::bench::test
