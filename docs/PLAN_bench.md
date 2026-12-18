# PLAN: Port Google Benchmark to `ib::bench` and benchmark the ib standard library

**Status:** APPROVED 2026-12-15, implementation in progress on branch `ib-bench`.
Appendix C records the decisions taken at approval and the points where this
plan was corrected against upstream and against the `ib` code.
**Owner:** iFarbod
**Date:** 2026-12-14
**Related:** `AGENTS.md`, `README.md`, `xmake.lua`

---

## 0. Execution prompt

You are working in the `ib` monorepo: a zero-STL, Rust-inspired foundational
library for C++23. Port Google Benchmark's micro-benchmarking model into a new
`ib::bench` module, using the ib standard library for everything (containers,
strings, formatting, files, threads, synchronization, time, JSON). Then use the
ported library to benchmark the performance-critical parts of ib, and prove the
port is faithful and cheap by comparing it against upstream Google Benchmark on
identical workloads.

Work milestone by milestone (section 13). Each milestone is a sequence of
small commits. Every commit must build and pass `ib-test`. Do not start until
this plan is approved. Send a Telegram status report after each milestone
(section 14).

Port the behavior and the tests, not the STL plumbing. Any file that carries
upstream code keeps its upstream copyright and license notice.

---

## 1. Mission

Two deliverables, in this order:

1. **`ib::bench`**: a zero-STL micro-benchmarking library that is source-level
   familiar to Google Benchmark users (`BENCHMARK`, `State`, `Range`, `Arg`,
   reporters, statistics, complexity, counters) but lives inside ib and follows
   ib's conventions.
2. **ib benchmarks**: a `ib-bench` executable with suites for the
   performance-critical ib modules, validated against upstream Google Benchmark
   with documented thresholds, plus a stored baseline and a comparison report.

### Success in one sentence

`ib-bench` produces stable, comparable numbers for every Tier-1 ib module, and
on paired workloads its measurements stay within the thresholds in section 12
of the same workload measured by upstream Google Benchmark, so the harness is
not the bottleneck.

---

## 2. Deliverables

- [x] `src/ib/bench.hpp` umbrella and `src/ib/bench/` implementation.
- [x] `ib-bench` target in `xmake.lua`, built on demand.
- [x] Ported unit tests under `ib::bench::test`, wired into `ib-test`.
- [x] Tier-1 ib benchmark suites: `alloc`, `collections`, `core`, `sync`, `serde`.
- [x] Tier-2 ib benchmark suites: `io`, `fs`, `thread`, `time`, `log`, `app`.
- [x] Self-benchmarks that measure the harness itself (empty loop, `KeepRunning`,
      counters, clock reads, `DoNotOptimize`).
- [x] Upstream comparison project + script that runs the same workloads through
      Google Benchmark and `ib::bench` and reports ratios.
- [x] `docs/BENCHMARKING.md`: methodology, thresholds, how to run, how to read.
- [x] `docs/THIRD_PARTY.md` (or `THIRD_PARTY_NOTICES.md`): provenance and licenses.
- [x] Stored reference results for the development machine (JSON), clearly marked
      as machine-specific and advisory.
- [x] Telegram progress reports after each milestone. The one of M4 did not
      arrive: the relay answered with an error.

---

## 3. Hard constraints

1. **Zero STL.** No C++ standard headers, no `std::` types or functions, in
   `src/ib/**`. C library and OS headers are allowed, as `AGENTS.md` says.
   Everything else comes from `ib/core`, `ib/alloc`, `ib/collections`, `ib/io`,
   `ib/time`, `ib/sync`, `ib/thread`, `ib/serde`, `ib/app`, `ib/fs`, `ib/env`.
2. **No exceptions.** Use `Result<T, E>`, `Option<T>`, and `ib::assert_` /
   panics, following ib's existing error patterns.
3. **Allocation is explicit.** Any API that allocates takes an allocator, as
   `README.md` states. The benchmark hot loop must not allocate.
4. **Platform parity.** Windows, POSIX, and WebAssembly share one set of
   semantics. Platform code goes in `src/ib/bench/` behind the same
   `OS(WINDOWS)` / `OS(...)` pattern used by `ib/sys`.
5. **Warnings are errors.** MSVC `/W4 /WX`, GCC/Clang `-Wall -Wextra
   -Wconversion -Werror`. The port must be warning-free on every supported
   toolchain.
6. **Never commit a red build.** One logical change per commit, conventional
   prefixes (`bench:`, `tools:`, `docs:`, `build:`), as in the existing history.
7. **Licenses are preserved.** See section 4.
8. **No upstream `main` tracking.** Pin exact commits.
9. **Do not benchmark debug builds.** Benchmark and comparison runs use
   `xmake f -c -p <plat> -a <arch> -m release --lto=n` (LTO off so inlining is
   comparable between the two harnesses).

---

## 4. License and provenance

Google Benchmark is **Apache-2.0**. EASTL is **BSD-3-Clause** (its benchmark
sources included). Both are permissive and compatible with porting.

Rules:

- Every ported file starts with the original upstream copyright line and the
  original SPDX identifier, followed by ib's own copyright line for the
  modifications. Do not replace upstream notices with `LicenseRef-Proprietary`.
- `docs/THIRD_PARTY.md` records: upstream project, URL, pinned commit, license,
  which files were ported, and what was rewritten.
- Include `LICENSES/Apache-2.0.txt` and `LICENSES/BSD-3-Clause.txt` (or a single
  `THIRD_PARTY_NOTICES.md` with the full texts) so a binary distribution can
  carry them.
- Only *behavior, structure, and tests* are ported. STL-dependent glue
  (`std::string`, `std::vector`, `std::chrono`, `std::thread`, `std::regex`,
  iostreams, `std::function`) is rewritten against ib.
- EASTL is used for benchmark organization and scenario coverage, not for the
  harness implementation.

---

## 5. Layout and build integration

### 5.1 File tree

```
src/
  ib/
    bench.hpp                    # umbrella: includes bench/bench.hpp
    bench/
      bench.hpp                  # public API: State, Benchmark, macros, DoNotOptimize
      bench.cpp                  # registry, naming, option parsing entry points
      state.hpp / state.cpp      # State, ranges, counters, keep-running
      runner.hpp / runner.cpp    # warmup, iteration estimation, repetitions
      timer.hpp / timer.cpp      # wall clock, thread CPU time
      stats.hpp / stats.cpp      # mean, median, stddev, CV, min, max
      complexity.hpp / .cpp      # Big-O fitting
      reporter.hpp / .cpp        # console reporter
      json_reporter.hpp / .cpp   # JSON reporter
      csv_reporter.hpp / .cpp    # CSV reporter
      cli.hpp / cli.cpp          # flags, filter, list-tests, output selection
      registry.hpp / .cpp        # BenchmarkFamilies, instance expansion
      sysinfo.hpp / .cpp         # CPU name, frequency, cache sizes (best effort)
      bench_test.cpp             # self-tests (IB_TEST)
      stats_test.cpp
      complexity_test.cpp
      reporter_test.cpp
      cli_test.cpp
      <per-module suites are *_bench.cpp next to their module, see 5.3>
tools/
  bench/
    main.cpp                     # main() for ib-bench, calls ib::bench::run(argc, argv)
    compare/
      CMakeLists.txt             # upstream Google Benchmark project (dev only)
      workloads.hpp              # shared workloads, STL allowed HERE ONLY
      upstream_main.cpp
    compare.py                   # joins both JSON outputs, computes ratios
docs/
  BENCHMARKING.md
  THIRD_PARTY.md
```

