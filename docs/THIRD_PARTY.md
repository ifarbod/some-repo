# Third-party code and notices

`ib` is proprietary. Two outside projects inform the benchmarking work, and one
of them contributes code. This file records where that code came from, under
which license it is used, and what was changed.

| Project | Source | Pinned commit | License | Use in `ib` |
| --- | --- | --- | --- | --- |
| Google Benchmark | <https://github.com/google/benchmark> | `a6b4a9f00b36c19af9997d68a1cf6e0b5b3d032c` (`v1.10.0`, 2026-10-14) | Apache-2.0 | Ported into `ib::bench` |
| EASTL | <https://github.com/electronicarts/EASTL> | `e323f67e5d93fdadcd44f7998069d804697b1945` | BSD-3-Clause | Reference for how benchmark suites are organized; no code copied |

Neither project is tracked at its moving branch. Updating a pin is a deliberate
change to this file.

## Google Benchmark

- Copyright: "Copyright 2015 Google Inc. All rights reserved." on most source
  files, with other holders named on some (for example Ismael Jimenez Martinez
  and Roman Lebedev on the statistics and complexity code). The upstream
  `AUTHORS` file is the list of authors for copyright purposes.
- License: Apache License 2.0. The full text is in
  [`LICENSES/Apache-2.0.txt`](../LICENSES/Apache-2.0.txt).
- Upstream ships no `NOTICE` file, so there are no attribution notices to carry
  beyond the copyright lines.

### What "ported" means

Behavior, structure and tests come from upstream. Everything that depended on
the C++ standard library was rewritten against `ib`: `std::string`,
`std::vector`, `std::map`, `std::chrono`, `std::thread`, `std::mutex`,
`std::function`, iostreams and `std::regex` have no counterpart in the port.

### Header on ported files

Upstream source files carry the Apache header without an SPDX identifier, and
upstream test files carry no header at all. A ported file keeps the upstream
copyright line, names the license with an SPDX identifier, adds the `ib`
copyright line for the modifications, and states that it was changed, which
Apache-2.0 section 4(b) requires:

```cpp
// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/statistics.cc to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.
```

A port of an upstream file that has no copyright line of its own names "The
Google Benchmark Authors" instead. Files written for `ib` from scratch (the
benchmark suites, the filter with its glob matcher, the decimal conversion, the
comparison and golden tooling) keep the repository's usual
`LicenseRef-Proprietary` header.

### Expected reports

The files `src/ib/bench/golden/*_golden.inc` hold no upstream source, but
their content is upstream's: it is the text that the reporters of the pinned
release print for the results that `tools/bench/golden/oracle.cc` hands them.
The golden tests compare the reports of the port with it.
[`tools/bench/golden/README.md`](../tools/bench/golden/README.md) says how it
is made.

### File map

The table is filled in as each milestone lands.

