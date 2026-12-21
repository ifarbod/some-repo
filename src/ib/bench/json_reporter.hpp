// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's include/benchmark/reporter.h (JSONReporter) to the ib standard
// library (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/bench/reporter.hpp"

namespace ib::bench
{

// The report as a JSON document of the shape upstream writes, so that tools made for Google Benchmark output
// read it:
//
//   {
//     "context": { "date": ..., "num_cpus": ..., "caches": [...], ... },
//     "benchmarks": [
//       { "name": ..., "run_type": "iteration", "iterations": ..., "real_time": ..., "cpu_time": ..., ... }
//     ]
//   }
//
// The user counters of a run are keys of the run itself, next to its times.
class IB_GSL_POINTER JsonReporter
{
    Sink m_out;
    bool m_first_report = true;

public:
    explicit JsonReporter(Sink out IB_LIFETIMEBOUND);

public:
    auto report_context(const Context& context) -> bool;
    void report_runs(Slice<const Run> reports);
    void finalize();
    void list(Slice<const Instance> benchmarks);
};

namespace detail
{

// `s` with the characters escaped that JSON does not allow inside a string
void append_json_escaped(String& out, Str s);

// "key": value, the way the report writes each type
void append_json_kv(String& out, Str key, Str value);
void append_json_kv(String& out, Str key, bool value);
void append_json_kv(String& out, Str key, i64 value);
void append_json_kv(String& out, Str key, f64 value);

}  // namespace detail

}  // namespace ib::bench