`src/ib/bench/` follows the module convention: a public header, implementation
files, and `_test.cpp` unit tests colocated.

### 5.2 xmake changes

```lua
target("ib", function()
    ...
    -- do not compile benchmark suites into the library
    add_files("src/ib/**.cpp|**_test.cpp|**_bench.cpp|sys/**.cpp")
end)

target("ib-bench", function()
    set_default(false)          -- built on demand: xmake build ib-bench
    set_kind("binary")
    add_deps("ib")
    add_files("src/ib/**_bench.cpp", "tools/bench/main.cpp")
end)
```

`ib-bench` is excluded from the default build so normal library builds stay
fast. The comparison project under `tools/bench/compare/` is a separate CMake
project, fetched/pinned by script, and is never linked into ib.

### 5.3 Where benchmark suites live

Following the `*_test.cpp` convention, suites live next to the module:

```
src/ib/alloc/vec_bench.cpp
src/ib/collections/hash/hash_map_bench.cpp
src/ib/core/fmt_bench.cpp
src/ib/sync/mutex_bench.cpp
src/ib/serde/json_bench.cpp
...
```

They are compiled only into `ib-bench`.

---

## 6. Public API surface (v1)

```cpp
namespace ib::bench {

struct State {
    auto iterations() const -> i64;
    auto keep_running() -> bool;              // hot path: inline, allocation-free
    void pause_timing();
    void resume_timing();

    void set_bytes_processed(i64 n);
    void set_items_processed(i64 n);
    void set_label(Str label);
    template <typename T> void set_counter(Str name, T value);

    auto range(usize idx) const -> i64;       // Range/Arg values
    auto thread_index() const -> usize;
    auto threads() const -> usize;
    auto skipped() const -> bool;
    void skip(Str reason);
};

using Fun = void (*)(State&);

struct Benchmark {                           // chainable registration
    auto range(i64 lo, i64 hi) -> Benchmark&;
    auto range_multiplier(i64 m) -> Benchmark&;
    auto arg(i64 v) -> Benchmark&;
    auto args(Slice<const i64> vs) -> Benchmark&;
    auto unit(Str u) -> Benchmark&;
    auto complexity(BigO o) -> Benchmark&;
    auto repeats(usize n) -> Benchmark&;
    auto min_time(f64 seconds) -> Benchmark&;
    auto iterations(i64 n) -> Benchmark&;
    auto threads(usize n) -> Benchmark&;
    auto use_real_time() -> Benchmark&;
};

auto register_benchmark(Str name, Fun fn) -> bool;

template <typename T> auto do_not_optimize(T&& value) -> ...
void clobber_memory();

}  // namespace ib::bench

#define BENCHMARK(fn) ...
#define BENCHMARK_CAPTURE(fn, name, ...) ...
#define BENCHMARK_F(fixture, method) ...
```

Design notes:

- **Function pointers, not `std::function`.** The registry mirrors
  `ib::test::TestManager` (function-local static, `Vec`, never destroyed during
  shutdown). Captures are supported by generating a unique static thunk per
  registration, the same trick `IB_TEST` uses with a per-test struct.
- **Names.** `BENCHMARK(fn)` stringizes to `fn`; args append `/arg`; ranges
  append each value. Example: `alloc/vec/push/4096`.
- **`DoNotOptimize`** is compiler-specific: inline asm with a memory clobber on
  GCC/Clang, `_ReadWriteBarrier` + a volatile sink on MSVC. It lives in one
  header with tests that prove the optimizer cannot delete the loop.
- **`State::keep_running()`** is the only hot-path call: decrement a batch
  counter, check one predictable branch, return. No clock reads, no allocation,
  no virtual calls inside an iteration.

---

## 7. Upstream component map

| Google Benchmark | ib port | Notes |
| --- | --- | --- |
| `include/benchmark/benchmark.h` | `bench/bench.hpp` | Public API; ib types (`Str`, `Slice`, `i64`, `f64`) |
| `src/benchmark.cc` | `bench/bench.cpp` | `run(argc, argv)`, context, top-level flow |
| `src/benchmark_register.cc/.h` | `bench/registry.cpp` | Families, ranges, argument expansion, naming |
| `src/benchmark_api_internal.h/.cc` | `bench/registry.hpp` | `BenchmarkInstance` |
| `src/benchmark_runner.cc/.h` | `bench/runner.cpp` | Warmup, iteration estimate, repetitions, complexity runs |
| `src/thread_manager.h`, `thread_timer.h` | `bench/runner.cpp` (v1.1) | Uses `ib::thread` and `ib::sync` |
| `src/timers.cc/.h` | `bench/timer.cpp` | `ib::time::Instant`; thread CPU time via `ib::sys` where available |
| `src/sysinfo.cc/.h` | `bench/sysinfo.cpp` | CPU name/frequency/cache: Windows + POSIX; wasm best effort |
| `src/statistics.cc/.h` | `bench/stats.cpp` | Mean, median, stddev, CV, min, max |
| `src/complexity.cc/.h` | `bench/complexity.cpp` | Big-O fitting and RMS |
| `src/counter.cc/.h` | `bench/state.cpp` | Counters and user counters |
| `src/reporter.cc/.h`, `console_reporter.cc` | `bench/reporter.cpp` | Console table |
| `src/json_reporter.cc` | `bench/json_reporter.cpp` | Use `ib::serde::json` where practical |
| `src/csv_reporter.cc` | `bench/csv_reporter.cpp` | RFC 4180 quoting |
| `src/string_util.cc/.h` | `bench/bench.cpp` | Human-readable time/rate formatting via `ib::fmt` |
| `src/commandlineflags.cc/.h` | `bench/cli.cpp` | `ib::app::clap`; see divergence note |
| `src/colorprint.cc/.h` | `bench/reporter.cpp` | Optional ANSI color, off by default |
| `src/check.cc/.h`, `log.h` | ib assertions / `ib::log` | No separate check layer |
| `src/perf_counters.*` | deferred | Linux `perf_event_open` is out of v1 scope |
| `src/mutex.h`, `re.h` | ib `sync::Mutex`; no regex | See filter divergence |

EASTL influence (organizational only):

- Per-container benchmark files with a shared scenario vocabulary
  (construct, insert, find, erase, iterate, destroy) at several sizes, like
  `BenchmarkVector.cpp`, `BenchmarkHash.cpp`, `BenchmarkString.cpp`,
  `BenchmarkSort.cpp`, `BenchmarkAlgorithm.cpp`.
- `DoNotOptimize` around every result, and a black-box sink for accumulators.
- A results table per suite, printed once at the end.
- Same-operation-different-implementation comparisons where ib has more than
  one implementation (e.g., `Queue` vs MPMC for SPSC, mutex vs spin paths).

---

## 8. Behavioral specification

Keep upstream semantics unless explicitly noted. Document every divergence in
`docs/BENCHMARKING.md`.

### 8.1 Registration and instance expansion

- Global family registry, registered during static init.
- A family expands to instances over the Cartesian product of args, threads,
  and repetitions settings.
- Dense ranges (`Range(lo, hi)`) and multiplicative ranges
  (`RangeMultiplier`) match upstream.
- Duplicate names: upstream allows them and suffixes `#1`, `#2`; preserve that.
- `--benchmark_list_tests` prints names without running.

### 8.2 Iteration estimation and batching

- Warmup: run at least one iteration, double until `min_time` is reached or
  the cap is hit.
