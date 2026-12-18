// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/benchmark.cc to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/bench/bench.hpp"

#include "ib/bench/complexity.hpp"
#include "ib/bench/runner.hpp"
#include "ib/env.hpp"
#include "ib/fs.hpp"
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
        // The runs of a family that asked for a complexity fit are kept until the last of them is done. The
        // families and their runs are counted before anything runs: a record must not move once a runner
        // points at it.
        struct FamilyReports
        {
            i64 family_index;
            PerFamilyRunReports reports;
        };
        auto per_family = Vec<FamilyReports>{};

        const auto reports_for_family_of = [&](const Instance& benchmark) -> PerFamilyRunReports*
        {
            if (benchmark.complexity() == BigO::None)
            {
                return nullptr;
            }
            for (auto& family : per_family)
            {
                if (family.family_index == benchmark.family_index())
                {
                    return &family.reports;
                }
            }
            return nullptr;
        };

        for (const auto& benchmark : benchmarks)
        {
            if (benchmark.complexity() == BigO::None)
            {
                continue;
            }
            if (reports_for_family_of(benchmark) == nullptr)
            {
                per_family.push(FamilyReports{benchmark.family_index(), PerFamilyRunReports{}});
            }
            reports_for_family_of(benchmark)->num_runs_total += Runner{benchmark, opts, nullptr}.num_repeats();
        }

        for (const auto& benchmark : benchmarks)
        {
            auto* const reports_for_family = reports_for_family_of(benchmark);

            auto runner = Runner{benchmark, opts, reports_for_family};
            while (runner.has_repeats_remaining())
            {
                runner.do_one_repetition();
            }

            display_reporter.report_runs_config(runner.min_time(), runner.has_explicit_iters(), runner.iters());
            if (file_reporter != nullptr)
            {
                file_reporter->report_runs_config(runner.min_time(), runner.has_explicit_iters(), runner.iters());
            }

            auto run_results = runner.take_results();
            if (opts.observer.fun != nullptr)
            {
                opts.observer.fun(opts.observer.ctx, benchmark, run_results);
            }

            // the last run of a family is what its complexity fit was waiting for
            if (reports_for_family != nullptr &&
                reports_for_family->num_runs_done == reports_for_family->num_runs_total)
            {
                auto fit = bench::compute_big_o(reports_for_family->runs.as_slice());
                for (auto& run : fit)
                {
                    run_results.aggregates_only.push(mem::move(run));
                }
                reports_for_family->runs.clear();
            }

            report(display_reporter, file_reporter, run_results);
        }
    }

    display_reporter.finalize();
    if (file_reporter != nullptr)
    {
        file_reporter->finalize();
    }
}

// MARK: the run as a whole

// whether the standard output is a terminal that understands the escape sequences of the colors
static auto is_color_terminal() -> bool
{
    if (!io::Stdout{}.is_terminal())
    {
        return false;
    }

#if OS(WINDOWS)
    // the console does, and TERM is usually not set there
    return true;
#else
    // elsewhere TERM says. The list is the one Google Test uses.
    static constexpr Str SUPPORTED_TERM_VALUES[] = {
        "xterm",
        "xterm-color",
        "xterm-256color",
        "screen",
        "screen-256color",
        "tmux",
        "tmux-256color",
        "rxvt-unicode",
        "rxvt-unicode-256color",
        "linux",
        "cygwin",
        "xterm-kitty",
        "alacritty",
        "foot",
        "foot-extra",
        "wezterm",
    };

    const auto term = env::var("TERM");
    for (const auto candidate : SUPPORTED_TERM_VALUES)
    {
        if (term == candidate)
        {
            return true;
        }
    }
    return false;
#endif
}

// writes to a file, and remembers whether a write failed
struct FileSink
{
    fs::File file;
    bool failed = false;

public:
    void write_str(Str s)
    {
        if (file.write_all(s.as_bytes()).is_err())
        {
            failed = true;
        }
    }
};

// one of the three reporters, the one the format names
struct AnyReporter
{
    Box<ConsoleReporter> console;
    Box<JsonReporter> json;
    Box<CsvReporter> csv;

public:
    static auto make(Format format, Sink out, Sink err, ConsoleReporter::Options console_opts) -> AnyReporter
    {
        auto res = AnyReporter{};
        switch (format)
        {
            case Format::Console:
                res.console = Box<ConsoleReporter>::new_(out, err, console_opts);
                break;
            case Format::Json:
                res.json = Box<JsonReporter>::new_(out);
                break;
            case Format::Csv:
                res.csv = Box<CsvReporter>::new_(out, err);
                break;
        }
        return res;
    }

