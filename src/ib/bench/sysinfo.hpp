// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's include/benchmark/sysinfo.h to the ib standard library (no STL); the
// CPU name is an addition. See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"
#include "ib/time.hpp"

namespace ib::bench
{

// What is known about the CPU the benchmarks run on. It is there to label the results, nothing is measured with
// it. Every value is best effort: what the system does not tell is left at its "unknown" value, not guessed.
struct CpuInfo
{
    struct CacheInfo
    {
        // "Data", "Instruction", "Unified", ...
        String type;
        i32 level = 0;

        // bytes
        i32 size = 0;

        // how many logical CPUs share one such cache, 0 when unknown
        i32 num_sharing = 0;
    };

    enum class Scaling
    {
        Unknown,
        Enabled,
        Disabled,
    };

    // the name of the CPU model, empty when unknown
    String name;

    // the number of logical CPUs
    i32 num_cpus = 1;

    // whether the CPUs change their frequency with load
    Scaling scaling = Scaling::Unknown;

    // the frequency of a CPU in Hz, 0 when unknown
    f64 cycles_per_second = 0.0;

    Vec<CacheInfo> caches;

    // the load averages the system reports, empty where it has none
    Vec<f64> load_avg;

public:
    // asks the system
    static auto query() -> CpuInfo;

    // the CPU of this machine, asked for once
    static auto get() -> const CpuInfo&;
};

struct SystemInfo
{
    enum class Aslr
    {
        Unknown,
        Enabled,
        Disabled,
    };

    // the host name, empty when unknown
    String name;

    // whether the addresses of the process are randomized, which makes results less repeatable
    Aslr aslr = Aslr::Unknown;

public:
    static auto query() -> SystemInfo;
    static auto get() -> const SystemInfo&;
};

// The local time as RFC 3339: "2026-12-15T14:03:27+01:00".
auto local_date_time_string() -> String;

namespace detail
{

// `local` with the offset of the local time from UTC in minutes, as RFC 3339
auto format_rfc3339(const time::DateTime& local, i32 offset_minutes) -> String;

// by how many minutes `local` is ahead of `utc`, two readings of the same moment
auto utc_offset_minutes(const time::DateTime& local, const time::DateTime& utc) -> i32;

// how many CPUs a Linux CPU map like "00000000,0000ff00" names
auto count_set_bits_in_cpu_map(Str val) -> i32;

// a Linux cache size like "32K" or "512" in bytes
auto parse_cache_size(Str val) -> Option<i32>;

// the value of the first "key : value" line of a /proc/cpuinfo text, the key compared without regard to case
auto find_cpuinfo_value(Str text, Str key) -> Option<Str>;

}  // namespace detail

}  // namespace ib::bench
