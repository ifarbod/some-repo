// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

// Support for the tests that compare whole reports with what upstream Google Benchmark prints. This is test
// code: only `*_test.cpp` files include it, and nothing of it is in the library.
//
// A `Suite` stands for one test program of upstream's: a set of benchmarks, the flags they are run with, and the
// console, JSON and CSV reports of one run. The run is on a made-up machine and on a clock that only the
// benchmarks move, so the reports are the same everywhere, to the last digit.
//
// The expected reports are upstream's own. With IB_BENCH_GOLDEN_DUMP set to a directory, a suite writes the
// results of its run there instead of checking its reports. tools/bench/golden/oracle.cc reads them, hands
// them to upstream's reporters, with the aggregates and the complexity fit computed by upstream's code, and
// what it prints becomes the `*_golden.inc` files next to this header. tools/bench/golden/README.md has the
// commands.

#include "ib/bench/bench.hpp"
#include "ib/bench/testing.hpp"
#include "ib/env.hpp"
#include "ib/fs.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::golden
{

// GOLDEN_CONTEXT: what every console and CSV report of the golden machine opens with
#include "ib/bench/golden/context_golden.inc"

// An expected text is an array of strings, to be put together: a compiler may limit how long one string is.
using Text = Slice<const Str>;

inline auto text_of(Text parts) -> String
{
    auto res = String{};
    for (const auto part : parts)
    {
        res.push_str(part);
    }
    return res;
}

// Compares two texts line by line, so that a failure names the line instead of printing two whole reports.
inline void assert_text_eq(Str actual, Str expected, ib::test::Loc loc = ib::test::Loc::current())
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

inline void assert_text_eq(Str actual, Text expected, ib::test::Loc loc = ib::test::Loc::current())
{
    const auto text = golden::text_of(expected);
    golden::assert_text_eq(actual, text.as_str(), loc);
}

// The machine the expected reports were made for, and the lines the user of that run added to the context.
// tools/bench/golden/oracle.cc pins the same values in upstream.
struct Machine
{
    CpuInfo cpu;
    SystemInfo sys;
    Vec<ContextEntry> custom;

public:
    Machine()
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

    Machine(const Machine&) = IB_DECL_DELETE("a context points into this");
    Machine& operator=(const Machine&) = IB_DECL_DELETE("a context points into this");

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

namespace detail
{

// the clock of the suite that is running
inline auto current_clock() -> testing::FakeClock*&
{
    static testing::FakeClock* clock = nullptr;
    return clock;
}

inline void append_hex(String& out, Str text)
{
    static constexpr char DIGITS[] = "0123456789abcdef";
    if (text.is_empty())
    {
        // an empty field would be no field at all
        out.push('-');
        return;
    }
    for (auto i = usize{0}; i < text.len(); ++i)
    {
        const auto byte = u8(text[i]);
        out.push(char32_t(DIGITS[byte >> 4U]));
        out.push(char32_t(DIGITS[byte & 0xFU]));
    }
}

// the 64 bits of `val` as 16 hex digits: the one notation of a float that loses nothing
inline void append_bits(String& out, f64 val)
{
    static constexpr char DIGITS[] = "0123456789abcdef";
    const auto bits = __builtin_bit_cast(u64, val);
    for (auto shift = 60; shift >= 0; shift -= 4)
    {
        out.push(char32_t(DIGITS[(bits >> u32(shift)) & 0xFU]));
    }
}

}  // namespace detail

// Takes time on the clock of the suite that is running: what the benchmarks of a golden test do instead of
// work. Both times are in seconds.
inline void spend(f64 real_secs, f64 cpu_secs)
{
    auto* const clock = detail::current_clock();
    ib::assert_(clock != nullptr, "golden::spend is for the benchmarks of a golden::Suite, while it runs");
    clock->advance(real_secs, cpu_secs);
}

// One iteration of an ordinary benchmark of the golden tests: 1/1024 s, of wall time and of CPU time. At that
// pace the runner tries 1, 10 and 100 iterations and settles on 717, which take 0.7 s.
inline constexpr f64 ITERATION_TIME = 1.0 / 1024.0;
inline constexpr IterationCount ITERATIONS = 717;

inline void spend_iteration()
{
    golden::spend(ITERATION_TIME, ITERATION_TIME);
}

// Hands everything to a console, a JSON and a CSV reporter at once, as the reporter of upstream's output tests
// does, and keeps a copy of every report.
struct FanOut
{
    ConsoleReporter console;
    JsonReporter json;
    CsvReporter csv;
    Vec<Run>* runs;

public:
    auto report_context(const Context& context) -> bool
    {
        const auto console_ok = console.report_context(context);
        const auto json_ok = json.report_context(context);
        const auto csv_ok = csv.report_context(context);
        ib::assert_(console_ok == json_ok && json_ok == csv_ok, "the reporters disagree about the context");
        return console_ok;
    }

    void report_runs(Slice<const Run> reports)
    {
        for (const auto& run : reports)
        {
            runs->push(run.clone());
        }
        console.report_runs(reports);
        json.report_runs(reports);
        csv.report_runs(reports);
    }

    void finalize()
    {
        console.finalize();
        json.finalize();
        csv.finalize();
    }

    void list(Slice<const Instance> benchmarks)
    {
        console.list(benchmarks);
        json.list(benchmarks);
        csv.list(benchmarks);
    }
};

class Suite
{
    struct NamedCurve
    {
        BigOFunc curve;
        String id;
    };

    String m_name;
    Machine m_machine;
    testing::FakeClock m_fake;
    Vec<NamedCurve> m_curves;

    // what the oracle is told about the run
    String m_dump;
    bool m_dumped = false;

public:
    // the benchmarks of the suite: register them before `run`
    Registry reg;

    // The flags the suite is run with. `run` sets the clock, the colors and the lines of the context.
    Options options;

    // the reports of the run
    String console_out;
    String console_err;
    String json_out;
    String csv_out;
    String csv_err;

    // every report the reporters were handed, in order
    Vec<Run> runs;

public:
    // `name` is the name of the expected reports: `<name>_golden.inc`
    explicit Suite(Str name) : m_name{String::from(name)} {}

    Suite(const Suite&) = IB_DECL_DELETE("the reporters of a run write into the suite");
    Suite& operator=(const Suite&) = IB_DECL_DELETE("the reporters of a run write into the suite");

    // Gives a curve that a benchmark of the suite passes to `complexity` a name. A function cannot be written
    // down for the oracle, a name can: the oracle has a curve of the same name.
    void name_curve(BigOFunc curve, Str id) { m_curves.push(NamedCurve{curve, String::from(id)}); }

    // Runs the benchmarks once, as `ib-bench` would with the flags in `options`.
    void run()
    {
        ib::assert_(detail::current_clock() == nullptr, "golden::Suite: another suite is running");
        detail::current_clock() = &m_fake;

        options.color = ColorMode::No;
        options.run.clock = m_fake.clock();
        options.run.observer = ResultsObserver{
            .fun = [](void* self, const Instance& instance, const RunResults& results)
            { static_cast<Suite*>(self)->dump_instance(instance, results); },
            .ctx = this,
        };
        options.context.clear();
        for (const auto& entry : m_machine.custom)
        {
            options.context.push(ContextEntry{entry.key.clone(), entry.value.clone()});
        }

        fmt::write(m_dump, "suite {}\n", m_name);
        fmt::write(m_dump, "tabular {}\n", options.counters_tabular ? 1 : 0);
        fmt::write(m_dump, "flag_repetitions {}\n", options.run.repetitions);

        auto fan_out = FanOut{
            ConsoleReporter{Sink{console_out}, Sink{console_err},
                ConsoleReporter::Options{.color = false, .tabular = options.counters_tabular}},
            JsonReporter{Sink{json_out}},
            CsvReporter{Sink{csv_out}, Sink{csv_err}},
            &runs,
        };
        auto remarks = String{};
        bench::run_specified_benchmarks(
            options, reg, m_machine.context(), Dyn<Reporter>{fan_out}, nullptr, Sink{remarks});
        ib::assert_eq(remarks, Str{""});

        detail::current_clock() = nullptr;

        const auto dump_dir = env::var("IB_BENCH_GOLDEN_DUMP");
        if (!dump_dir.is_empty())
        {
            const auto file_name = string::format("{}.runs", m_name);
            const auto path = fs::Path{dump_dir.as_str()}.join(file_name.as_str());
            ib::assert_(
                fs::write(path.as_path(), m_dump.as_str().as_bytes()).is_ok(), "golden::Suite: cannot write {}", path);
            m_dumped = true;
        }
    }

    // the first report called `name`, which has to be there
    auto find(Str name, ib::test::Loc loc = ib::test::Loc::current()) const -> const Run&
    {
        for (const auto& run : runs)
        {
            if (run.benchmark_name() == name)
            {
                return run;
            }
        }
        ib::assert_(false, "there is no report called `{}` (from {})", name, loc);
        return runs[0];
    }

    // how many reports are called `name`
    auto count(Str name) const -> usize
    {
        auto res = usize{0};
        for (const auto& run : runs)
        {
            if (run.benchmark_name() == name)
            {
                res += 1;
            }
        }
        return res;
    }

    // Compares the reports of the run with the expected ones, which are upstream's for the same results. Does
    // nothing when the results were written out for the oracle: the expected reports are about to be made.
    void expect(Text console, Text json, Text csv, ib::test::Loc loc = ib::test::Loc::current()) const
    {
        if (m_dumped)
        {
            return;
        }
        golden::assert_text_eq(console_err.as_str(), Text{GOLDEN_CONTEXT}, loc);
        golden::assert_text_eq(console_out.as_str(), console, loc);
        golden::assert_text_eq(json_out.as_str(), json, loc);
        golden::assert_text_eq(csv_err.as_str(), Text{GOLDEN_CONTEXT}, loc);
        golden::assert_text_eq(csv_out.as_str(), csv, loc);
    }

private:
    // how the complexity of an instance is written down for the oracle
    auto complexity_id(const Instance& instance) const -> String
    {
        switch (instance.complexity())
        {
            case BigO::None:
                return String::from("none");
            case BigO::O1:
                return String::from("o1");
            case BigO::N:
                return String::from("n");
            case BigO::NSquared:
                return String::from("n_squared");
            case BigO::NCubed:
                return String::from("n_cubed");
            case BigO::LogN:
                return String::from("log_n");
            case BigO::NLogN:
                return String::from("n_log_n");
            case BigO::Auto:
                return String::from("auto");
            case BigO::Lambda:
                for (const auto& named : m_curves)
                {
                    if (named.curve == instance.complexity_lambda())
                    {
                        return string::format("lambda:{}", named.id);
                    }
                }
                ib::assert_(
                    false, "golden::Suite: `{}` has a curve without a name, see name_curve", instance.name().str());
                break;
            case BigO::TwoPowN:
            case BigO::Factorial:
                // upstream has neither curve, so it cannot say what their reports look like
                ib::assert_(
                    false, "golden::Suite: `{}` is fitted with a curve upstream does not have", instance.name().str());
                break;
        }
        return String{};
    }

    // one line of the dump: a key and a text, which is written in hex so that it can hold anything
    void dump_text(Str key, Str text)
    {
        fmt::write(m_dump, "{} ", key);
        detail::append_hex(m_dump, text);
        m_dump.push('\n');
    }

    void dump_instance(const Instance& instance, const RunResults& results)
    {
        m_dump.push_str("instance\n");
        this->dump_text("name", instance.name().str().as_str());
        fmt::write(m_dump, "repetitions {}\n", instance.repetitions());
        fmt::write(m_dump, "complexity {}\n", this->complexity_id(instance));
        fmt::write(m_dump, "display_aggregates_only {}\n", results.display_report_aggregates_only ? 1 : 0);
        fmt::write(m_dump, "file_aggregates_only {}\n", results.file_report_aggregates_only ? 1 : 0);
        for (const auto& stat : instance.statistics())
        {
            fmt::write(m_dump, "statistic {} ", stat.unit == StatisticUnit::Percentage ? 1 : 0);
            detail::append_hex(m_dump, stat.name.as_str());
            m_dump.push('\n');
        }

        for (const auto& run : results.non_aggregates)
        {
            m_dump.push_str("run\n");
            this->dump_text("function_name", run.run_name.function_name.as_str());
            this->dump_text("args", run.run_name.args.as_str());
            this->dump_text("min_time", run.run_name.min_time.as_str());
            this->dump_text("min_warmup_time", run.run_name.min_warmup_time.as_str());
            this->dump_text("iterations_part", run.run_name.iterations.as_str());
            this->dump_text("repetitions_part", run.run_name.repetitions.as_str());
            this->dump_text("time_type", run.run_name.time_type.as_str());
            this->dump_text("threads_part", run.run_name.threads.as_str());
            fmt::write(m_dump, "family_index {}\n", run.family_index);
            fmt::write(m_dump, "per_family_instance_index {}\n", run.per_family_instance_index);
            this->dump_text("label", run.report_label.as_str());
            fmt::write(
                m_dump, "skipped {}\n", run.skipped == Skipped::No ? 0 : (run.skipped == Skipped::WithMessage ? 1 : 2));
            this->dump_text("skip_message", run.skip_message.as_str());
            fmt::write(m_dump, "iterations {}\n", run.iterations);
            fmt::write(m_dump, "threads {}\n", run.threads);
            fmt::write(m_dump, "repetition_index {}\n", run.repetition_index);
            fmt::write(m_dump, "repetitions_total {}\n", run.repetitions);
            fmt::write(m_dump, "time_unit {}\n", bench::time_unit_str(run.time_unit));

            m_dump.push_str("real ");
            detail::append_bits(m_dump, run.real_accumulated_time);
            m_dump.push_str("\ncpu ");
            detail::append_bits(m_dump, run.cpu_accumulated_time);
            m_dump.push('\n');

            fmt::write(m_dump, "complexity_n {}\n", run.complexity_n);
            fmt::write(m_dump, "use_real_time_for_initial_big_o {}\n", run.use_real_time_for_initial_big_o ? 1 : 0);

            for (const auto& entry : run.counters.entries())
            {
                m_dump.push_str("counter ");
                detail::append_hex(m_dump, entry.name.as_str());
                m_dump.push(' ');
                detail::append_bits(m_dump, entry.counter.value);
                fmt::write(m_dump, " {} {}\n", entry.counter.flags, u32(entry.counter.one_k));
            }
            m_dump.push_str("end_run\n");
        }
        m_dump.push_str("end_instance\n");
    }
};

}  // namespace ib::bench::golden
