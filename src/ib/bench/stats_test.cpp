// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: the first four tests are ported from Google Benchmark's test/statistics_gtest.cc to the ib standard
// library (no STL); the others are new. See docs/THIRD_PARTY.md.

#include "ib/bench/stats.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

// MARK: statistics_gtest.cc

IB_TEST(statistics_mean)
{
    const f64 same[] = {42, 42, 42, 42};
    ib::assert_flt_eq(bench::statistics_mean(same), 42.0);

    const f64 steps[] = {1, 2, 3, 4};
    ib::assert_flt_eq(bench::statistics_mean(steps), 2.5);

    const f64 mixed[] = {1, 2, 5, 10, 10, 14};
    ib::assert_flt_eq(bench::statistics_mean(mixed), 7.0);
}

IB_TEST(statistics_median)
{
    const f64 same[] = {42, 42, 42, 42};
    ib::assert_flt_eq(bench::statistics_median(same), 42.0);

    const f64 steps[] = {1, 2, 3, 4};
    ib::assert_flt_eq(bench::statistics_median(steps), 2.5);

    const f64 mixed[] = {1, 2, 5, 10, 10};
    ib::assert_flt_eq(bench::statistics_median(mixed), 5.0);
}

IB_TEST(statistics_stddev)
{
    const f64 same[] = {101, 101, 101, 101};
    ib::assert_flt_eq(bench::statistics_stddev(same), 0.0);

    const f64 steps[] = {1, 2, 3};
    ib::assert_flt_eq(bench::statistics_stddev(steps), 1.0);

    const f64 mixed[] = {2.5, 2.4, 3.3, 4.2, 5.1};
    ib::assert_flt_eq(bench::statistics_stddev(mixed), 1.151086443322134);
}

IB_TEST(statistics_cv)
{
    const f64 same[] = {101, 101, 101, 101};
    ib::assert_flt_eq(bench::statistics_cv(same), 0.0);

    const f64 steps[] = {1, 2, 3};
    ib::assert_flt_eq(bench::statistics_cv(steps), 1.0 / 2.0);

    const f64 mixed[] = {2.5, 2.4, 3.3, 4.2, 5.1};
    ib::assert_flt_eq(bench::statistics_cv(mixed), 0.32888184094918121, 1e-15);
}

// MARK: the edges

IB_TEST(statistics_of_nothing_are_zero)
{
    const auto none = Slice<const f64>{};
    ib::assert_flt_eq(bench::statistics_mean(none), 0.0);
    ib::assert_flt_eq(bench::statistics_median(none), 0.0);
    ib::assert_flt_eq(bench::statistics_stddev(none), 0.0);
    ib::assert_flt_eq(bench::statistics_cv(none), 0.0);
    ib::assert_flt_eq(bench::statistics_min(none), 0.0);
    ib::assert_flt_eq(bench::statistics_max(none), 0.0);
}

IB_TEST(statistics_of_one_value)
{
    const f64 one[] = {7.5};
    ib::assert_flt_eq(bench::statistics_mean(one), 7.5);
    ib::assert_flt_eq(bench::statistics_median(one), 7.5);
    ib::assert_flt_eq(bench::statistics_min(one), 7.5);
    ib::assert_flt_eq(bench::statistics_max(one), 7.5);

    // one value has no spread to speak of
    ib::assert_flt_eq(bench::statistics_stddev(one), 0.0);
    ib::assert_flt_eq(bench::statistics_cv(one), 0.0);
}

IB_TEST(statistics_median_does_not_depend_on_the_order)
{
    const f64 odd[] = {9, 1, 8, 2, 7, 3, 6};
    ib::assert_flt_eq(bench::statistics_median(odd), 6.0);

    const f64 even[] = {9, 1, 8, 2, 7, 3};
    ib::assert_flt_eq(bench::statistics_median(even), 5.0);

    const f64 two[] = {4, 10};
    ib::assert_flt_eq(bench::statistics_median(two), 7.0);

    const f64 with_duplicates[] = {5, 1, 5, 1, 5, 1, 5, 1, 5};
    ib::assert_flt_eq(bench::statistics_median(with_duplicates), 5.0);
}

