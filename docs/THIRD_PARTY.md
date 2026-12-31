# Third-party code and notices

`ib` is proprietary. Two outside projects inform the benchmarking work, and one
of them contributes code. The TOML crates and the JSON5 library in `src/ibx/` are
ports of two more. This file records where that code came from, under which
license it is used, and what was changed.

| Project | Source | Pinned commit | License | Use in `ib` |
| --- | --- | --- | --- | --- |
| Google Benchmark | <https://github.com/google/benchmark> | `a6b4a9f00b36c19af9997d68a1cf6e0b5b3d032c` (`v1.10.0`, 2026-10-14) | Apache-2.0 | Ported into `ib::bench` |
| EASTL | <https://github.com/electronicarts/EASTL> | `e323f67e5d93fdadcd44f7998069d804697b1945` | BSD-3-Clause | Reference for how benchmark suites are organized; no code copied |
| toml-rs | <https://github.com/toml-rs/toml> | `4e78d0dd506df435fd16f08224f5d4d746c79b25` (`v0.25.22`, 2026-12-16) | MIT OR Apache-2.0 | Ported into `src/ibx/` |
| json5-rs | <https://github.com/callum-oakley/json5-rs> | `7622a2bc3ccaf930f2b7281276000bdec1eec5b2` (`1.3.9`) | MIT | Ported into `src/ibx/json5` |
| json5-tests | <https://github.com/json5/json5-tests> | `ceb24d4080137d70833f86c25659c1331b80a387` | MIT | Test documents in `src/ibx/json5/testdata/json5-tests` |

No project is tracked at its moving branch. Updating a pin is a deliberate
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
| `include/benchmark/utils.h`, `src/benchmark.cc` (`UseCharPointer`) | `src/ib/bench/bench.{hpp,cpp}` | `do_not_optimize`, `clobber_memory`. Under GCC a value that the barrier may change is one operand alternative and not upstream's two, which lose it: see `docs/BENCHMARKING.md`. |
| `test/donotoptimize_test.cc`, `test/overload_test.cc` | `src/ib/bench/bench_test.cpp` | Rewritten for `IB_TEST`, with a test that shows the barrier keeping a loop alive, and tests that a value is what it was after the barrier, which upstream's do not look at. |
| `test/min_time_parse_gtest.cc` | `src/ib/bench/runner_test.cpp` | The malformed values are refused where upstream dies of them. The other tests of the file are new. |
| `test/time_unit_gtest.cc` | `src/ib/bench/registry_test.cpp` | The default unit is an argument instead of a global. |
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
| `test/basic_test.cc` | `src/ib/bench/basic_test.cpp` | The benchmarks take their time on clocks that only they move, here and in every file below. The test says what they must have reported. |
| `test/options_test.cc` | `src/ib/bench/options_test.cpp` | |
| `test/fixture_test.cc`, `test/templated_fixture_test.cc`, `test/templated_fixture_method_test.cc` | `src/ib/bench/fixture_test.cpp` | The fixture templates have names of their own: the three share a file. |
| `test/multiple_ranges_test.cc`, `test/args_product_test.cc` | `src/ib/bench/multiple_ranges_test.cpp` | |
| `test/register_benchmark_test.cc` | `src/ib/bench/register_benchmark_test.cpp` | Registers with a registry of the test's own and clears that. |
| `test/skip_with_error_test.cc` | `src/ib/bench/skip_with_error_test.cpp` | |
| `test/benchmark_setup_teardown_test.cc`, `test/benchmark_setup_teardown_cb_types_gtest.cc` | `src/ib/bench/setup_teardown_test.cpp` | The count upstream calls indeterministic is an exact one. Of the callback types, a lambda without captures: a callback is a function pointer. |
| `test/scoped_pause_test.cc` | `src/ib/bench/scoped_pause_test.cpp` | With a second benchmark that the runner times. |
| `test/benchmark_min_time_flag_iters_test.cc`, `test/benchmark_min_time_flag_time_test.cc`, `test/spec_arg_test.cc` | `src/ib/bench/min_time_flag_test.cpp` | The flags are parsed into an `Options` instead of set in globals. |
| `test/benchmark_test.cc` | `src/ib/bench/benchmark_test.cpp` | `ib`'s containers in place of the standard ones. The longest loops are cut down, the file says where. |
| `test/reporter_output_test.cc` | `src/ib/bench/reporter_output_test.cpp` | A golden suite. A manual iteration time is 2^-23 s instead of 150 ns. The benchmark upstream has switched off is on. |
| `test/repetitions_test.cc` | `src/ib/bench/repetitions_test.cpp` | A golden suite. |
| `test/display_aggregates_only_test.cc`, `test/report_aggregates_only_test.cc` | `src/ib/bench/aggregates_only_test.cpp` | The report of the file is a string. Two aggregates more than upstream. |

