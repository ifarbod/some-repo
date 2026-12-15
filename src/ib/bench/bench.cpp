// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/benchmark.cc to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/bench/bench.hpp"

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

auto run(i32 argc, const char* argv[]) -> i32
{
    auto list_tests = false;
    for (auto i = 1; i < argc; ++i)
    {
        const auto arg = Str::from_cstr(argv[i]);
        if (arg == "--benchmark_list_tests" || arg == "--benchmark_list_tests=true")
        {
            list_tests = true;
        }
    }

    auto instances = Vec<Instance>{};
    auto err = String{};
    if (!Registry::global().find(instances, err))
    {
        io::eprint("{}", err);
        return 1;
    }
    if (!err.is_empty())
    {
        io::eprint("{}", err);
    }

    if (!list_tests)
    {
        io::eprintln("ib-bench: running benchmarks arrives with the runner, pass --benchmark_list_tests to list them");
        return 1;
    }

    for (const auto& instance : instances)
    {
        io::println("{}", instance.name().str());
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
