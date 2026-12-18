// Copyright 2016 Ismael Jimenez Martinez. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/complexity.cc to the ib standard library (no STL); the curves 2^N
// and N! are additions. See docs/THIRD_PARTY.md.
//
// Source project : https://github.com/ismaelJimenez/cpp.leastsq
// Adapted to be used with google benchmark

#include "ib/bench/complexity.hpp"

#include "ib/bench/math.hpp"

namespace ib::bench
{

namespace detail
{

// The largest N whose factorial is a finite f64.
static constexpr ComplexityN MAX_FACTORIAL_N = 170;

static auto curve_n(ComplexityN n) -> f64
{
    return f64(n);
}

static auto curve_n_squared(ComplexityN n) -> f64
{
    return detail::math_pow(f64(n), 2.0);
}

static auto curve_n_cubed(ComplexityN n) -> f64
{
    return detail::math_pow(f64(n), 3.0);
}

static auto curve_log_n(ComplexityN n) -> f64
{
    return detail::math_log2(f64(n));
}

static auto curve_n_log_n(ComplexityN n) -> f64
{
    return f64(n) * detail::math_log2(f64(n));
}

static auto curve_two_pow_n(ComplexityN n) -> f64
{
    // past the largest exponent of an f64 the power is infinite, which takes the curve out of an automatic fit
    constexpr auto MAX_EXP = ComplexityN{1023};
    constexpr auto MIN_EXP = ComplexityN{-1074};
    if (n > MAX_EXP)
    {
        return detail::math_inf();
    }
    if (n < MIN_EXP)
    {
        return 0.0;
    }
    return detail::math_ldexp(1.0, i32(n));
}

static auto curve_factorial(ComplexityN n) -> f64
{
    if (n > MAX_FACTORIAL_N)
    {
        return detail::math_inf();
    }

    auto res = 1.0;
    for (auto i = ComplexityN{2}; i <= n; ++i)
    {
        res *= f64(i);
    }
    return res;
}

static auto curve_one(ComplexityN) -> f64
{
    return 1.0;
}

auto fitting_curve(BigO complexity) -> BigOFunc
{
    switch (complexity)
    {
        case BigO::N:
            return curve_n;
        case BigO::NSquared:
            return curve_n_squared;
        case BigO::NCubed:
            return curve_n_cubed;
        case BigO::LogN:
            return curve_log_n;
        case BigO::NLogN:
            return curve_n_log_n;
        case BigO::TwoPowN:
            return curve_two_pow_n;
        case BigO::Factorial:
            return curve_factorial;
        case BigO::O1:
        case BigO::None:
        case BigO::Auto:
        case BigO::Lambda:
            break;
    }
    return curve_one;
}

// Find the coefficient for the high-order term in the running time, by minimizing the sum of squares of
// relative error, for the fitting curve given by the function.
//
// For a deeper explanation on the algorithm logic, please refer to
// https://en.wikipedia.org/wiki/Least_squares#Least_squares,_regression_analysis_and_statistics
auto minimal_least_sq(Slice<const ComplexityN> n, Slice<const f64> time, BigOFunc fitting_curve) -> LeastSq
{
    ib::assert_eq(n.len(), time.len());

    auto sigma_gn_squared = 0.0;
    auto sigma_time = 0.0;
    auto sigma_time_gn = 0.0;

    // calculate the least square fitting parameter
    for (auto i = usize{0}; i < n.len(); ++i)
    {
        const auto gn_i = fitting_curve(n[i]);
        sigma_gn_squared += gn_i * gn_i;
        sigma_time += time[i];
        sigma_time_gn += time[i] * gn_i;
    }

    auto res = LeastSq{};
    res.complexity = BigO::Lambda;

    // calculate the complexity
    res.coef = sigma_time_gn / sigma_gn_squared;

    // calculate the RMS
    auto rms = 0.0;
    for (auto i = usize{0}; i < n.len(); ++i)
    {
        const auto fit = res.coef * fitting_curve(n[i]);
        const auto miss = time[i] - fit;
        rms += miss * miss;
    }

    // normalize the RMS by the mean of the observed values
    const auto mean = sigma_time / f64(n.len());
    res.rms = mean == 0.0 ? 0.0 : detail::math_sqrt(rms / f64(n.len())) / mean;

    return res;
}

// whether `curve` has a finite value at every N: one that has not cannot be fitted
static auto is_finite_at(BigOFunc curve, Slice<const ComplexityN> n) -> bool
{
    for (const auto n_i : n)
    {
        const auto val = curve(n_i);
        if (__builtin_isnan(val) || __builtin_isinf(val))
        {
            return false;
        }
    }
    return true;
}

auto minimal_least_sq(Slice<const ComplexityN> n, Slice<const f64> time, BigO complexity) -> LeastSq
{
    ib::assert_eq(n.len(), time.len());
    ib::assert_(n.len() >= 2, "bench: a complexity fit needs two runs at least, there are {}", n.len());
    ib::assert_(complexity != BigO::None, "bench: a complexity fit needs a curve");

    if (complexity != BigO::Auto)
    {
        auto fit = detail::minimal_least_sq(n, time, detail::fitting_curve(complexity));
        fit.complexity = complexity;
        return fit;
    }

    // The curves upstream tries, in its order, then the two this port adds. An earlier curve wins a tie.
    static constexpr BigO FIT_CURVES[] = {
        BigO::LogN,
        BigO::N,
        BigO::NLogN,
        BigO::NSquared,
        BigO::NCubed,
        BigO::TwoPowN,
        BigO::Factorial,
    };

    // take the constant as the default best fitting curve
    auto best_fit = detail::minimal_least_sq(n, time, detail::fitting_curve(BigO::O1));
    best_fit.complexity = BigO::O1;

    // compute all possible fitting curves and stick to the best one
    for (const auto curve : FIT_CURVES)
    {
        const auto curve_fn = detail::fitting_curve(curve);

        // 2^N and N! leave the range of an f64 quickly, and a curve that is infinite somewhere fits nothing
        if (!detail::is_finite_at(curve_fn, n))
        {
            continue;
        }

        auto current_fit = detail::minimal_least_sq(n, time, curve_fn);
        if (current_fit.rms < best_fit.rms)
        {
            best_fit = current_fit;
            best_fit.complexity = curve;
        }
    }

    return best_fit;
}

}  // namespace detail

auto compute_big_o(Slice<const Run> reports) -> Vec<Run>
{
    auto results = Vec<Run>{};

    if (reports.len() < 2)
    {
        return results;
    }

    // accumulators
    auto n = Vec<ComplexityN>{};
    auto real_time = Vec<f64>{};
    auto cpu_time = Vec<f64>{};

    // populate the accumulators
    for (const auto& run : reports)
    {
        ib::assert_(run.complexity_n > 0,
            "bench: the run `{}` has no complexity N. Did you forget to call set_complexity_n?", run.benchmark_name());
        n.push(run.complexity_n);
        real_time.push(run.real_accumulated_time / f64(run.iterations));
        cpu_time.push(run.cpu_accumulated_time / f64(run.iterations));
    }

    auto result_cpu = LeastSq{};
    auto result_real = LeastSq{};

    const auto& first = reports[0];
    if (first.complexity == BigO::Lambda)
    {
        result_cpu = detail::minimal_least_sq(n.as_slice(), cpu_time.as_slice(), first.complexity_lambda);
        result_real = detail::minimal_least_sq(n.as_slice(), real_time.as_slice(), first.complexity_lambda);
    }
    else
    {
        // The curve is settled on one of the two times, and the other time is fitted with the same curve: the CPU
        // time decides, unless the benchmark is timed by hand, where the real time is the one that was set.
        auto initial_big_o = first.complexity;
        if (first.use_real_time_for_initial_big_o)
        {
            result_real = detail::minimal_least_sq(n.as_slice(), real_time.as_slice(), initial_big_o);
            initial_big_o = result_real.complexity;
        }
        result_cpu = detail::minimal_least_sq(n.as_slice(), cpu_time.as_slice(), initial_big_o);
        initial_big_o = result_cpu.complexity;
        if (!first.use_real_time_for_initial_big_o)
        {
            result_real = detail::minimal_least_sq(n.as_slice(), real_time.as_slice(), initial_big_o);
        }
    }

    // drop the 'args' when reporting complexity
    auto run_name = first.run_name.clone();
    run_name.args.clear();

    // get the data from the accumulator to the reports
    auto big_o = Run{};
    big_o.run_name = run_name.clone();
    big_o.family_index = first.family_index;
    big_o.per_family_instance_index = first.per_family_instance_index;
    big_o.run_type = Run::RunType::Aggregate;
    big_o.repetitions = first.repetitions;
    big_o.repetition_index = Run::NO_REPETITION_INDEX;
    big_o.threads = first.threads;
    big_o.aggregate_name = String::from("BigO");
    big_o.aggregate_unit = StatisticUnit::Time;
    big_o.report_label = first.report_label.clone();
    big_o.iterations = 0;
    big_o.real_accumulated_time = result_real.coef;
    big_o.cpu_accumulated_time = result_cpu.coef;
    big_o.report_big_o = true;
    big_o.complexity = result_cpu.complexity;
    big_o.time_unit = first.time_unit;

    // All the time results are reported after being multiplied by the time unit multiplier. But since the RMS is
    // a relative quantity it should not be multiplied at all. So, here, we _divide_ it by the multiplier so that
    // when it is multiplied later the result is the correct one.
    const auto multiplier = bench::time_unit_multiplier(first.time_unit);

    auto rms = Run{};
    rms.run_name = mem::move(run_name);
    rms.family_index = first.family_index;
    rms.per_family_instance_index = first.per_family_instance_index;
    rms.run_type = Run::RunType::Aggregate;
    rms.aggregate_name = String::from("RMS");
    rms.aggregate_unit = StatisticUnit::Percentage;
    rms.report_label = big_o.report_label.clone();
    rms.iterations = 0;
    rms.repetition_index = Run::NO_REPETITION_INDEX;
    rms.repetitions = first.repetitions;
    rms.threads = first.threads;
    rms.real_accumulated_time = result_real.rms / multiplier;
    rms.cpu_accumulated_time = result_cpu.rms / multiplier;
    rms.report_rms = true;
    rms.complexity = result_cpu.complexity;

    // don't forget to keep the time unit, or we won't be able to recover the correct value
    rms.time_unit = first.time_unit;

    results.push(mem::move(big_o));
    results.push(mem::move(rms));
    return results;
}

}  // namespace ib::bench
