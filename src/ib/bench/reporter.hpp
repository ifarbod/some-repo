// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's include/benchmark/reporter.h and src/string_util.h to the ib standard
// library (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/bench/runner.hpp"
#include "ib/bench/sysinfo.hpp"

namespace ib::bench
{

// Where a reporter writes: anything with a `write_str(Str)`, a `String` or `io::Stdout` for example. The writer
// has to outlive the reporter.
using Sink = Dyn<fmt::Write>;

// a "key: value" line the user added to the context
struct ContextEntry
{
    String key;
    String value;
};

#if defined(NDEBUG)
constexpr bool IS_DEBUG_BUILD = false;
#else
constexpr bool IS_DEBUG_BUILD = true;
#endif

// What a report says about the run as a whole, before the first result.
struct Context
{
    const CpuInfo* IB_NONNULL cpu_info = &CpuInfo::get();
    const SystemInfo* IB_NONNULL sys_info = &SystemInfo::get();

    // the width of the name column: the longest name that will be reported
    usize name_field_width = 0;

    // the path of the running executable, empty when unknown
    Str executable_name = {};

    // when the run started, as RFC 3339
    Str date = {};

    // the lines the user added, sorted by key
    Slice<const ContextEntry> custom = {};

    // whether the library was built without optimization, which the report warns about
    bool debug_build = IS_DEBUG_BUILD;
};

// A reporter turns the results of a run into text. The trait is implemented by any type with the functions
// `report_context`, `report_runs`, `finalize` and `list` below; `Dyn<Reporter>` refers to one without knowing
// which. `report_runs_config` is for the reporters that want it: a type may leave it out.
struct Reporter
{
    struct Impl;
    struct Vtbl
    {
        bool (*IB_NONNULL report_context)(void* IB_NONNULL, const Context&);
        void (*IB_NONNULL report_runs_config)(void* IB_NONNULL, f64, bool, IterationCount);
        void (*IB_NONNULL report_runs)(void* IB_NONNULL, Slice<const Run>);
        void (*IB_NONNULL finalize)(void* IB_NONNULL);
        void (*IB_NONNULL list)(void* IB_NONNULL, Slice<const Instance>);
    };

    template <typename X>
    static constexpr auto VTBL = Vtbl{
        .report_context = [](void* IB_NONNULL x, const Context& context)
        { return static_cast<X*>(x)->report_context(context); },
        .report_runs_config =
            [](void* IB_NONNULL x, f64 min_time, bool has_explicit_iters, IterationCount iters)
        {
            if constexpr (requires(X& reporter) { reporter.report_runs_config(min_time, has_explicit_iters, iters); })
            {
                static_cast<X*>(x)->report_runs_config(min_time, has_explicit_iters, iters);
            }
            else
            {
                static_cast<void>(x);
                static_cast<void>(min_time);
                static_cast<void>(has_explicit_iters);
                static_cast<void>(iters);
            }
        },
        .report_runs = [](void* IB_NONNULL x, Slice<const Run> reports) { static_cast<X*>(x)->report_runs(reports); },
        .finalize = [](void* IB_NONNULL x) { static_cast<X*>(x)->finalize(); },
        .list = [](void* IB_NONNULL x, Slice<const Instance> benchmarks) { static_cast<X*>(x)->list(benchmarks); },
    };
};

struct Reporter::Impl
{
    const Vtbl* IB_NONNULL m_vtbl;
    void* IB_NONNULL m_impl;

public:
    // Called once, before any result. Returning false stops the run before it starts.
    auto report_context(const Context& context) -> bool { return (m_vtbl->report_context)(m_impl, context); }

    // Called once for the runs of every instance, before `report_runs` is called with them: the least time a
    // repetition had to run for in seconds, whether the iteration count was given instead of searched for, and
    // the count the repetitions ran with. Does nothing for a reporter that has no such function.
    void report_runs_config(f64 min_time, bool has_explicit_iters, IterationCount iters)
    {
        (m_vtbl->report_runs_config)(m_impl, min_time, has_explicit_iters, iters);
    }

    // Called with the repetitions of an instance, and again with its aggregates.
    void report_runs(Slice<const Run> reports) { (m_vtbl->report_runs)(m_impl, reports); }

    // Called once, after the last result.
    void finalize() { (m_vtbl->finalize)(m_impl); }

    // Called instead of everything above when the benchmarks are only listed.
    void list(Slice<const Instance> benchmarks) { (m_vtbl->list)(m_impl, benchmarks); }
};

// Writes the lines about the machine and the run that open a human-readable report.
void print_basic_context(Sink out, const Context& context);

// The table a person reads:
//
//   -----------------------------------------------------------
//   Benchmark                 Time             CPU   Iterations
//   -----------------------------------------------------------
//   alloc/vec/push/4096    1234 ns         1230 ns       567890
class IB_GSL_POINTER ConsoleReporter
{
public:
    struct Options
    {
        // whether the columns are colored with ANSI escape sequences
        bool color = false;

        // whether each user counter gets a column of its own, instead of "name=value" after the row
        bool tabular = false;
    };

private:
    Sink m_out;
    Sink m_err;
    Options m_opts;
    usize m_name_field_width = 0;
    UserCounters m_prev_counters;
    bool m_printed_header = false;

public:
    // the results go to `out`, the context that precedes them to `err`
    ConsoleReporter(Sink out IB_LIFETIMEBOUND, Sink err IB_LIFETIMEBOUND, Options opts);
    ConsoleReporter(Sink out, Sink err) : ConsoleReporter{out, err, Options{}} {}

public:
    auto report_context(const Context& context) -> bool;
    void report_runs(Slice<const Run> reports);
    void finalize();
    void list(Slice<const Instance> benchmarks);

private:
    void print_header(const Run& run);
    void print_run_data(const Run& result);
};

namespace detail
{

// The number formats of printf that the reports are defined in. They print what printf prints, digit for digit:
// the exact value rounded to nearest, a tie to the even digit. See `Decimal`.

// "%.<precision>f"
void append_fixed(String& out, f64 val, u32 precision);

// "%<width>.<precision>f": right-aligned in `width` columns
void append_fixed(String& out, f64 val, u32 precision, usize width);

// "%.<precision>e"
void append_exp(String& out, f64 val, u32 precision);

// "%g": six significant digits, no trailing zeros, an exponent when the value is very large or very small
void append_general(String& out, f64 val);

// `s`, padded with spaces to `width` columns: on the right to align it left, on the left to align it right
void append_left(String& out, Str s, usize width);
void append_right(String& out, Str s, usize width);

// A number with the prefix that keeps its digits few: "1.5k", "976.562Ki", "250m". With `stringify_exponent` the
// prefix is written as a power instead: "1.5e3", "976.562*2^10".
auto human_readable_number(f64 n, Counter::OneK one_k, bool stringify_exponent = false) -> String;

}  // namespace detail

}  // namespace ib::bench
