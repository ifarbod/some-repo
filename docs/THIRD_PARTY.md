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
benchmark suites, the glob matcher, the comparison tooling) keep the
repository's usual `LicenseRef-Proprietary` header.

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
