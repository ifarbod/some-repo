// Copyright 2016 Ismael Jimenez Martinez. All rights reserved.
// Copyright 2017 Roman Lebedev. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/statistics.cc to the ib standard library (no STL); the minimum
// and the maximum are additions. See docs/THIRD_PARTY.md.

#include "ib/bench/stats.hpp"

#include "ib/bench/math.hpp"

namespace ib::bench
{

static auto square_root(f64 x) -> f64
{
    // imprecision in what was computed before can leave a tiny negative number here
    if (x < 0.0)
    {
        return 0.0;
    }
    return detail::math_sqrt(x);
}

// `ib` has no sort. Heapsort needs no recursion and no extra memory, and the inputs here are one value per
// repetition.
static void sort_ascending(Slice<f64> v)
{
    const auto sift_down = [&](usize start, usize end)
    {
        auto root = start;
        while (2 * root + 1 < end)
        {
            auto child = 2 * root + 1;
            if (child + 1 < end && v[child] < v[child + 1])
            {
                child += 1;
            }
            if (!(v[root] < v[child]))
            {
                return;
            }
            v.swap(root, child);
            root = child;
        }
    };

    const auto n = v.len();
    for (auto start = n / 2; start > 0; --start)
    {
        sift_down(start - 1, n);
    }
    for (auto end = n; end > 1; --end)
    {
        v.swap(0, end - 1);
        sift_down(0, end - 1);
    }
}

static auto sum(Slice<const f64> v) -> f64
{
    auto res = 0.0;
    for (const auto x : v)
    {
        res += x;
    }
    return res;
}

static auto sum_squares(Slice<const f64> v) -> f64
{
    auto res = 0.0;
    for (const auto x : v)
    {
        res += x * x;
    }
    return res;
}

auto statistics_mean(Slice<const f64> v) -> f64
{
    // The mean of no values is 0: their sum over a count of one. The count is put right and not tested for,
    // because MSVC has this function inline where the slice is known to be empty, and then warns of the
    // division by its length although a test keeps it from happening.
    const auto count = v.is_empty() ? usize{1} : v.len();
    return sum(v) * (1.0 / f64(count));
}

auto statistics_median(Slice<const f64> v) -> f64
{
    if (v.len() < 3)
    {
        return bench::statistics_mean(v);
    }

    auto copy = Vec<f64>::from(v);
    sort_ascending(copy.as_mut_slice());

    const auto center = v.len() / 2;
    if (v.len() % 2 == 1)
    {
        return copy[center];
    }
    return (copy[center] + copy[center - 1]) / 2.0;
}

auto statistics_stddev(Slice<const f64> v) -> f64
{
    const auto mean = bench::statistics_mean(v);
    if (v.is_empty())
    {
        return mean;
    }

    // the sample standard deviation is undefined for a single value
    if (v.len() == 1)
    {
        return 0.0;
    }

    // two values at least from here on, and the count says so itself: see `statistics_mean`
    const auto n = f64(v.len() < 2 ? usize{2} : v.len());
    const auto avg_squares = sum_squares(v) * (1.0 / n);
    return square_root(n / (n - 1.0) * (avg_squares - mean * mean));
}

auto statistics_cv(Slice<const f64> v) -> f64
{
    if (v.len() < 2)
    {
        return 0.0;
    }

    const auto stddev = bench::statistics_stddev(v);
    const auto mean = bench::statistics_mean(v);

    if (mean == 0.0)
    {
        return 0.0;
    }

    return stddev / mean;
}

auto statistics_min(Slice<const f64> v) -> f64
{
    if (v.is_empty())
    {
        return 0.0;
    }

    auto res = v[0];
    for (const auto x : v)
    {
        res = cmp::min(res, x);
    }
    return res;
}

auto statistics_max(Slice<const f64> v) -> f64
{
    if (v.is_empty())
    {
        return 0.0;
    }

    auto res = v[0];
    for (const auto x : v)
    {
        res = cmp::max(res, x);
    }
    return res;
}

// one counter of the repetitions: what it is, and its value in each of them
struct CounterStat
{
    String name;
    Counter c;
    Vec<f64> s;
};

static auto find_stat(Slice<CounterStat> stats, Str name) -> Option<CounterStat&>
{
    for (auto& stat : stats)
    {
        if (stat.name == name)
        {
            return stat;
        }
    }
    return {};
}

static auto is_successful(const Run& run) -> bool
{
    return run.skipped == Skipped::No;
}

auto compute_stats(Slice<const Run> reports) -> Vec<Run>
{
    auto results = Vec<Run>{};

    auto successful_count = usize{0};
    auto successful_run = ptr::null<const Run>();
    for (const auto& run : reports)
    {
        if (!is_successful(run))
        {
            continue;
        }
        successful_count += 1;
        if (successful_run == nullptr)
        {
            successful_run = &run;
        }
    }

    if (successful_count < 2)
    {
        // a single run has nothing to aggregate
        return results;
    }

    auto real_accumulated_time_stat = Vec<f64>::with_capacity(successful_count);
    auto cpu_accumulated_time_stat = Vec<f64>::with_capacity(successful_count);

    // every repetition runs the same number of iterations, so the first run speaks for all
    const auto run_iterations = successful_run->iterations;

    // one accumulator per user counter
    auto counter_stats = Vec<CounterStat>{};
    for (const auto& run : reports)
    {
        if (!is_successful(run))
        {
            continue;
        }
        for (const auto& entry : run.counters.entries())
        {
            if (const auto stat = find_stat(counter_stats.as_mut_slice(), entry.name.as_str()))
            {
                ib::assert_(stat->c.flags == entry.counter.flags,
                    "bench::compute_stats: the counter `{}` changed its flags between repetitions", entry.name);
                continue;
            }
            counter_stats.push(
                CounterStat{entry.name.clone(), entry.counter, Vec<f64>::with_capacity(successful_count)});
        }
    }

    const auto name = successful_run->benchmark_name();
    for (const auto& run : reports)
    {
        ib::assert_(run.benchmark_name() == name, "bench::compute_stats: the runs are of different benchmarks");
        if (!is_successful(run))
        {
            continue;
        }
        ib::assert_(run.iterations == run_iterations,
            "bench::compute_stats: the repetitions of `{}` ran {} and {} iterations", name, run_iterations,
            run.iterations);
        real_accumulated_time_stat.push(run.real_accumulated_time);
        cpu_accumulated_time_stat.push(run.cpu_accumulated_time);

        for (const auto& entry : run.counters.entries())
        {
            auto stat = find_stat(counter_stats.as_mut_slice(), entry.name.as_str());
            stat->s.push(entry.counter.value);
        }
    }

    // the label is only kept when every run has the same one
    auto report_label = successful_run->report_label.as_str();
    for (const auto& run : reports)
    {
        if (!is_successful(run))
        {
            continue;
        }
        if (run.report_label != report_label)
        {
            report_label = "";
            break;
        }
    }

    const auto iteration_rescale_factor = f64(successful_count) / f64(run_iterations);

    for (const auto& stat : successful_run->statistics)
    {
        auto data = Run{};
        data.run_name = successful_run->run_name.clone();
        data.family_index = successful_run->family_index;
        data.per_family_instance_index = successful_run->per_family_instance_index;
        data.run_type = Run::RunType::Aggregate;
        data.threads = successful_run->threads;
        data.repetitions = successful_run->repetitions;
        data.repetition_index = Run::NO_REPETITION_INDEX;
        data.aggregate_name = stat.name.clone();
        data.aggregate_unit = stat.unit;
        data.report_label = String::from(report_label);

        // An aggregate is computed over the repetitions, not over their iterations, which were averaged
        // already: its count is the number of reports it was made from.
        data.iterations = IterationCount(successful_count);

        data.real_accumulated_time = stat.compute(real_accumulated_time_stat.as_slice());
        data.cpu_accumulated_time = stat.compute(cpu_accumulated_time_stat.as_slice());

        if (data.aggregate_unit == StatisticUnit::Time)
        {
            // The times are divided by `iterations` when they are reported, but each of them is the sum over
            // all the iterations of a repetition. To stand for N repetitions rather than M iterations they
            // are scaled by N/M.
            data.real_accumulated_time *= iteration_rescale_factor;
            data.cpu_accumulated_time *= iteration_rescale_factor;
        }

        data.time_unit = successful_run->time_unit;

        // the user counters are scaled already and stay as they are
        for (const auto& counter_stat : counter_stats)
        {
            const auto uc_stat = stat.compute(counter_stat.s.as_slice());
            data.counters.set(counter_stat.name.as_str(), Counter{uc_stat, counter_stat.c.flags, counter_stat.c.one_k});
        }

        results.push(mem::move(data));
    }

    return results;
}

}  // namespace ib::bench
