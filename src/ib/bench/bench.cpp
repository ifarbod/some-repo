// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/benchmark.cc to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/bench/bench.hpp"

#include "ib/bench/runner.hpp"
#include "ib/io/stdio.hpp"

namespace ib::bench
{

namespace detail
{

// volatile, so that a store to it is never elided
static const volatile void* volatile g_force_escape_pointer;

void use_char_pointer(const volatile char* ptr)
{
    g_force_escape_pointer = static_cast<const volatile void*>(ptr);
}

}  // namespace detail

auto version() -> Str
{
    return "v1.10.0-ib";
}

// Reports the results of one instance: every repetition unless only the aggregates were asked for, then the
// aggregates.
static void report(Dyn<Reporter> display_reporter, Reporter::Impl* file_reporter, const RunResults& run_results)
{
    const auto report_one = [&](Reporter::Impl& reporter, bool aggregates_only)
    {
        // without aggregates the repetitions are all there is to show
        aggregates_only = aggregates_only && !run_results.aggregates_only.is_empty();
        if (!aggregates_only)
        {
            reporter.report_runs(run_results.non_aggregates.as_slice());
        }
        if (!run_results.aggregates_only.is_empty())
        {
            reporter.report_runs(run_results.aggregates_only.as_slice());
        }
    };

    report_one(display_reporter, run_results.display_report_aggregates_only);
    if (file_reporter != nullptr)
    {
        report_one(*file_reporter, run_results.file_report_aggregates_only);
    }
}

void run_benchmarks(Slice<const Instance> benchmarks, const RunOptions& opts, Context context,
    Dyn<Reporter> display_reporter, Reporter::Impl* file_reporter)
{
    // The name column is as wide as the longest name, and at least 10. An aggregate appends "_" and the name
    // of its statistic to the name of its benchmark.
    auto might_have_aggregates = opts.repetitions > 1;
    auto name_field_width = usize{10};
    auto stat_field_width = usize{0};
    for (const auto& benchmark : benchmarks)
    {
        name_field_width = cmp::max(name_field_width, benchmark.name().str().len());
        might_have_aggregates = might_have_aggregates || benchmark.repetitions() > 1;

        for (const auto& stat : benchmark.statistics())
        {
            stat_field_width = cmp::max(stat_field_width, stat.name.len());
        }
    }
    if (might_have_aggregates)
    {
        name_field_width += 1 + stat_field_width;
    }
    context.name_field_width = name_field_width;

    if (display_reporter.report_context(context) &&
        (file_reporter == nullptr || file_reporter->report_context(context)))
    {
        for (const auto& benchmark : benchmarks)
        {
            auto runner = Runner{benchmark, opts, nullptr};
            while (runner.has_repeats_remaining())
            {
                runner.do_one_repetition();
            }

            const auto run_results = runner.take_results();
            report(display_reporter, file_reporter, run_results);
        }
    }

    display_reporter.finalize();
    if (file_reporter != nullptr)
    {
        file_reporter->finalize();
    }
}

auto run(i32 argc, const char* argv[]) -> i32
{
    auto list_tests = false;
    for (auto i = 1; i < argc; ++i)
    {
        const auto arg = Str::from_cstr(argv[i]);
        if (arg == "--benchmark_list_tests" || arg == "--benchmark_list_tests=true")
        {
            list_tests = true;
        }
    }

    auto out = io::Stdout{};
    auto err = io::Stderr{};
    auto display_reporter = ConsoleReporter{out, err};

    auto instances = Vec<Instance>{};
    auto find_err = String{};
    const auto found = Registry::global().find(instances, find_err);
    err.write_str(find_err.as_str());
    if (!found)
    {
        return 1;
    }

    if (list_tests)
    {
        display_reporter.list(instances.as_slice());
        return 0;
    }

    const auto date = bench::local_date_time_string();
    auto context = Context{};
    context.date = date.as_str();
    context.executable_name = argc > 0 ? Str::from_cstr(argv[0]) : Str{};

    bench::run_benchmarks(instances.as_slice(), RunOptions{}, context, display_reporter, nullptr);
    return 0;
}

auto time_unit_from_str(Str s) -> Option<TimeUnit>
{
    if (s == "s")
    {
        return TimeUnit::Second;
    }
    if (s == "ms")
    {
        return TimeUnit::Millisecond;
    }
    if (s == "us")
    {
        return TimeUnit::Microsecond;
    }
    if (s == "ns")
    {
        return TimeUnit::Nanosecond;
    }
    return {};
}

}  // namespace ib::bench