    auto dyn() -> Dyn<Reporter>
    {
        if (!console.is_null())
        {
            return Dyn<Reporter>{*console};
        }
        if (!json.is_null())
        {
            return Dyn<Reporter>{*json};
        }
        return Dyn<Reporter>{*csv};
    }
};

auto run_specified_benchmarks(const Options& options, const Registry& registry, Context context,
    Dyn<Reporter> display_reporter, Reporter::Impl* file_reporter, Sink err) -> usize
{
    auto instances = Vec<Instance>{};
    auto remarks = String{};
    const auto found = registry.find(instances, remarks, options.time_unit, Filter::parse(options.filter.as_str()));
    if (!remarks.is_empty())
    {
        err.write_str(remarks.as_str());
    }
    if (!found)
    {
        return 0;
    }

    if (instances.is_empty())
    {
        const auto message = string::format("Failed to match any benchmarks against filter: {}\n", options.filter);
        err.write_str(message.as_str());
        return 0;
    }

    if (options.list_tests)
    {
        display_reporter.list(instances.as_slice());
    }
    else
    {
        context.custom = options.context.as_slice();
        bench::run_benchmarks(instances.as_slice(), options.run, context, display_reporter, file_reporter);
    }

    return instances.len();
}

auto run_specified_benchmarks(const Options& options, const Registry& registry, Context context, Sink out, Sink err)
    -> Result<usize, String>
{
    auto display = AnyReporter::make(options.format, out, err,
        ConsoleReporter::Options{.color = options.color == ColorMode::Yes, .tabular = options.counters_tabular});

    // The file gets everything its reporter writes, the context of a console or CSV report included, and never
    // any color. It is made before the benchmarks are looked up, so a path that cannot be written is found out
    // before anything runs.
    auto file_sink = Box<FileSink>{};
    auto file = AnyReporter{};
    auto file_reporter = Option<Dyn<Reporter>>{};
    if (!options.out.is_empty())
    {
        auto created = fs::File::create(options.out.as_str());
        if (!created)
        {
            return string::format("invalid file name: '{}'", options.out);
        }
        file_sink = Box<FileSink>::new_(created.unwrap_unchecked(), false);

        const auto sink = Sink{*file_sink};
        file = AnyReporter::make(options.out_format, sink, sink,
            ConsoleReporter::Options{.color = false, .tabular = options.counters_tabular});
        file_reporter = file.dyn();
    }

    const auto selected = bench::run_specified_benchmarks(
        options, registry, context, display.dyn(), file_reporter.is_some() ? &*file_reporter : nullptr, err);

    if (!file_sink.is_null() && file_sink->failed)
    {
        return string::format("failed to write to '{}'", options.out);
    }
    return selected;
}

auto run(i32 argc, const char* argv[]) -> i32
{
    const auto executable = argc > 0 ? Str::from_cstr(argv[0]) : Str{};
    auto program = fs::Path{executable}.file_name();
    if (program.is_empty())
    {
        program = "benchmark";
    }

    auto args = Vec<Str>{};
    for (auto i = 1; i < argc; ++i)
    {
        args.push(Str::from_cstr(argv[i]));
    }

    auto out = io::Stdout{};
    auto err = io::Stderr{};

    auto parsed = bench::parse_options(args.as_slice());
    if (const auto error = parsed.as_err())
    {
        const auto message = string::format("{}: error: {}\n{}", program, *error, bench::usage(program));
        err.write_str(message.as_str());
        return 1;
    }
    auto options = parsed.unwrap_unchecked();

    if (options.help)
    {
        out.write_str(bench::usage(program).as_str());
        return 0;
    }

    // only here is it known that the report goes to the standard output
    if (options.color == ColorMode::Auto)
    {
        options.color = is_color_terminal() ? ColorMode::Yes : ColorMode::No;
    }

    const auto date = bench::local_date_time_string();
    auto context = Context{};
    context.date = date.as_str();
    context.executable_name = executable;

    const auto ran = bench::run_specified_benchmarks(options, Registry::global(), context, out, err);
    if (const auto error = ran.as_err())
    {
        const auto message = string::format("{}: error: {}\n", program, *error);
        err.write_str(message.as_str());
        return 1;
    }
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
