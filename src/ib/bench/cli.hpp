// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/commandlineflags.h and the flags of src/benchmark.cc to the ib
// standard library (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/bench/reporter.hpp"
#include "ib/bench/runner.hpp"

namespace ib::bench
{

enum class Format
{
    Console,
    Json,
    Csv,
};

enum class ColorMode
{
    // colors when the output is a terminal that understands them
    Auto,
    Yes,
    No,
};

// What the command line asks for. The defaults are what a run without any flag does.
//
//   --benchmark_list_tests[=true|false]              list the benchmarks instead of running them
//   --benchmark_filter=<substring|glob>              run only the benchmarks the filter selects, see `Filter`
//   --benchmark_min_time=<float>s|<integer>x         the least time, or the number of iterations, per repetition
//   --benchmark_min_warmup_time=<seconds>            run each benchmark this long before measuring
//   --benchmark_repetitions=<n>                      repeat every benchmark, which adds the aggregates
//   --benchmark_report_aggregates_only[=true|false]  show and write only the aggregates of repeated benchmarks
//   --benchmark_display_aggregates_only[=true|false] show only the aggregates, still write every repetition
//   --benchmark_format=console|json|csv              the format of what is printed
//   --benchmark_out=<path>                           also write the results to a file
//   --benchmark_out_format=console|json|csv          the format of that file
//   --benchmark_color=auto|yes|no                    color the console output
//   --benchmark_counters_tabular[=true|false]        print user counters as columns
//   --benchmark_time_unit=ns|us|ms|s                 the unit of benchmarks that do not set one
//   --benchmark_context=<key>=<value>[,...]          add lines to the context of the report, can be repeated
//   --benchmark_stack_offset=<bytes>                 move the frames of the benchmark functions down the stack
//   --help                                           print the flags
struct Options
{
    bool help = false;
    bool list_tests = false;
    String filter;
    RunOptions run;
    Format format = Format::Console;
    String out;
    Format out_format = Format::Json;
    ColorMode color = ColorMode::No;
    bool counters_tabular = false;
    TimeUnit time_unit = TimeUnit::Nanosecond;

    // sorted by key
    Vec<ContextEntry> context;
};

// Parses the arguments that follow the program name. A flag takes its value after an `=`; the flags that are
// switches may stand alone. An argument that is no flag of the list above is an error, as is a value a flag
// cannot take: the message says which.
auto parse_options(Slice<const Str> args) -> Result<Options, String>;

// The flags, as `--help` prints them. `program` is the name the lines start with.
auto usage(Str program) -> String;

namespace detail
{

// How a switch reads its value. Everything is true but "0", "f", "n", "false", "no" and "off" in any case, and a
// single character that is neither a letter nor a digit.
auto is_truthy_flag_value(Str value) -> bool;

}  // namespace detail

}  // namespace ib::bench
