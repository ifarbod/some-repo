// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/bench.hpp"
#include "ib/bench/stats.hpp"
#include "ib/bench/testing.hpp"
#include "ib/test/test.hpp"

// The reports of the three reporters, compared with what Google Benchmark writes for the same results.
//
// The expected texts are not written by hand. They are the output of upstream's own ConsoleReporter, JSONReporter
// and CSVReporter, which were handed the results this file builds: tools/bench/golden/oracle.cc builds them a
// second time, for upstream, and tools/bench/golden/README.md says how the texts are made from its output.
//
// Nothing in here depends on the machine or on time: the CPU, the host and the date are made up, and the runs
// that go through the runner are timed with a clock that only the benchmark bodies move.

namespace ib::bench::test
{

// MARK: the expected reports

// GOLDEN_CONTEXT, GOLDEN_CONSOLE, GOLDEN_JSON, ...: one text per report
#include "ib/bench/golden/reporter_golden.inc"

// MARK: helpers

// Compares two texts line by line, so that a failure names the line instead of printing two whole reports.
static void assert_text_eq(Str actual, Str expected, ib::test::Loc loc = ib::test::Loc::current())
{
    auto a = actual;
    auto e = expected;
    auto line_no = usize{1};
    while (!a.is_empty() || !e.is_empty())
    {
        const auto [a_line, a_rest] = a.split_once('\n').unwrap_or({a, Str{}});
        const auto [e_line, e_rest] = e.split_once('\n').unwrap_or({e, Str{}});
        ib::assert_(a_line == e_line, "line {} differs (from {})\n  actual:   `{}`\n  expected: `{}`", line_no, loc,
            a_line, e_line);
        a = a_rest;
        e = e_rest;
        line_no += 1;
    }

    // the lines are the same: what is left to differ is a missing or an extra line break at the end
    ib::assert_eq(actual.len(), expected.len(), loc);
}

// The machine and the run the expected reports were made for.
struct GoldenMachine
{
    CpuInfo cpu;
    SystemInfo sys;
    Vec<ContextEntry> custom;

public:
    GoldenMachine()
    {
        cpu.num_cpus = 8;
        cpu.scaling = CpuInfo::Scaling::Enabled;
        cpu.cycles_per_second = 2993790000.0;
        cpu.caches.push(CpuInfo::CacheInfo{String::from("Data"), 1, 32768, 2});
        cpu.caches.push(CpuInfo::CacheInfo{String::from("Instruction"), 1, 32768, 2});
        cpu.caches.push(CpuInfo::CacheInfo{String::from("Unified"), 2, 1048576, 2});
        cpu.caches.push(CpuInfo::CacheInfo{String::from("Unified"), 3, 33554432, 8});
        cpu.load_avg.push(0.5);
        cpu.load_avg.push(1.25);
        cpu.load_avg.push(2.0);

        sys.name = String::from("golden-host");
        sys.aslr = SystemInfo::Aslr::Enabled;

        custom.push(ContextEntry{String::from("branch"), String::from("main")});
        custom.push(ContextEntry{String::from("compiler"), String::from("clang 23")});
    }

    GoldenMachine(const GoldenMachine&) = IB_DECL_DELETE("a context points into this");
    GoldenMachine& operator=(const GoldenMachine&) = IB_DECL_DELETE("a context points into this");