IB_TEST(statistics_median_of_many_values)
{
    // 0, 37, 74, ... mod 1009 visits every value below 1009 once, in no particular order
    auto vals = Vec<f64>{};
    for (auto i = 0; i < 1009; ++i)
    {
        vals.push(f64((i * 37) % 1009));
    }
    ib::assert_flt_eq(bench::statistics_median(vals.as_slice()), 504.0);
    ib::assert_flt_eq(bench::statistics_min(vals.as_slice()), 0.0);
    ib::assert_flt_eq(bench::statistics_max(vals.as_slice()), 1008.0);
    ib::assert_flt_eq(bench::statistics_mean(vals.as_slice()), 504.0);
}

IB_TEST(statistics_median_leaves_its_input_alone)
{
    const f64 vals[] = {3, 1, 2};
    ib::assert_flt_eq(bench::statistics_median(vals), 2.0);
    ib::assert_flt_eq(vals[0], 3.0);
    ib::assert_flt_eq(vals[1], 1.0);
    ib::assert_flt_eq(vals[2], 2.0);
}

IB_TEST(statistics_min_and_max)
{
    const f64 vals[] = {2.5, -1.0, 9.25, 0.0, 9.0};
    ib::assert_flt_eq(bench::statistics_min(vals), -1.0);
    ib::assert_flt_eq(bench::statistics_max(vals), 9.25);
}

IB_TEST(statistics_cv_of_a_zero_mean_is_zero)
{
    const f64 vals[] = {-1.0, 1.0, -2.0, 2.0};
    ib::assert_flt_eq(bench::statistics_cv(vals), 0.0);
}

IB_TEST(statistics_stddev_is_the_sample_deviation)
{
    // 2, 4, 4, 4, 5, 5, 7, 9: mean 5, squared deviations sum to 32, over n - 1 = 7
    const f64 vals[] = {2, 4, 4, 4, 5, 5, 7, 9};
    ib::assert_flt_eq(bench::statistics_stddev(vals), 2.138089935299395);
}

// MARK: compute_stats

static auto default_statistics() -> Slice<const Statistics>
{
    static const Statistics STATS[] = {
        Statistics{String::from("mean"), bench::statistics_mean, StatisticUnit::Time},
        Statistics{String::from("median"), bench::statistics_median, StatisticUnit::Time},
        Statistics{String::from("stddev"), bench::statistics_stddev, StatisticUnit::Time},
        Statistics{String::from("cv"), bench::statistics_cv, StatisticUnit::Percentage},
    };
    return Slice<const Statistics>{STATS};
}

// a repetition of "f/8" that took `real` and `cpu` seconds for 100 iterations
static auto repetition(i64 index, f64 real, f64 cpu) -> Run
{
    auto run = Run{};
    run.run_name.function_name = String::from("f");
    run.run_name.args = String::from("8");
    run.family_index = 3;
    run.per_family_instance_index = 1;
    run.iterations = 100;
    run.threads = 1;
    run.repetition_index = index;
    run.repetitions = 3;
    run.time_unit = TimeUnit::Microsecond;
    run.real_accumulated_time = real;
    run.cpu_accumulated_time = cpu;
    run.statistics = default_statistics();
    return run;
}

IB_TEST(compute_stats_needs_two_successful_runs)
{
    auto runs = Vec<Run>{};
    ib::assert_eq(bench::compute_stats(runs.as_slice()).len(), 0U);

    runs.push(repetition(0, 1.0, 1.0));
    ib::assert_eq(bench::compute_stats(runs.as_slice()).len(), 0U);

    auto skipped = repetition(1, 0.0, 0.0);
    skipped.skipped = Skipped::WithError;
    runs.push(mem::move(skipped));
    ib::assert_eq(bench::compute_stats(runs.as_slice()).len(), 0U);

    runs.push(repetition(2, 2.0, 2.0));
    ib::assert_eq(bench::compute_stats(runs.as_slice()).len(), 4U);
}

