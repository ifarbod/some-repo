// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's include/benchmark/types.h and statistics.h to the ib standard
// library (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"

namespace ib::bench
{

class State;

using IterationCount = i64;
using ComplexityN = i64;

// a benchmark body: runs the measured loop on the state it is given
using Fun = void (*)(State&);

// runs around a benchmark instance, outside the measured loop
using Callback = void (*)(const State&);

enum class TimeUnit
{
    Nanosecond,
    Microsecond,
    Millisecond,
    Second,
};

constexpr auto time_unit_str(TimeUnit unit) -> Str
{
    switch (unit)
    {
        case TimeUnit::Second:
            return "s";
        case TimeUnit::Millisecond:
            return "ms";
        case TimeUnit::Microsecond:
            return "us";
        case TimeUnit::Nanosecond:
            return "ns";
    }
    return "ns";
}

// how many of the unit make up one second
constexpr auto time_unit_multiplier(TimeUnit unit) -> f64
{
    switch (unit)
    {
        case TimeUnit::Second:
            return 1.0;
        case TimeUnit::Millisecond:
            return 1e3;
        case TimeUnit::Microsecond:
            return 1e6;
        case TimeUnit::Nanosecond:
            return 1e9;
    }
    return 1e9;
}

auto time_unit_from_str(Str s) -> Option<TimeUnit>;

// The asymptotic complexity a benchmark family is fitted against. `TwoPowN` and `Factorial` are additions over
// upstream.
enum class BigO
{
    None,
    O1,
    N,
    NSquared,
    NCubed,
    LogN,
    NLogN,
    TwoPowN,
    Factorial,
    Auto,
    Lambda,
};

// a user-supplied fitting curve
using BigOFunc = f64 (*)(ComplexityN);

enum class StatisticUnit
{
    Time,
    Percentage,
};

// reduces the values of the repetitions of one benchmark to a single number
using StatisticsFunc = f64 (*)(Slice<const f64>);

struct Statistics
{
    String name;
    StatisticsFunc compute;
    StatisticUnit unit;
};

// Bit set that says which reports of a repeated benchmark are shown: every repetition, or the aggregates only.
struct ReportMode
{
    static constexpr u32 UNSPECIFIED = 0;
    static constexpr u32 DEFAULT = 1U << 0U;
    static constexpr u32 FILE_AGGREGATES_ONLY = 1U << 1U;
    static constexpr u32 DISPLAY_AGGREGATES_ONLY = 1U << 2U;
    static constexpr u32 AGGREGATES_ONLY = FILE_AGGREGATES_ONLY | DISPLAY_AGGREGATES_ONLY;
};

enum class Skipped : u32
{
    No,
    WithMessage,
    WithError,
};

}  // namespace ib::bench