    // the context of a run on this machine, without the lines the user adds
    auto context() const -> Context
    {
        auto res = Context{};
        res.cpu_info = &cpu;
        res.sys_info = &sys;
        res.executable_name = "/opt/ib/bin/ib-bench";
        res.date = "2026-01-02T03:04:05+00:00";
        res.debug_build = false;
        return res;
    }
};

// the aggregates every benchmark computes unless it says otherwise
static auto default_statistics() -> Vec<Statistics>
{
    auto res = Vec<Statistics>{};
    res.push(Statistics{String::from("mean"), bench::statistics_mean, StatisticUnit::Time});
    res.push(Statistics{String::from("median"), bench::statistics_median, StatisticUnit::Time});
    res.push(Statistics{String::from("stddev"), bench::statistics_stddev, StatisticUnit::Time});
    res.push(Statistics{String::from("cv"), bench::statistics_cv, StatisticUnit::Percentage});
    res.push(Statistics{String::from("min"), bench::statistics_min, StatisticUnit::Time});
    res.push(Statistics{String::from("max"), bench::statistics_max, StatisticUnit::Time});
    return res;
}

static auto make_run(Str function, Str args, i64 family, IterationCount iters, f64 real, f64 cpu, TimeUnit unit) -> Run
{
    auto res = Run{};
    res.run_name.function_name = String::from(function);
    res.run_name.args = String::from(args);
    res.family_index = family;
    res.per_family_instance_index = 0;
    res.iterations = iters;
    res.real_accumulated_time = real;
    res.cpu_accumulated_time = cpu;
    res.time_unit = unit;
    res.threads = 1;
    res.repetitions = 1;
    res.repetition_index = 0;
    return res;
}

static auto group_of(Run run) -> Vec<Run>
{
    auto res = Vec<Run>{};
    res.push(mem::move(run));
    return res;
}

// The reports of the scenario, in the groups the runner hands them over in. `statistics` is what the repeated
// benchmark is aggregated with, and has to outlive the reports.
static auto scenario(Slice<const Statistics> statistics) -> Vec<Vec<Run>>
{
    auto groups = Vec<Vec<Run>>{};

    // a plain run
    groups.push(
        group_of(make_run("alloc/vec/push", "8", 0, 1434, 1434 * 3.0 / 4096.0, 1434 / 2048.0, TimeUnit::Nanosecond)));

    // times below one, and a label
    {
        auto run = make_run("core/fmt/int", "", 1, 250000000, 0.18, 0.1775, TimeUnit::Nanosecond);
        run.report_label = String::from("decimal, \"64 bit\"");
        groups.push(group_of(mem::move(run)));
    }

    // times below ten, and the two rates
    {
        auto run = make_run("core/str/find", "64", 2, 20000000, 0.1234, 0.1222, TimeUnit::Nanosecond);
        run.counters.set("bytes_per_second", Counter{10485760000.0, Counter::IS_RATE, Counter::OneK::Is1024});
        run.counters.set("items_per_second", Counter{163930000.0, Counter::IS_RATE, Counter::OneK::Is1000});
        groups.push(group_of(mem::move(run)));
    }

    // times below a hundred in microseconds, threads, and user counters of every kind
    {
        auto run = make_run("sync/mutex/lock", "", 3, 5000, 0.2345, 0.2301, TimeUnit::Microsecond);
        run.run_name.threads = String::from("threads:4");
        run.threads = 4;
        run.counters.set("exp", Counter{1500000.0, Counter::STRINGIFY_EXPONENT});
        run.counters.set("inv", Counter{2.5e-7, Counter::IS_RATE | Counter::INVERT});
        run.counters.set("ops", Counter{12345678.0});
        run.counters.set("ratio", Counter{0.25});
        run.counters.set("wide_counter_name", Counter{1536.0, Counter::DEFAULTS, Counter::OneK::Is1024});
        groups.push(group_of(mem::move(run)));
    }

    // milliseconds
    groups.push(group_of(make_run("io/file/write", "1048576", 4, 10, 12.3456, 0.5, TimeUnit::Millisecond)));

    // a time too large for the column
    groups.push(group_of(make_run("time/sleep", "", 5, 1, 12.5, 0.001, TimeUnit::Nanosecond)));

    // Four repetitions and their aggregates. The count and the values are picked so that the sums, the squares
    // and the means are exact. The standard deviation is the difference of two nearly equal numbers: with values
    // that round, a compiler that fuses a multiplication into the subtraction prints other digits than one that
    // does not, and the expected texts would hold on one machine only.
    {
        const f64 real[] = {0.125, 0.25, 0.375, 0.25};
        const f64 cpu[] = {0.0625, 0.125, 0.1875, 0.125};
        const f64 hits[] = {951000.0, 949000.0, 953000.0, 951000.0};

        auto reps = Vec<Run>{};
        for (auto i = usize{0}; i < 4; ++i)
        {
            auto run = make_run("map/get", "1024", 6, 1000000, real[i], cpu[i], TimeUnit::Nanosecond);
            run.run_name.repetitions = String::from("repeats:4");
            run.repetitions = 4;
            run.repetition_index = i64(i);
            run.statistics = statistics;
            run.counters.set("hits", Counter{hits[i]});
            reps.push(mem::move(run));
        }
        auto aggregates = bench::compute_stats(reps.as_slice());
        groups.push(mem::move(reps));
        groups.push(mem::move(aggregates));
    }

    // an error and a skip
    {
        auto run = make_run("fs/read/missing", "", 7, 0, 0.0, 0.0, TimeUnit::Nanosecond);
        run.skipped = Skipped::WithError;
        run.skip_message = String::from("file not found: \"x\\y.bin\"");
        groups.push(group_of(mem::move(run)));
    }
    {
        auto run = make_run("thread/spawn", "", 8, 0, 0.0, 0.0, TimeUnit::Nanosecond);
        run.skipped = Skipped::WithMessage;
        run.skip_message = String::from("threads unavailable, skipped");
        groups.push(group_of(mem::move(run)));
    }

    return groups;
}

// the longest name of the scenario, "sync/mutex/lock/threads:4", and room for "_median"
static constexpr usize SCENARIO_NAME_WIDTH = 25 + 1 + 6;

// Hands the scenario to a reporter the way a run does: the context, the groups one by one, the end.
static void report_scenario(Dyn<Reporter> reporter, bool as_one_group = false)
{
    const auto machine = GoldenMachine{};
    const auto statistics = default_statistics();
    const auto groups = scenario(statistics.as_slice());

    auto context = machine.context();
    context.custom = machine.custom.as_slice();
    context.name_field_width = SCENARIO_NAME_WIDTH;

    ib::assert_(reporter.report_context(context), "the reporter takes the context");
    if (as_one_group)
    {
        auto all = Vec<Run>{};
        for (const auto& group : groups)
        {
            for (const auto& run : group)
            {
                all.push(run.clone());
            }
        }
        reporter.report_runs(all.as_slice());
    }
    else
    {
        for (const auto& group : groups)
        {
            reporter.report_runs(group.as_slice());
        }
    }
    reporter.finalize();
}

// MARK: the reporters, on results that are given

IB_TEST(golden_console)
{
    auto out = String{};
    auto err = String{};
    auto reporter = ConsoleReporter{Sink{out}, Sink{err}};
    report_scenario(reporter);

    assert_text_eq(err.as_str(), GOLDEN_CONTEXT);
    assert_text_eq(out.as_str(), GOLDEN_CONSOLE);
}

IB_TEST(golden_console_tabular)
{
    auto out = String{};
    auto err = String{};
    auto reporter = ConsoleReporter{Sink{out}, Sink{err}, ConsoleReporter::Options{.color = false, .tabular = true}};
    report_scenario(reporter);

    assert_text_eq(err.as_str(), GOLDEN_CONTEXT);
    assert_text_eq(out.as_str(), GOLDEN_CONSOLE_TABULAR);
}

IB_TEST(golden_console_color)
{
    auto out = String{};
    auto err = String{};
    auto reporter = ConsoleReporter{Sink{out}, Sink{err}, ConsoleReporter::Options{.color = true, .tabular = false}};
    report_scenario(reporter);

    // the context has no colors
    assert_text_eq(err.as_str(), GOLDEN_CONTEXT);
    assert_text_eq(out.as_str(), GOLDEN_CONSOLE_COLOR);
}

IB_TEST(golden_console_color_tabular)
{
    auto out = String{};
    auto err = String{};
    auto reporter = ConsoleReporter{Sink{out}, Sink{err}, ConsoleReporter::Options{.color = true, .tabular = true}};
    report_scenario(reporter);

    assert_text_eq(err.as_str(), GOLDEN_CONTEXT);
    assert_text_eq(out.as_str(), GOLDEN_CONSOLE_COLOR_TABULAR);
}

IB_TEST(golden_json)
{
    auto out = String{};
    auto reporter = JsonReporter{Sink{out}};
    report_scenario(reporter);

    assert_text_eq(out.as_str(), GOLDEN_JSON);
}

IB_TEST(golden_csv)
{
    auto out = String{};
    auto err = String{};
    auto reporter = CsvReporter{Sink{out}, Sink{err}};

    // the columns are the counters of the first group, so the scenario goes in as one
    report_scenario(reporter, true);

    assert_text_eq(err.as_str(), GOLDEN_CONTEXT);
    assert_text_eq(out.as_str(), GOLDEN_CSV);
}

// MARK: a whole run, from the flags to the report

// the clock of the run that is going on, for the benchmark bodies
static auto golden_clock() -> testing::FakeClock*&
{
    static testing::FakeClock* clock = nullptr;
    return clock;
}

// one iteration takes 3/4096 s of wall time and 1/2048 s of CPU time: both exact, and neither on a rounding tie
static constexpr f64 REAL_PER_ITERATION = 3.0 / 4096.0;
static constexpr f64 CPU_PER_ITERATION = 1.0 / 2048.0;

static void golden_search(State& state)
{
    for (auto _ : state)
    {
        golden_clock()->advance(REAL_PER_ITERATION, CPU_PER_ITERATION);
    }
    state.counters().set("calls", Counter{f64(state.iterations())});
}

static void golden_fixed(State& state)
{
    for (auto _ : state)
    {
        golden_clock()->advance(REAL_PER_ITERATION, CPU_PER_ITERATION);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
    state.counters().set("calls", Counter{f64(state.iterations())});
    state.set_label("labelled");
}

// Runs two benchmarks as `ib-bench --benchmark_format=<format> --benchmark_context=...` would, on the made-up
// machine and with the fake clock. Returns what went to the standard output, `err` gets the rest.
static auto run_golden(Format format, String& err) -> String
{
    auto fake = testing::FakeClock{};
    golden_clock() = &fake;

    auto reg = Registry{};
    reg.add("search", golden_search);
    reg.add("fixed", golden_fixed).arg(64).iterations(100).unit(TimeUnit::Microsecond);

    const Str args[] = {"--benchmark_context=compiler=clang 23,branch=main"};
    auto options = bench::parse_options(args).unwrap_unchecked();
    options.format = format;
    options.run.clock = fake.clock();

    const auto machine = GoldenMachine{};
    auto out = String{};
    const auto selected = bench::run_specified_benchmarks(options, reg, machine.context(), Sink{out}, Sink{err});
    ib::assert_(selected.is_ok(), "the run succeeds");
    ib::assert_eq(*selected.as_ok(), 2U);

    golden_clock() = nullptr;
    return out;
}

IB_TEST(golden_run_console)
{
    auto err = String{};
    const auto out = run_golden(Format::Console, err);

    assert_text_eq(err.as_str(), GOLDEN_CONTEXT);
    assert_text_eq(out.as_str(), GOLDEN_RUN_CONSOLE);
}

IB_TEST(golden_run_json)
{
    auto err = String{};
    const auto out = run_golden(Format::Json, err);

    assert_text_eq(err.as_str(), Str{""});
    assert_text_eq(out.as_str(), GOLDEN_RUN_JSON);
}

IB_TEST(golden_run_csv)
{
    auto err = String{};
    const auto out = run_golden(Format::Csv, err);

    assert_text_eq(err.as_str(), GOLDEN_CONTEXT);
    assert_text_eq(out.as_str(), GOLDEN_RUN_CSV);
}

// MARK: what upstream does not print

IB_TEST(golden_context_names_the_cpu)
{
    // the one line this port adds to the context, when the name of the CPU is known
    auto machine = GoldenMachine{};
    machine.cpu.name = String::from("Golden CPU @ 3.00GHz");

    auto text = String{};
    bench::print_basic_context(Sink{text}, machine.context());
    ib::assert_(text.contains("Run on (8 X 2993.79 MHz CPU s)\nCPU: Golden CPU @ 3.00GHz\nCPU Caches:\n"),
        "the CPU line follows the line of the frequency: {}", text);

    auto json = String{};
    auto reporter = JsonReporter{Sink{json}};
    ib::assert_(reporter.report_context(machine.context()), "the reporter takes the context");
    ib::assert_(json.contains("    \"mhz_per_cpu\": 2994,\n    \"cpu_name\": \"Golden CPU @ 3.00GHz\",\n"),
        "cpu_name follows mhz_per_cpu: {}", json);
}

IB_TEST(golden_context_warns_about_a_debug_build)
{
    const auto machine = GoldenMachine{};
    auto context = machine.context();
    context.debug_build = true;

    auto text = String{};
    bench::print_basic_context(Sink{text}, context);
    ib::assert_(text.ends_with("***WARNING*** Library was built as DEBUG. Timings may be affected.\n"),
        "the warning closes the context: {}", text);

    auto json = String{};
    auto reporter = JsonReporter{Sink{json}};
    ib::assert_(reporter.report_context(context), "the reporter takes the context");
    ib::assert_(json.contains("    \"library_build_type\": \"debug\",\n"), "the build type is debug: {}", json);
}

}  // namespace ib::bench::test