- Estimate iterations from the warmup rate, then run with a safety factor.
- Time a **batch** of iterations, not each iteration; read the clock at batch
  boundaries only. This is the core of "harness must not be the bottleneck".
- Honor `min_time` (seconds or `Nx`), `min_warmup_time`, fixed `iterations`,
  and `repetitions`.

### 8.3 Timing

- Wall clock: `ib::time::Instant::now()`.
- Thread CPU time: only if `ib::sys` exposes it on the platform; otherwise the
  flag is rejected with a clear message, not silently ignored.
- `PauseTiming`/`ResumeTiming` subtract paused intervals from both elapsed and
  CPU time.
- Report ns/op, us/op, ms/op, or s/op per `--benchmark_time_unit`.

### 8.4 Statistics

For each repetition set: mean, median, stddev, CV, min, max. Report the median
as the headline number (upstream default is mean; document the choice, or keep
mean for parity and use median for comparisons). Aggregate rows
(`_mean`, `_median`, `_stddev`, `_cv`, `_min`, `_max`) are generated when
`--benchmark_report_aggregates_only` or repetitions > 1.

### 8.5 Reporters

- **Console:** columns NAME, ITERATIONS, TIME, TIME/OP (and BYTES/OP or
  ITEMS/OP when set), USER COUNTERS; a context block at the top.
- **JSON:** upstream-compatible shape (`context`, `benchmarks[]` with `name`,
  `iterations`, `real_time`, `cpu_time`, `time_unit`, `bytes_per_second`,
  `items_per_second`, `counters`, `repetitions`).
- **CSV:** header, one row per benchmark, quoted fields.
- `--benchmark_out=<file>` writes a second format while the console still
  prints. Use `ib::fs` / `ib::io`, never iostreams.

### 8.6 CLI (v1)

```
--benchmark_filter=<substr|glob>
--benchmark_list_tests[=true|false]
--benchmark_min_time=<seconds|Nx>
--benchmark_min_warmup_time=<seconds>
--benchmark_repetitions=<n>
--benchmark_report_aggregates_only[=true|false]
--benchmark_display_aggregates_only[=true|false]
--benchmark_format=console|json|csv
--benchmark_out=<path>
--benchmark_out_format=console|json|csv
--benchmark_color=auto|yes|no
--benchmark_counters_tabular[=true|false]
--benchmark_time_unit=ns|us|ms|s
--benchmark_context=<key>=<value>   (repeatable)
```

`--benchmark_filter` **divergence:** upstream uses `std::regex`. ib has no regex
module. v1 supports substring and glob (`*`, `?`) matching, plus a leading `-`
for exclusion. The upstream `filter_test` is adapted and the divergence is
documented. A regex engine is out of scope.

Flag parsing uses `ib::app::clap` if it can express repeatable `key=value`
flags; otherwise a small internal parser mirrors upstream's
`commandlineflags`. Decide in M3 and document.

### 8.7 Complexity

Fit `O(1)`, `O(log n)`, `O(n)`, `O(n log n)`, `O(n^2)`, `O(n^3)`, `O(2^n)`,
`O(n!)` against (n, time) with least squares, report RMS and the best fit.
Runs use a range of args and a fixed grid, like upstream.

### 8.8 Counters

`SetCounter(name, value)` per iteration; aggregate like upstream (sum for
`SetBytesProcessed`-style counters, per-repetition reporting otherwise).
Counters must not allocate in the hot loop: reserve before the loop.

### 8.9 Threads

v1 is single-threaded. `Threads(n)` is implemented in M7 (v1.1) with
`ib::thread` + a start barrier + `ib::sync::atomic`. If the platform cannot
spawn threads (wasm without pthreads), the option fails loudly.

### 8.10 Errors and skips

- `State::skip(reason)` records a skipped benchmark and continues.
- A benchmark that returns early after `skip` reports `SKIPPED`, not a fake number.
- Registration errors (`Range` with `lo > hi`, invalid multiplier) panic at
  static init, matching upstream's `CHECK`.

---

## 9. Platform matrix

| Platform | v1 | Notes |
| --- | --- | --- |
| Windows x64 (MSVC) | ✅ primary | QPC clock, `_ReadWriteBarrier` |
| Windows arm64 | ✅ | same code paths |
| Linux x86_64 (GCC/Clang) | ✅ | `CLOCK_MONOTONIC`, asm barrier |
| macOS arm64 | ✅ | same POSIX paths |
| FreeBSD | ✅ | same POSIX paths |
| Android arm64 | ✅ compile | thread CPU time may be restricted |
| WebAssembly | ✅ compile, restricted run | clock resolution may make sub-ms benchmarks unreliable; `ib-test` uses a fake clock |

Platform code for CPU info is best effort: if the OS does not provide a value,
print `unknown` rather than guessing.

---

## 10. Test strategy

### 10.1 Ported upstream tests (behavioral oracle)

Adapt each to `IB_TEST` in `namespace ib::bench::test`:

- `basic_test`, `benchmark_test`, `register_benchmark_test`
- `statistics_test`, `complexity_test`
- `filter_test` (glob adaptation), `options_test`, `repetitions_test`
- `user_counters_test`, `multiple_ranges_test`, `display_aggregates_only_test`
- `donotoptimize_test`, `fixture_test`, `skip_with_error_test`
- `reporter_output_test` (golden, normalized), `json_output_test`,
  `csv_output_test`

### 10.2 ib-native tests

- Registry: duplicate names get suffixes; range expansion order; arg names.
- Runner: fake clock drives deterministic iteration estimation, warmup, and
  repetitions; no timing flakiness in tests.
- Statistics: known sequences vs hand-computed values; CV of a constant set is 0.
- Reporters: golden output after normalizing CPU name, time, and paths.
- Allocation-free hot path: ib's allocator hooks count allocations during a
  benchmark body that only calls `keep_running()` and `set_counter()`; assert
  zero allocations after setup.
- Optimizer barrier: a loop that computes a value but is `DoNotOptimize`d must
  not be folded to a constant; test with a counter that would be impossible if
  folded.
- CLI: every flag parsed, invalid values produce an error and a usage line.

### 10.3 Integration and hygiene

- Run the full `ib-test` suite in debug and release.
- Sanitizers where supported: ASAN + UBSAN (Linux via zigcc or clang), TSAN for
  the thread manager once it exists.