IB_TEST(compute_stats_makes_one_aggregate_per_statistic)
{
    auto runs = Vec<Run>{};
    runs.push(repetition(0, 1.0, 0.5));
    runs.push(repetition(1, 2.0, 1.0));
    runs.push(repetition(2, 6.0, 3.0));

    const auto stats = bench::compute_stats(runs.as_slice());
    ib::assert_eq(stats.len(), 4U);

    const Str names[] = {"f/8_mean", "f/8_median", "f/8_stddev", "f/8_cv"};
    for (auto i = usize{0}; i < 4; ++i)
    {
        const auto& stat = stats[i];
        ib::assert_eq(stat.benchmark_name(), names[i]);
        ib::assert_(stat.run_type == Run::RunType::Aggregate, "the report is an aggregate");
        ib::assert_eq(stat.family_index, 3);
        ib::assert_eq(stat.per_family_instance_index, 1);
        ib::assert_eq(stat.threads, 1);
        ib::assert_eq(stat.repetitions, 3);
        ib::assert_eq(stat.repetition_index, Run::NO_REPETITION_INDEX);
        ib::assert_(stat.time_unit == TimeUnit::Microsecond, "an aggregate keeps the unit of its runs");

        // an aggregate counts the repetitions it was computed from, not their iterations
        ib::assert_eq(stat.iterations, 3);
    }
}

IB_TEST(compute_stats_scales_times_to_the_repetition_count)
{
    auto runs = Vec<Run>{};
    runs.push(repetition(0, 1.0, 0.5));
    runs.push(repetition(1, 2.0, 1.0));
    runs.push(repetition(2, 6.0, 3.0));

    const auto stats = bench::compute_stats(runs.as_slice());

    // The mean of the accumulated times is 3 s for 100 iterations. Reported per "iteration" of an aggregate
    // with a count of 3, that has to come out as the same 0.03 s: 3 s * 3 / 100, divided by 3.
    const auto& mean = stats[0];
    ib::assert_flt_eq(mean.real_accumulated_time, 3.0 * 3.0 / 100.0);
    ib::assert_flt_eq(mean.cpu_accumulated_time, 1.5 * 3.0 / 100.0);
    ib::assert_flt_eq(mean.get_adjusted_real_time(), 0.03 * 1e6, 1e-9);

    const auto& median = stats[1];
    ib::assert_flt_eq(median.get_adjusted_real_time(), 0.02 * 1e6, 1e-9);
    ib::assert_flt_eq(median.get_adjusted_cpu_time(), 0.01 * 1e6, 1e-9);

    // the deviation of 1, 2, 6 is sqrt(7)
    const auto& stddev = stats[2];
    ib::assert_flt_eq(stddev.get_adjusted_real_time(), 2.6457513110645907 / 100.0 * 1e6, 1e-6);
}

IB_TEST(compute_stats_leaves_percentages_unscaled)
{
    auto runs = Vec<Run>{};
    runs.push(repetition(0, 1.0, 0.5));
    runs.push(repetition(1, 2.0, 1.0));
    runs.push(repetition(2, 6.0, 3.0));

    const auto stats = bench::compute_stats(runs.as_slice());

    // sqrt(7) / 3, for both clocks: the CPU times are the real ones halved
    const auto& cv = stats[3];
    ib::assert_(cv.aggregate_unit == StatisticUnit::Percentage, "the coefficient of variation is a percentage");
    ib::assert_flt_eq(cv.real_accumulated_time, 0.8819171036881969);
    ib::assert_flt_eq(cv.cpu_accumulated_time, 0.8819171036881969);
}

