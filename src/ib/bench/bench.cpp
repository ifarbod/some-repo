// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/benchmark.cc to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/bench/bench.hpp"

namespace ib::bench
{

auto version() -> Str
{
    return "v1.10.0-ib";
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