- Cross build matrix: Windows MSVC, Linux x86_64, wasm (compile + node tests).
- Golden output is committed under `src/ib/bench/golden/` (or inline in tests
  if ib's test runner has no file helper); normalize machine-dependent fields.

---

## 11. Benchmark suites for ib

Naming: `<module>/<suite>/<case>/<arg>`, e.g. `alloc/vec/push/4096`.
Every benchmark sets a unit and, where meaningful, bytes or items processed.
Every benchmark uses `DoNotOptimize` on results.

### Tier 1 (required for this plan)

| Module | Workloads | Size grid | Metrics |
| --- | --- | --- | --- |
| `alloc` | `Vec::push` (growing), `push` with capacity, `insert` front/middle, `erase`, iterate/sum, `String` append/find/format, `Box` new/drop | 16, 256, 4K, 64K | ns/op |
| `collections` | `HashMap` insert/find hit/find miss/erase/iterate, `HashSet` insert/find, `Queue` push/pop | 16, 256, 4K, 64K | ns/op |
| `core` | `fmt` int/float/Str, `hash` Str/u64, `Str` eq/cmp/split, `Slice` iterate/sum | 8, 64, 1K, 64K | ns/op, MB/s |
| `sync` | `Mutex` uncontended, `Atomic` add/CAS, `Arc` clone/drop, `RingBuf` write/read, MPMC push/pop | 1, 4 threads where applicable | ns/op |
| `serde` | JSON parse/serialize small/medium/large documents | 64 B, 4 KB, 256 KB | MB/s |

### Tier 2 (after Tier 1 is green)

| Module | Workloads |
| --- | --- |
| `io` | buffered read/write small chunks, `stdio` formatted output |
| `fs` | `Path` join/normalize, temp-file read/write |
| `thread` | spawn+join, N threads |
| `time` | `Instant::now`, datetime format |
| `log` | filtered-out record, emitted record |
| `app` | clap parse small/medium argv |

### Meta suite (harness overhead, required)

`bench/empty`, `bench/keep_running`, `bench/state_counter`,
`bench/clock_now`, `bench/do_not_optimize`, `bench/vector_push` (a trivial
workload) — used in section 12.

---

## 12. Validation against upstream Google Benchmark

### 12.1 Two harnesses, one workload

`tools/bench/compare/workloads.hpp` defines the workload bodies once as
templates/macros that both harnesses instantiate:

- Upstream side: Google Benchmark (STL allowed **only** in this dev-only
  project, never in `src/ib`).
- ib side: the same bodies through `ib::bench`.

`compare.py` runs both executables with `--benchmark_format=json`,
`--benchmark_repetitions=10`, `--benchmark_min_time=1s`, joins results by name,
and emits a Markdown + JSON report with median, CV, ratio, and pass/fail.

### 12.2 Run protocol

- Release build, LTO off, same compiler and flags per side.
- Pin to one CPU (Windows: `start /affinity`; Linux: `taskset -c`).
- Close other workloads; run each side 3 times, alternating order
  (A B B A A B) to cancel drift; use the best repetition set by median CV.
- Discard repetitions with CV > 5%; if the whole set is noisy, report
  `UNSTABLE` instead of a number.
- Warm up before measuring; `min_time` ≥ 1 s for stable workloads.
- Report median, not mean, for comparisons; keep mean/median/stddev/CV in the
  JSON.

### 12.3 Thresholds

Comparison of `ib::bench` vs upstream on the same workload:

| Workload duration | Acceptance |
| --- | --- |
| < 50 ns | absolute delta ≤ 2 ns/op, and ib ≤ 1.5× upstream |
| 50 ns – 1 µs | ratio in [0.90, 1.10] |
| > 1 µs | ratio in [0.95, 1.05] |

Additionally:

- **Harness overhead budget:** for any workload ≥ 200 ns, harness-induced
  overhead must be ≤ 5% of the measured time. Estimated by comparing against
  the upstream harness and by the meta suite.
- **Empty benchmark:** ib overhead per iteration ≤ upstream + 2 ns.
- **No hot-loop allocation:** allocation counter is exactly 0 after setup.
- **Regression gate (advisory):** versus the stored baseline, a Tier-1
  benchmark > 15% slower with CV ≤ 5% is flagged in the report; it fails only
  when `--strict` is passed (machine-specific baselines must not break CI).

A workload that fails a threshold is either (a) a real ib::bench bug to fix,
(b) a measurement artifact documented as `UNSTABLE`, or (c) a justified
divergence recorded in `docs/BENCHMARKING.md`. It is never silently waived.

### 12.4 Proving the lib is not the bottleneck

1. Meta suite: measure `bench/empty` and `bench/keep_running`; they must be
   within the empty-benchmark budget.
2. Pairing: for each ib workload, compare the ib harness number with the
   upstream harness number on the same body (section 12.3).
3. Scaling: run each workload at 4 sizes; the harness overhead is size
   independent, so a flat offset (not a growing one) indicates harness cost.
4. If a workload is too fast to measure (< 10 ns), batch it inside the body
   (`for (i = 0; i < K; ++i)`) and divide, with K recorded in the label. The
   harness must not be "fixed" by hiding behind a slow body.

---

## 13. Milestones and commit plan

Each milestone ends with: full build + `ib-test` green, a Telegram report, and
an updated checklist in this file (or in the PR description).

### M0 — Plan and provenance (this file)

- [x] `docs: Add the benchmarking plan and third-party license inventory`
- Exit: this PLAN.md approved; `docs/THIRD_PARTY.md` drafted.

### M1 — Skeleton and registration

- [x] `bench: Add the bench module skeleton and umbrella header`
- [x] `bench: Add benchmark registration and naming`
- [x] `bench: Add BENCHMARK and BENCHMARK_CAPTURE macros`
- [x] `build: Add the ib-bench target` (added: the exit criterion needs the binary)
- [x] `bench: Add registry unit tests`
- Exit: a benchmark can be registered and listed with `--benchmark_list_tests`.

### M2 — Execution core

- [x] `bench: Add wall-clock timing`
- [x] `bench: Add State, ranges, and iteration control`
- [x] `bench: Add DoNotOptimize and ClobberMemory barriers`
- [x] `bench: Add the runner with warmup and adaptive iteration estimation`
- [x] `bench: Add runner tests with a fake clock`
- Exit: a benchmark runs and prints iterations + ns/op; the barrier test passes.

### M3 — Statistics, reporters, CLI

- [x] `bench: Add statistics (mean, median, stddev, CV)`
- [x] `bench: Add system information for the report context` (added: every
      report opens with the CPU, its caches and the host)
- [x] `core: Fix the exponent of small floats in the scientific format` (added:
      a bug in `ib::fmt` that the reporters ran into)
- [x] ``core: Copy a `Dyn` instead of wrapping it`` (added: a bug in `ib::trait`
      that crashed `ib-bench`)
- [x] `bench: Add the console reporter`
- [x] `bench: Add JSON and CSV reporters`
- [x] `bench: Add CLI options and filtering`
- [x] `bench: Print floats with the digits printf prints` (added: see C.3)
- [x] `bench: Leave a late CSV counter out instead of panicking` (added)
- [x] `bench: Add reporter golden tests`
- [x] `bench: Move the filter into a file of its own` (added)
- Exit: `ib-bench --benchmark_format=json` produces a valid JSON document with
  the same shape as upstream; filters work.

### M4 — Complexity and counters

- [x] `bench: Keep the golden reports the same on every machine` (added: the
      expected reports must not depend on whether a compiler fuses a
      multiplication into an addition)
- [x] `bench: Reach the math functions through one header` (added: MSVC has
      none of the builtins the module used)
- [x] `bench: Add Big-O complexity fitting`
- [x] `bench: Add user counters`
- [x] `bench: Add an observer for the results of an instance` (added: what the
      golden suites need to see)
- [x] `bench: Take the results of a ported output test to upstream` (added:
      see C.2, row 10.1)
- [x] `bench: Port the upstream complexity and counter tests`
- Exit: complexity is reported for a scaling benchmark; counters appear in all
  three reporters.

### M5 — Multi-threaded execution (v1.1)

- [x] `bench: Add multi-threaded benchmark execution`
- [x] `bench: Port the upstream counter tests that run on threads` (added: the
      parts of M4's ports that needed threads)
- [x] `bench: Add contention benchmarks for Mutex and MPMC`
- Exit: `Threads(4)` runs and aggregates; TSAN-clean on Linux. The whole test
  suite ran clean under ThreadSanitizer and under AddressSanitizer with UBSan
  in cross builds for Linux, see C.4.

### M6 — Ported test suite and hot-path audit

- [x] `bench: Tell a reporter how its runs were set up` (added: upstream's
      `ReportRunsConfig`, which its tests of `--benchmark_min_time` read)
- [x] `bench: Say when the set-up and tear-down callbacks really run` (added:
      a comment that was wrong)
- [x] `bench: Let a file say which registry its macros fill` (added: the
      ports share one binary and must not see each other's benchmarks)
- [x] `bench: Port the upstream benchmark unit tests`
- [x] `bench: Port the upstream output tests` (added: the golden suites
      `reporter_output` and `repetitions`, and the two tests of what a file
      gets when only aggregates are asked for)
- [x] `alloc: Add a hook that watches the system allocator` (added: see C.3)
- [x] `bench: Add the allocation-free hot-path test`
- [x] `bench: Add the harness self-benchmarks`
- [x] `bench: Port three small upstream tests that were left` (added)
- Exit: all ported tests pass; zero hot-loop allocations; meta suite runs.
  756 tests pass. The measured loop allocates nothing in any of its forms, on
  one thread or on four. The meta suite runs: an iteration of the loop costs
  about a cycle on the implementation machine.

### M7 — Tier-1 ib benchmarks

- [x] `bench: Add alloc benchmarks`
- [x] `bench: Add collections benchmarks`
- [x] `bench: Add core benchmarks`
- [x] `bench: Add sync benchmarks`
- [x] `serde: Let a String be read out of a JSON document` (added: a bug in
      `ib::serde::json` that the benchmarks ran into)
- [x] `serde: Read the closing bracket of a JSON array or object` (added: a
      second one, see C.3)
- [x] `bench: Add serde benchmarks`
- Exit: every Tier-1 workload runs at 4 sizes and produces a JSON result.
  292 benchmarks with the meta suite. `alloc` and `collections` run at 16, 256,
  4096 and 65536, `core` at 8, 64, 1024 and 65536. `serde` runs at the three
  sizes section 11 gives it, and `sync` on one thread and on four, as that
  section has it. One run of all of them writes a JSON document without an
  error in it.

### M8 — Tier-2 ib benchmarks

- [x] `bench: Add io and fs benchmarks`
- [x] `bench: Add thread and time benchmarks`
- [x] `bench: Add log and app benchmarks`
- Exit: Tier-2 runs; no benchmark crashes on any supported platform. 73
  benchmarks, 365 with the tiers before. All of them ran to the end, and wrote
  a JSON document without an error in it, on the two platforms the
  implementation machine has: Windows x64 and Linux x86_64. The others are
  not verified, and CI does not build `ib-bench`, see C.4. A benchmark that
  needs the null device or the temporary directory reports an error instead
  of crashing where it does not get them.

### M9 — Upstream comparison harness

- [x] `tools: Add the pinned upstream Google Benchmark comparison project`
- [x] `tools: Add the JSON comparison report script`
- [x] `docs: Add BENCHMARKING.md with methodology and thresholds`
- Exit: `compare.py` produces a report for the meta suite and Tier 1. It does,
  for every benchmark there is: the two programs register the same 365 names.

### M10 — Baselines and findings

- [x] `bench: Fix the regressions found by the comparison` (one commit per
      fix). There were three things to fix in the harness, and each has its
      commit:
  - [x] `bench: Look a counter up by halving`: the last of eight counters
        took twice upstream's time to set by name
  - [x] `bench: Keep the failure of State::range out of the benchmark`: the
        frame of a benchmark function was 400 bytes larger than under
        upstream, see C.3
  - [x] `bench: Add --benchmark_stack_offset`: both harnesses call a
        benchmark function at one place relative to the cache lines, each at
        its own, and upstream has nothing to move it with
- [x] `tools: Let a comparison report say how its results were made` (added)
- [x] `docs: Say how the times of a threaded run add up` (added)
- [x] `tools: Average the runs of a program instead of picking one` (added)
- [x] `tools: Judge the two programs in pairs of runs` (added: the machine
      changes its speed between two runs that are minutes apart)
- [x] `build: Build ib-bench at four positions of its code` (added: where the
      linker puts a loop changes its time by up to 1.9 times)
- [x] `tools: Build the upstream program at four positions too` (added)
- [x] `tools: Compare the programs benchmark by benchmark, at four positions`
      (added)
- [x] `tools: Give ib-bench-upstream the stack offset of ib-bench` (added)
- [x] `tools: Compare the programs at four positions of the stack too`
      (added: where the frame of a benchmark function lies changes the time
      of a loop that writes to it by a tenth)
- [x] `tools: Run a benchmark that fails in eight more pairs` (added: four
      pairs can agree by chance, because a program is not at the same place
      in memory in every run)
- [x] `bench: Store the reference baseline results`
- [x] `docs: Record the final comparison report and known divergences`
- Exit: all section 12 thresholds pass or are documented as `UNSTABLE` /
  justified divergence; final Telegram report. The final session has 334
  `PASS`, no `FAIL`, 2 `DIVERGENCE` and 29 `UNSTABLE` of 365:
  `docs/BENCHMARK_REPORT.md`. The divergence is the counter that is set by
  name, which is faster than upstream's on purpose. `docs/BENCHMARKING.md`,
  "The results", says for each of the 29 what makes it unstable: a thread
  that does not start in a steady time, four threads on one object, a loop
  that allocates 64 KB or more, and single runs that are apart from the
  others of the same program. The report was sent.

### After M10: the runs of CI

The branch went to CI as a pull request. In the first run 29 of its 35 jobs
passed, among them the big-endian targets, the BSDs, macOS, iOS and
WebAssembly. Six failed, for three reasons, and each fix is a commit of its
own:

- [x] `sync: Align a 64-bit Atomic to its size on 32-bit x86`: Android x86
      did not build. The tests of the harness are the first users of a 64-bit
      atomic in the repository, and the ABI of 32-bit x86 aligns a 64-bit
      integer to 4 bytes. clang warns of an atomic operation on such a value,
      and a warning is an error in this build.
- [x] `bench: Silence the MSVC padding warning for State` and
      `bench: Keep the inline assembly concepts away from MSVC`: MSVC did not
      build. `State` is aligned to a cache line on purpose, and `__is_array`
      is not something MSVC has.
- [x] `bench: Give GCC one operand constraint in do_not_optimize`: under GCC,
      a value that the compiler knew was lost in the barrier. This is
      upstream's code, and upstream's test does not look at the value, see
      `docs/BENCHMARKING.md`, "Divergences from upstream".
- [x] `bench: Keep the box of the allocation count test alive under GCC`: GCC
      leaves out a `new` whose object it can see all of, and the test counted
      on it.

In the second run 32 jobs passed: GCC and Android x86 were among them now.
MSVC built further and stopped at the next thing:

- [x] `alloc: Use functions instead of lambdas in the boxed function vtable`:
      `Box<void(State&)>` did not compile. The harness is the first to box a
      function that takes a reference, and the MSVC of CI, the one of Visual
      Studio 2026 18.12, gets the parameters of the lambda wrong that
      `Box<R(T...)>` had for the call. clang, GCC and MSVC 19.44 compile it,
      and MSVC 19.51 compiles a reduction of it.

In the third run 34 jobs passed, MSVC for x64 and arm64 among them. The x86
build of MSVC compiled everything and stopped while it linked:

- [x] `bench: Divide by a count that is never zero in the statistics`: with
      link time code generation, MSVC has `statistics_mean` inline in a test
      that hands it no values, and warns of the division by their count there,
      although the function returns before it. A warning is an error in this
      build. The count is now one for no values, which gives the same mean.

**Commit discipline:** a commit may contain one file and 30 lines. Prefer that
over one 500-line commit. Never mix the harness, a benchmark suite, and a fix in
one commit. Each commit message says what changed and why, e.g.
`bench: Add adaptive iteration estimation to the runner`.

---

## 14. Telegram progress reporting

**Endpoint (user-provided):**

```bash
curl -X POST "$IB_BENCH_TELEGRAM_URL/sendMessage" \
  -H "Content-Type: application/json" \
  -d '{"chat_id": <chat id>, "parse_mode": "HTML", "text": "<message>"}'
```

The relay URL and the chat id are supplied out of band and are deliberately not
stored in the repository: the relay is unauthenticated, so the pair works like a
credential.

(use sendRichMessage with html, Send via /sendRichMessage. The catch is, the endpoint expects `rich_message` as a **JSON** object, not a string. {"chat_id": <chat id>, "rich_message": {"html": "<b>...</b>"}} is the shape that works.)

**When:** after each milestone (M0–M10), when a milestone is blocked, and when
the whole plan is done. Not after every commit (that is spam), unless the user
asks for commit-level updates.

**Status vocabulary:** `PENDING`, `TODO`, `DOING`, `DONE`, `BLOCKED`.

**Format:** HTML with a compact checklist. The user asked for
`<details><summary><input type="checkbox" checked>` formatting. Telegram's Bot
API HTML subset does not officially support `<details>`, `<summary>`, or
`<input>`; the relay may render richer HTML, so send the rich form first and,
if the endpoint rejects it, fall back to `<b>`, `<code>`, and `[x]` / `[ ]`
text checkboxes. Never drop the report because of a formatting error.

Template:

```html
<b>ib-bench</b> · M3 · <b>DONE</b>
<details>
<summary><input type="checkbox" checked> Statistics, reporters, CLI</summary>

<input type="checkbox" checked> statistics
<input type="checkbox" checked> console reporter
<input type="checkbox" checked> JSON/CSV reporters
<input type="checkbox" checked> CLI options and filtering
<input type="checkbox"> multi-threaded execution (M5)

<b>Tests:</b> 42/42 · <b>Commits:</b> 5 · <b>Next:</b> M4 complexity
</details>
```

Rules: escape `<`, `>`, `&` in dynamic text; keep messages under 4096 chars;
retry once on network failure; never block the build or the commit on Telegram;
log the payload to `build/telegram.log` when delivery fails. Do not send source
code, secrets, or benchmark output files, only the status summary.

---

## 15. Risks and mitigations

| Risk | Mitigation |
| --- | --- |
| Timer resolution makes sub-µs benchmarks meaningless | Batch iterations; compare medians with CV gating; document the floor |
| `DoNotOptimize` behaves differently on MSVC | One header, per-compiler implementation, optimizer-escape tests on all three compilers |
| ib lacks a needed primitive (regex, thread CPU time) | Document the divergence, use a minimal substitute, or defer the flag with a clear error |
| Port drifts from upstream behavior | Port upstream tests first, then implement until they pass |
| Benchmark noise pollutes the comparison | Pinned CPU, alternating runs, CV filtering, median, 3 independent runs |
| Harness overhead hides in fast workloads | Meta suite + 4-size scaling check + 5% overhead budget |
| Upstream comparison uses STL and sneaks into ib | Separate CMake project under `tools/bench/compare/`, never linked into ib targets |
| Telegram formatting rejected | Rich template first, supported-HTML fallback |
| Scope creep (perf counters, regex, color, threads) | Explicit v1 list in section 8; everything else is deferred |

---

## 16. Open questions for review

1. **Benchmark binary name:** `ib-bench` (proposed) or `bench`?
2. **Module name:** `ib::bench` (proposed) or `ib::benchmark` to match upstream?
3. **Headline statistic:** keep upstream's mean, or report median as the
   headline (proposed) and keep mean in the aggregates?
4. **Filter syntax:** glob + substring (proposed) vs implementing a regex
   subset. Regex is a large port on its own.
5. **Threading:** required in v1, or M5/v1.1 (proposed)?
6. **Comparison baseline:** should the upstream comparison project pin a Google
   Benchmark release tag or a commit? A commit is proposed for reproducibility.
7. **Repo for the comparison harness:** keep it in this monorepo under
   `tools/bench/compare/` (proposed) or a separate repo?
8. **Baseline file location:** `bench/baseline/<platform>-<compiler>.json`
   (proposed) vs `build/` (not committed). Committed is proposed so regressions
   are reviewable; it is advisory, not a CI gate.

---

## 17. Definition of done

- [x] `ib::bench` is a zero-STL module with no `std::` in `src/ib/bench/**`.
- [x] Upstream-equivalent unit tests pass.
- [x] Console, JSON, and CSV reporters produce stable, golden-tested output.
- [x] Tier-1 and Tier-2 ib benchmark suites run.
- [x] The comparison report shows ib::bench within the section 12.3 thresholds
      on paired workloads, or documents each exception. 334 of 365 are within
      them, none fails, and `docs/BENCHMARKING.md` has the reason for each of
      the other 31.
- [x] Hot loop is allocation-free and within the overhead budget.
- [ ] All supported platforms build warning-free; `ib-test` is green. Open
      until CI has run again: 29 of its 35 jobs passed in the first run, 32 in
      the second and 34 in the third, and what MSVC, GCC and Android x86
      failed on is fixed in the commits of "After M10" in section 13. CI does
      not build `ib-bench` on any platform.
- [x] Licenses and provenance are recorded.
- [x] `docs/BENCHMARKING.md` explains how to reproduce every number. One is
      marked there as coming from a test program that is not in the
      repository.
- [x] Final Telegram report sent.

---

## Appendix A: reference commands

```bash
# configure a release benchmark build
xmake f -c -p windows -a x64 -m release --lto=n

# build and run the library tests
xmake build ib-test
./build/windows/x64/release/ib-test

# build and run benchmarks
xmake build ib-bench
./build/windows/x64/release/ib-bench --benchmark_filter='alloc/*'

# list benchmarks
./build/windows/x64/release/ib-bench --benchmark_list_tests

# JSON output
./build/windows/x64/release/ib-bench --benchmark_format=json \
  --benchmark_out=build/bench.json --benchmark_out_format=json

# compare against upstream Google Benchmark: results that are there
python tools/bench/compare.py \
  --ib build/windows/x64/release/ib-bench.json \
  --upstream build/upstream-bench.json \
  --thresholds docs/bench-thresholds.json \
  --out build/bench-compare.md

# or let the script run both programs, at four positions of code and stack
# (docs/BENCHMARKING.md, "The protocol", has the whole command)
python tools/bench/compare.py --run \
  --ib-exe <ib-bench and its three padded builds> \
  --upstream-exe <ib-bench-upstream and its three padded builds> \
  --stack-offsets 0,16,32,48 --confirm 8 --cpus 2 --high-priority \
  --out build/bench-compare.md
```

## Appendix B: upstream references

- Google Benchmark: https://github.com/google/benchmark
  (pin the exact commit before porting; core files are `include/benchmark/benchmark.h`,
  `src/benchmark_runner.cc`, `src/benchmark_register.cc`, `src/statistics.cc`,
  `src/complexity.cc`, and the reporters).
- EASTL benchmark sources:
  https://github.com/electronicarts/EASTL/tree/master/benchmark/source
  (`EASTLBenchmark.h/.cpp`, `BenchmarkVector.cpp`, `BenchmarkHash.cpp`,
  `BenchmarkString.cpp`, `BenchmarkSort.cpp`, `BenchmarkAlgorithm.cpp`, ...).
- ib conventions: `AGENTS.md`, `README.md`, `src/ib/test/test.hpp`.

## Appendix C: decisions and corrections at approval (2026-12-15)

The plan was approved as written. This appendix records how its open questions
were settled and where its text did not match upstream Google Benchmark or the
`ib` code. `docs/BENCHMARKING.md` is the authoritative list of divergences once
it exists; this appendix only explains the starting point.

### C.1 Open questions (section 16)

All eight were settled with the proposed option:

1. The binary is `ib-bench`.
2. The module is `ib::bench`.
3. The median is the headline statistic for comparisons; the mean stays in the
   aggregates.
4. The filter is substring + glob, not regex.
5. Threading is milestone M5, after the single-threaded core and before the
   suites.
6. Upstream is pinned by commit: Google Benchmark
   `a6b4a9f00b36c19af9997d68a1cf6e0b5b3d032c` (tag `v1.10.0`, 2026-10-14).
   EASTL is referenced at `e323f67e5d93fdadcd44f7998069d804697b1945`.
7. The comparison harness lives in this repository under `tools/bench/compare/`.
8. The baseline is committed under `bench/baseline/` and is advisory.

### C.2 Corrections against upstream v1.10.0

| Section | Plan text | Upstream | What `ib::bench` does |
| --- | --- | --- | --- |
| 8.1 | duplicate names get `#1`, `#2` | names are not changed; `family_index` tells duplicates apart | suffixes duplicate family names, as this plan asks (a divergence) |
| 8.2 | warm up by doubling, then estimate | each retry multiplies the iteration count by `1.4 * min_time / elapsed`, or by 10 while the last run was under 10% of `min_time`; warm-up is a separate phase, off by default | follows upstream |
| 8.3 | CPU time from `ib::sys` | CPU time drives the iteration search by default | `ib::sys` has no CPU clock, so `bench/timer.cpp` reads one per platform |
| 8.4 | `_min` and `_max` aggregate rows | default aggregates are mean, median, stddev, cv | adds min and max after upstream's four (a divergence) |
| 8.5 | console columns NAME, ITERATIONS, TIME, TIME/OP | Benchmark, Time, CPU, Iterations, UserCounters | follows upstream, so the ported output tests apply |
| 8.5 | JSON `counters` object | counters are top-level keys of each run | follows upstream |
| 8.7 | fits O(2^n) and O(n!) | no such curves | adds both (a divergence); the automatic fit considers them only while the curve stays finite |
| 8.9 | threads land in M7 | n/a | M5, as section 13 says |
| 8.9 | a platform that cannot start threads fails loudly | n/a | no supported platform is one: `ib` builds for WebAssembly with pthreads. A benchmark that needs an even number of threads and gets an odd one reports an error for that instance |
| 8.9 | `Threads(n)` | all threads but one are started, the last runs on the calling thread; iterations, times and counters are totals over the threads; the least time is CPU time of all threads together | follows upstream |
| 10.1 | `statistics_test`, `json_output_test`, `csv_output_test` | the first is `statistics_gtest`; the other two do not exist, their expectations live in `reporter_output_test.cc` | the three ports are split that way |
| 10.1 | port the tests | the output tests match every line with a regex | a ported output test is a `golden::Suite`: its benchmarks run on a fake clock, and its three reports are compared, byte for byte, with what upstream prints for the same runs. Upstream's own `ComputeStats` and `ComputeBigO` make the aggregates and the fit of the expected text, so the port's statistics and complexity fit are checked against upstream's code, see `tools/bench/golden/README.md` |
| 10.1 | port the tests | test times are decimal (42 ns an entry), and noisy where they are real | ported tests use times that are exact in binary, so that the last digit of every reported number is the same on every machine; where upstream's constants cannot give that, the port says so in the file |
| 8.8 | `SetCounter(name, value)` | `state.counters["name"] = value`, a map whose entries stay put | `State::set_counter` and `State::counter`; the counters keep their address while others are added, as in the map |
| 4 | keep the original SPDX identifier | files carry the Apache header and no SPDX line | ported files keep the copyright line, state `Apache-2.0`, and say they were modified |
| 8.1 | `--benchmark_list_tests` prints names | each reporter has a `List`: names one per line on the console, a `benchmarks` array in JSON, a `name` column in CSV | follows upstream |
| 8.6 | the v1 flag list | also `--benchmark_dry_run`, `--benchmark_enable_random_interleaving`, `--benchmark_perf_counters`, `--v`, and every flag can be given as a `BENCHMARK_*` environment variable | only the v1 list, and only on the command line; anything else is an unrecognized flag |
| 8.6 | "invalid values produce an error and a usage line" (10.2) | a bad format, color or time unit prints the usage and exits with 0; an unrecognized flag exits with 1 | every bad flag or value prints the reason and the usage, and exits with 1 |
| 8.6 | `--benchmark_context=<key>=<value>` | a comma-separated list of pairs with exactly one `=` each; the first value of a repeated key wins | follows upstream |
| 8.5 | CSV: one row per benchmark | a counter that is not in the first report has no column: a debug build aborts, a release build drops it silently | drops it and warns once per counter |
| 10.3 | golden output, normalized | the output tests match lines with regular expressions | the expected reports are generated by running upstream's reporters on the same results, see `tools/bench/golden/README.md`; nothing needs normalizing because the context is injected |
| 12.1 | `workloads.hpp` has the workload bodies, written once for both harnesses | n/a | the workloads are not written a second time. The suites themselves, `src/ib/**/*_bench.cpp`, are built again in `tools/bench/compare`, where `shim/ib/bench.hpp` stands in for `ib/bench.hpp` and puts the names of `ib::bench` on upstream's API. Every benchmark of `ib-bench` has its counterpart, under the same name |
| 12.2 | compare CPU time, as upstream's tools do | the CPU clock of a thread ticks every 15.6 ms on Windows | `compare.py` compares the wall clock by default, and computes the statistics itself from the repetitions of both programs |
| 12.2 | run each side 3 times, alternating order, and use the best repetition set | n/a | the two programs take turns benchmark by benchmark, so that the two times of a pair are seconds apart: the machine changed its speed by a factor of 1.7 within an afternoon, and by 1.5 within one run. Each program is built four times, with 0, 16, 32 and 48 bytes in front of its code, and a round uses the next build of each: where the linker puts a loop changes its time by up to a factor of 1.9, in either program alike. A round also moves the stack of the benchmark functions by 0, 16, 32 or 48 bytes in both programs: where the frame of a function lies changes the time of a loop that writes to it by a tenth, and each harness calls its benchmarks at one such place. The time of a program is the geometric mean over the rounds, the verdict is on the ratio of the two times, and a `FAIL` needs every pair outside of the threshold on the same side: the four, and eight more that a benchmark gets when it fails over the four (`--confirm 8`), because a program is not at the same place in memory in every run and four pairs can agree by chance, see `docs/BENCHMARKING.md` |
| 12.1 | `--benchmark_repetitions=10`, `--benchmark_min_time=1s` for every benchmark | n/a | the suite in which the harness measures itself, `bench/*`, is run that way. The other 348 benchmarks are run with 5 repetitions of 0.2 s each: four rounds of both programs take an hour and a half so, and more than eight hours the other way. A run whose repetitions scatter by more than 5% does not count either way |
| 12.3 | a workload that fails is a bug, a measurement artifact documented as `UNSTABLE`, or a justified divergence | n/a | the report gives a verdict by rule, and no list of names lets a benchmark off: `UNSTABLE` is a benchmark whose repetitions scatter or whose pairs do not agree, and `docs/BENCHMARKING.md`, "The results", says what was found behind each of the 29. A `DIVERGENCE` needs an entry in `docs/bench-thresholds.json` with its reason, and there is one entry |
| 8.6 | the v1 flag list | no such flag | one flag more, `--benchmark_stack_offset=<bytes>`, added in M10 for the comparison: both harnesses align their state to 64 bytes and so pin the frame of a benchmark function to one place relative to the cache lines |

### C.3 Corrections against the `ib` code

- `AGENTS.md` and `README.md` do not exist. Conventions are taken from the code
  and from `TOOLING.md`.
- Constraint 3: allocating `ib` APIs do not take an allocator argument;
  containers default theirs (`Vec<T, A = alloc::Global>`). `ib::bench` follows
  the code.
- Section 10.2 relies on allocator hooks. `ib::alloc` had none, so one is added
  to `alloc::System` for the allocation-free test. It sees the buffers of the
  containers and not the objects of `Box` and `Arc`, which come from `new`. The
  test wants both, so the test program also replaces `operator new` and counts
  there. ThreadSanitizer has an `operator new` of its own that cannot be
  replaced: a build with it counts the system allocator only.
- The ports of upstream's tests share one binary, where upstream has a program
  per test. Benchmarks that the macros register would all land in the registry
  of the process, so the macros register with `IB_BENCH_REGISTRY`, which a file
  can point at a registry of its own.
- `ib` has no sort and no fake clock. The statistics carry their own sort and the
  runner takes its clock as a parameter.
- `ib::serde::json` writes strings unescaped and `f64` with six fixed decimals,
  so the JSON reporter formats its own output.
- `app::Clap` ignores unknown options, so the benchmark flags use a small parser
  of their own that reports them.
- Section 7 formats numbers "via `ib::fmt`". `ib::fmt` computes the digits of a
  float in floating point: the seventeenth significant digit that JSON needs is
  off, zero prints as `0e+00` whatever the precision, and a tie rounds away from
  zero where printf rounds to even. The reports are defined by printf's output,
  so `bench/decimal.cpp` converts the exact value in integer arithmetic and the
  three formats (`%f`, `%e`, `%g`) are built on that. `ib::fmt` is unchanged.
- Two bugs in `ib` itself surfaced and were fixed in commits of their own:
  `{e}` printed a wrong exponent for values below 0.1, and copying a non-const
  `Dyn` wrapped the copy instead of copying it.
- The benchmarks of M7 found two more, both in `ib::serde::json`, and both
  fixed in commits of their own. A `String` could not be read out of a
  document: the code for it did not compile, and nothing instantiated it. And
  an array or object inside of another one ended the outer one, because the
  reader left the closing bracket unread: `[[1,2],[3]]` read as one row,
  without an error. The benchmark gave it away by reading 256 KB as fast as
  64 bytes.
- Section 11 asks for formatted output on the standard streams. A benchmark
  that prints there prints into the report of its own run, and into the JSON
  document when that is the format. The `io` and `log` benchmarks write to the
  null device instead, and the `log` ones use a logger of their own.
- `sync::RingBuf::push` can turn a value away while the ring is almost empty.
  A thread that is descheduled halfway through a `pop` keeps its cell until it
  runs again, and other threads that go round the ring meanwhile find that
  cell occupied. That is how the algorithm works, not a bug, but a benchmark
  that took a put into a ring of 1024 with four values in it for certain hung
  on it. The benchmark now tries again and counts.
- `ib` has no math module, and MSVC has none of the compiler builtins the code
  is written against beyond the few `core/mod.hpp` maps. `bench/math.hpp` holds
  the square root, the power, the base-2 logarithm and `ldexp` for both.
- xmake's compile cache preprocesses a file before it compiles it. For a file
  with CRLF line endings that leaves a carriage return in every line of a raw
  string that spans lines. The expected reports of the golden tests are
  therefore written with one literal per line.
- An `ib::assert_` with a message puts the message together in the frame of
  the function it is written in: a `PanicInfo` of 568 bytes. `State::range`
  had one and is inlined into the benchmark that calls it, so 64 of the 132
  benchmark functions had a frame 350 to 440 bytes larger than under
  upstream. The harness now fails out of line there. The library has the same
  in every small function that asserts with a message and is inlined into a
  loop; that is left as it is, and noted in `docs/BENCHMARKING.md`.

### C.4 Toolchains on the implementation machine

Only LLVM clang 23 on Windows (x64 and x86) could build `ib` there: the installed
MSVC is 19.44 and the WSL compilers are GCC 11 and clang 19, all below the
minimums in `src/ib/macros.hpp`. Every other platform in section 9 depends on CI.

What that machine did verify. Every commit was built and tested on Windows x64
in debug mode. The other configurations ran before most commits and at the end
of every milestone:

- Windows x64 in release mode, and from M4 on Windows x86.
- Linux x86_64: a cross build with the same clang against the headers and
  libraries of a WSL Ubuntu 22.04, tests run in WSL.
- From M4 on, a build with `-mfma -ffp-contract=fast`, which stands in for the
  compilers that fuse a multiplication into an addition on their own.
- From M5 on, the sanitizers, as cross builds for Linux that link the runtime
  of the WSL clang 19: ThreadSanitizer, and AddressSanitizer with UBSan and
  leak detection. Both ran the whole test suite without a report. A deliberate
  data race is reported by the same runtime, so the silence means something.
- From M6 on, the names of the instances that a ported test registers are
  compared with the list that the test program of the pinned upstream prints
  with `--benchmark_list_tests`, built and run in WSL. The upstream programs of
  the output tests were run there too, to see what they report.

Not verified there: MSVC, GCC, macOS, iOS, the BSDs, Android, WebAssembly, any
arm64 or big-endian target. The CI workflows run the tests on all of them, but
they build only the default targets, and `ib-bench` is not one.

CI builds in `releasedbg` mode with link time optimization, which that machine
had not done until the first run of CI failed in six jobs. What stood in for
the compilers of CI while those were fixed:

- MSVC 19.44 for the MSVC of CI, which is the one of Visual Studio 2026
  18.12. It compiles the library when the version check of `ib/macros.hpp`
  is lowered, all but three files of `core` and `fs`, which clang-cl compiled
  in their place. Built so, with and without `/GL`, the tests pass on x64 and
  x86, and the sources compile for arm64. MSVC 19.44 reports the two errors
  of the first run as they were. The error of the second run it does not
  have, and a reduction of the code compiles with MSVC 19.51 as well, the
  newest that could be tried anywhere; nor does it give the warning of the
  third run. Those two fixes only CI could confirm, and for the first of
  them it has.
- GCC 11 for GCC 16, for what can be shown in a file of its own: the barrier
  that loses a value, and the `new` that is left out.
- clang with `--target=i686-linux-gnu` for Android x86, which reports the
  error of CI as it was, and nothing else in the files it could compile
  there: all but one, for which a system header was missing.

The machine is part of the record of M10. Its processor ran at 4.5 GHz until
the afternoon of the day of the final session and at 2.4 to 3.1 GHz from then
on, without its turbo. The final report and the baseline are of the lower
speed. A ratio between the two programs does not depend on it, because the two
times of a pair are seconds apart; a time in nanoseconds does, and
`docs/BENCHMARKING.md` gives its times in cycles for that reason.