Not ported from `test/`: the tests of what the port leaves out (the memory
manager, the profiler manager, perf counters, `--v`, random interleaving), the
tests of the build itself (`link_main_test`, `cxx11_test`, the assembly tests),
`map_test`, which is a benchmark of `std::map`, `locale_impermeability_test`,
because nothing here reads a locale, and `internal_threading_test` and
`manual_threading_test`, which sleep and spin for real and compare the times
within a tolerance. The choice of clocks that those two are about is tested in
`runner_threads_test.cpp`, on clocks that the test moves.

### The comparison project

`tools/bench/compare` builds the benchmark suites of `ib` against Google
Benchmark itself, to hold the port against its original. It fetches upstream at
the pinned commit when it is configured; no source of upstream is in this
repository. `tools/bench/compare/shim/ib/bench.hpp` is written for this
repository and calls upstream's public API. The project is a development tool:
it is not part of the xmake build and nothing of it is distributed with `ib`.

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

## toml-rs

- Copyright: "Copyright (c) Individual contributors". Upstream source files
  carry no header.
- License: MIT or Apache-2.0, at the user's choice. The full texts are in
  [`LICENSES/MIT.txt`](../LICENSES/MIT.txt) and
  [`LICENSES/Apache-2.0.txt`](../LICENSES/Apache-2.0.txt).

The crates and their tests are rewritten against `ib`. A ported file names the
upstream file, both licenses, and says that it was modified. Files without an
upstream counterpart keep the `LicenseRef-Proprietary` header.
[`TOML_PARITY.md`](TOML_PARITY.md) has the file map.

`src/ibx/toml_parser/testdata`, `src/ibx/toml_edit/testdata` and `src/ibx/toml/testdata`
have files of upstream's tests as they are: snapshots and fixtures.
`src/ibx/toml/external/upstream_test.cpp` is output of the Rust crates.

## toml-test

- Copyright: "Copyright (c) 2018 TOML authors"
- License: MIT. The text is next to the files, in
  [`src/ibx/toml_parser/testdata/toml-test/LICENSE`](../src/ibx/toml_parser/testdata/toml-test/LICENSE).

The documents of the TOML test suite, from the crate `toml-test-data` 2.14.1.
They are compiled into `ibx-test`, not into `ibx`.

## json5-rs

- Copyright: "Copyright (c) 2025 Callum Oakley"
- License: MIT, and only that. The text is in
  [`LICENSES/MIT.txt`](../LICENSES/MIT.txt), with the copyright line above.

The crate and its tests are rewritten against `ib`. A ported file has the
copyright line and the license of upstream, and says that it was modified. Files
without an upstream counterpart keep the `LicenseRef-Proprietary` header.
[`JSON5_PARITY.md`](JSON5_PARITY.md) has the file map.

`src/ibx/json5/external/upstream_test.cpp` is output of the crate.

`src/ibx/json5/testdata/chromium_example.json5` is a file that upstream's tests
took from Chromium: "Copyright 2015 The Chromium Authors", BSD-3-Clause. The text
is next to it, in
[`chromium_example.LICENSE`](../src/ibx/json5/testdata/chromium_example.LICENSE).

## json5-tests

- Copyright: "Copyright (c) 2012-2016 Aseem Kishore, and others"
- License: MIT. The text is next to the files, in
  [`src/ibx/json5/testdata/json5-tests/LICENSE.md`](../src/ibx/json5/testdata/json5-tests/LICENSE.md).

The official test suite of JSON5. The test documents are compiled into
`ibx-test`, not into `ibx`.

## toml11

- Copyright: "Copyright (c) 2017 Toru Niina"
- License: MIT, see [`LICENSES/MIT.txt`](../LICENSES/MIT.txt)
- Version: v4.4.0, commit `be08ba2be2a964edcdb3d3e3ea8d100abc26f286`

## toml++

- Copyright: "Copyright (c) Mark Gillard <mark.gillard@outlook.com.au>"
- License: MIT, see [`LICENSES/MIT.txt`](../LICENSES/MIT.txt)
- Version: v3.4.0, commit `30172438cee64926dc41fdd9c11fb3ba5b2ba9de`

Test cases of both are ported in `src/ibx/toml_parser/external` and
`src/ibx/toml/external`. Nothing of the libraries themselves is in this repository;
`tools/bench/toml/build.py` fetches them for the comparison.
