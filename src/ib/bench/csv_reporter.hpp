// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's include/benchmark/reporter.h (CSVReporter) to the ib standard library
// (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/bench/reporter.hpp"

namespace ib::bench
{

// The report as comma-separated values, one row per run:
//
//   name,iterations,real_time,cpu_time,time_unit,bytes_per_second,items_per_second,label,error_occurred,error_message
//
// followed by one column per user counter. The columns are fixed by the first runs that are reported. A later
// run may leave a counter out, its cell stays empty then. A counter that a later run brings has no column: it is
// left out, with a warning. Upstream calls this format deprecated; it is kept because spreadsheets read it.
class IB_GSL_POINTER CsvReporter
{
    Sink m_out;
    Sink m_err;
    bool m_printed_header = false;

    // the names of the user counter columns, sorted
    Vec<String> m_user_counter_names;

    // the counters that came too late for a column, each was warned about once
    Vec<String> m_left_out_counter_names;

public:
    // the rows go to `out`, the context that precedes them to `err`
    CsvReporter(Sink out IB_LIFETIMEBOUND, Sink err IB_LIFETIMEBOUND);

public:
    auto report_context(const Context& context) -> bool;
    void report_runs(Slice<const Run> reports);
    void finalize();
    void list(Slice<const Instance> benchmarks);

private:
    void print_run_data(String& out, const Run& run) const;
};

namespace detail
{

// `s` in double quotes, with the double quotes inside it doubled
void append_csv_escaped(String& out, Str s);

}  // namespace detail

}  // namespace ib::bench