| Upstream | `ib` | Notes |
| --- | --- | --- |
| `include/benchmark/types.h`, `include/benchmark/statistics.h` | `src/ib/bench/state.hpp` | Enumerations and aliases. `std::function` callbacks became function pointers. |
| `include/benchmark/benchmark_api.h`, `src/benchmark_register.{h,cc}`, `src/benchmark_api_internal.{h,cc}`, `src/benchmark_name.cc` | `src/ib/bench/registry.{hpp,cpp}` | `Benchmark`, `Instance`, name building, the range helpers. The registry became an object; duplicate names get a suffix. |
| `include/benchmark/registration.h` | `src/ib/bench/bench.hpp` | The registration macros. Fixtures use a generated struct and a static thunk instead of virtual functions. |
| `test/benchmark_gtest.cc` (the `AddRange` cases), `test/benchmark_name_gtest.cc` | `src/ib/bench/registry_test.cpp` | Rewritten for `IB_TEST`. The registry tests in the same file are new. |
| `src/timers.{h,cc}`, `src/thread_timer.h` | `src/ib/bench/timer.{hpp,cpp}` | The clocks are reached through a `Clock` of function pointers so tests can replace them. POSIX systems all use `clock_gettime`. |
| `include/benchmark/counter.h`, `include/benchmark/state.h`, `src/counter.cc`, `src/benchmark.cc` (the `State` members) | `src/ib/bench/state.{hpp,cpp}` | Counters live in a vector sorted by name instead of a `std::map`. |
| `src/benchmark_runner.{h,cc}`, `src/thread_manager.h`, `src/mutex.h`, the `Run` type of `include/benchmark/reporter.h` and `src/reporter.cc` | `src/ib/bench/runner.{hpp,cpp}` | The flags the runner read from globals are a `RunOptions` argument. The memory manager, the profiler manager and perf counters are not ported. |
| `include/benchmark/utils.h`, `src/benchmark.cc` (`UseCharPointer`) | `src/ib/bench/bench.{hpp,cpp}` | `do_not_optimize`, `clobber_memory`. |
| `test/donotoptimize_test.cc` | `src/ib/bench/bench_test.cpp` | Rewritten for `IB_TEST`, with a test that shows the barrier keeping a loop alive. |
| `src/statistics.{h,cc}` | `src/ib/bench/stats.{hpp,cpp}` | Carries its own sort for the median. The minimum and the maximum are additions. |
| `test/statistics_gtest.cc` | `src/ib/bench/stats_test.cpp` | The first four tests. The others are new. |
| `include/benchmark/sysinfo.h`, `src/sysinfo.cc`, `src/timers.cc` (`LocalDateTimeString`) | `src/ib/bench/sysinfo.{hpp,cpp}` | Windows, Linux, macOS and FreeBSD. The CPU name is an addition. Nothing is estimated: upstream measures the CPU frequency when the system does not tell it, the port leaves it unknown. |
| `include/benchmark/reporter.h`, `src/reporter.cc`, `src/console_reporter.cc`, `src/colorprint.{h,cc}`, `src/string_util.{h,cc}` | `src/ib/bench/reporter.{hpp,cpp}` | The reporter interface is a trait object, the output streams are sinks handed to the constructor, and the context is passed in instead of read from globals. Colors are ANSI escape sequences on every platform. The number formats are built on `src/ib/bench/decimal.{hpp,cpp}`, which is new. |
| `test/string_util_gtest.cc` | `src/ib/bench/reporter_test.cpp` | The human-readable number cases. The other tests are new. |
| `src/json_reporter.cc` | `src/ib/bench/json_reporter.{hpp,cpp}` | Adds `cpu_name` to the context. No memory results. |
| `src/csv_reporter.cc` | `src/ib/bench/csv_reporter.{hpp,cpp}` | A counter without a column is dropped with a warning instead of a debug-only check. |
| `src/commandlineflags.{h,cc}`, `src/benchmark.cc` (the flags, `RunSpecifiedBenchmarks`, `RunBenchmarks`) | `src/ib/bench/cli.{hpp,cpp}`, `src/ib/bench/bench.cpp` | The flags are an `Options` value instead of globals. No environment variables, and only the flags of the plan's v1 list. |
| `test/commandlineflags_gtest.cc` | `src/ib/bench/cli_test.cpp` | The values a switch takes. The tests of the options are new. |
| `test/filter_test.cc`, `test/CMakeLists.txt` (the filters it is run with) | `src/ib/bench/filter_test.cpp` | Every regular expression rewritten as the substring or glob that selects the same names. The tests of the filter itself are new. |
| `test/reporter_list_gtest.cc` | `src/ib/bench/reporter_list_test.cpp` | Rewritten for `IB_TEST`. |
| `src/complexity.{h,cc}` | `src/ib/bench/complexity.{hpp,cpp}` | The curves 2^N and N! are additions; the automatic fit tries them last and not at all where they are infinite. The unit tests in `complexity_fit_test.cpp` are new. |
| `test/complexity_test.cc` | `src/ib/bench/complexity_test.cpp` | A golden suite. The times are exact in binary, which changes upstream's constants; the file lists them. |
| `test/user_counters_test.cc` | `src/ib/bench/user_counters_test.cpp` | A golden suite. |
| `test/user_counters_threads_test.cc` | `src/ib/bench/user_counters_threads_test.cpp` | A golden suite, on clocks that every thread has for itself. |
| `test/user_counters_tabular_test.cc` | `src/ib/bench/user_counters_tabular_test.cpp` | A golden suite, on clocks that every thread has for itself. |
| `test/user_counters_thousands_test.cc` | `src/ib/bench/user_counters_thousands_test.cpp` | A golden suite. |
| `test/output_test.h`, `test/output_test_helper.cc` (the reporter that fans out to three, the checks of results) | `src/ib/bench/golden/suite.hpp` | Not a port: upstream's helper matches regular expressions. What is taken over is the idea of one run reported three ways. |

## EASTL

- Copyright: "Copyright (c) 2019, Electronic Arts. All rights reserved."
- License: BSD 3-Clause. The full text is in
  [`LICENSES/BSD-3-Clause.txt`](../LICENSES/BSD-3-Clause.txt).

EASTL's `benchmark/source` directory was read for its organization only: one
file per container, a shared vocabulary of scenarios (construct, insert, find,
erase, iterate, destroy) at several sizes, and a sink around every result. The
`ib` suites are written from scratch against `ib` types; no EASTL source is
copied, so the license text is included for reference rather than because a
redistribution requires it.