IB_TEST(compute_stats_of_identical_repetitions)
{
    auto runs = Vec<Run>{};
    for (auto i = 0; i < 4; ++i)
    {
        runs.push(repetition(i, 0.5, 0.25));
    }

    const auto stats = bench::compute_stats(runs.as_slice());
    ib::assert_flt_eq(stats[0].get_adjusted_real_time(), 5000.0);
    ib::assert_flt_eq(stats[1].get_adjusted_real_time(), 5000.0);
    ib::assert_flt_eq(stats[2].real_accumulated_time, 0.0);
    ib::assert_flt_eq(stats[3].real_accumulated_time, 0.0);
}

IB_TEST(compute_stats_skips_the_runs_that_were_skipped)
{
    auto runs = Vec<Run>{};
    runs.push(repetition(0, 1.0, 1.0));

    auto failed = repetition(1, 100.0, 100.0);
    failed.skipped = Skipped::WithError;
    runs.push(mem::move(failed));

    runs.push(repetition(2, 3.0, 3.0));

    const auto stats = bench::compute_stats(runs.as_slice());
    ib::assert_eq(stats.len(), 4U);

    // two runs went in: the count is 2 and the failed run's time is not in the mean
    ib::assert_eq(stats[0].iterations, 2);
    ib::assert_flt_eq(stats[0].real_accumulated_time, 2.0 * 2.0 / 100.0);
}

IB_TEST(compute_stats_aggregates_the_counters)
{
    auto runs = Vec<Run>{};
    const f64 hits[] = {10.0, 20.0, 60.0};
    for (auto i = 0; i < 3; ++i)
    {
        auto run = repetition(i, 1.0, 1.0);
        run.counters.set("hits", Counter{hits[i], Counter::IS_RATE, Counter::OneK::Is1024});
        run.counters.set("fixed", Counter{5.0});
        runs.push(mem::move(run));
    }

    const auto stats = bench::compute_stats(runs.as_slice());

    // counters are aggregated as they are: they were scaled when the runs were made
    const auto mean_hits = stats[0].counters.find("hits");
    ib::assert_(mean_hits.is_some(), "the aggregate has the counter");
    ib::assert_flt_eq(mean_hits->value, 30.0);
    ib::assert_eq(mean_hits->flags, Counter::IS_RATE);
    ib::assert_(mean_hits->one_k == Counter::OneK::Is1024, "the aggregate keeps the counter's unit base");

    ib::assert_flt_eq(stats[1].counters.find("hits")->value, 20.0);
    ib::assert_flt_eq(stats[0].counters.find("fixed")->value, 5.0);
    ib::assert_flt_eq(stats[2].counters.find("fixed")->value, 0.0);
    ib::assert_flt_eq(stats[3].counters.find("fixed")->value, 0.0);
}

IB_TEST(compute_stats_keeps_a_label_all_runs_share)
{
    auto runs = Vec<Run>{};
    for (auto i = 0; i < 3; ++i)
    {
        auto run = repetition(i, 1.0, 1.0);
        run.report_label = String::from("cold");
        runs.push(mem::move(run));
    }
    ib::assert_eq(bench::compute_stats(runs.as_slice())[0].report_label, Str{"cold"});

    runs[2].report_label = String::from("warm");
    ib::assert_eq(bench::compute_stats(runs.as_slice())[0].report_label, Str{""});
}

IB_TEST(compute_stats_uses_the_statistics_of_the_benchmark)
{
    static const Statistics ONLY_MAX[] = {
        Statistics{String::from("max"), bench::statistics_max, StatisticUnit::Time},
    };

    auto runs = Vec<Run>{};
    for (auto i = 0; i < 3; ++i)
    {
        auto run = repetition(i, f64(i + 1), f64(i + 1));
        run.statistics = Slice<const Statistics>{ONLY_MAX};
        runs.push(mem::move(run));
    }

    const auto stats = bench::compute_stats(runs.as_slice());
    ib::assert_eq(stats.len(), 1U);
    ib::assert_eq(stats[0].benchmark_name(), Str{"f/8_max"});
    ib::assert_flt_eq(stats[0].real_accumulated_time, 3.0 * 3.0 / 100.0);
}

}  // namespace ib::bench::test
