# Benchmarking ib

`ib::bench` is the micro-benchmark harness of `ib`: a port of Google Benchmark
v1.10.0 to the `ib` standard library, with no STL in it. This document says how
to run the benchmarks, how to write one, how a number comes about, how the
harness was checked against its original, and where it differs from it.

- [Running the benchmarks](#running-the-benchmarks)
- [Writing a benchmark](#writing-a-benchmark)
- [How a number is made](#how-a-number-is-made)
- [How the harness was checked](#how-the-harness-was-checked)
- [The comparison with upstream](#the-comparison-with-upstream)
- [The baseline](#the-baseline)
- [Divergences from upstream](#divergences-from-upstream)
- [What the benchmarks found](#what-the-benchmarks-found)

## Running the benchmarks

The benchmarks are in `ib-bench`, which is built on demand:

```sh
xmake f -m release --lto=n
xmake build ib-bench
build/linux/x86_64/release/ib-bench
```

Measure release builds only, and without link time optimization. A debug
build measures the assertions of the library. Link time optimization lets the
compiler see from a benchmark into the library and back, and then what is
measured is no longer the function a program would call.

`ib-bench` takes the flags of Google Benchmark, and one of its own:

| Flag | |
| --- | --- |
| `--benchmark_list_tests` | print the names and run nothing |
| `--benchmark_filter=<text>` | run the benchmarks the text selects, see below |
| `--benchmark_min_time=<n>s` or `<n>x` | how long a repetition runs at least, or exactly how many iterations. Default `0.5s` |
| `--benchmark_min_warmup_time=<n>` | seconds to run a benchmark before it is measured. Default 0 |
| `--benchmark_repetitions=<n>` | repeat every benchmark, and report the aggregates over the repetitions |
| `--benchmark_report_aggregates_only` | report the aggregates and not the repetitions |
| `--benchmark_display_aggregates_only` | the same for the display only; a file still gets everything |
| `--benchmark_format=console\|json\|csv` | the format on the standard output |
| `--benchmark_out=<file>`, `--benchmark_out_format=json\|console\|csv` | write a report to a file as well |
| `--benchmark_color=auto\|yes\|no` | color the console report. Default `no` |
| `--benchmark_counters_tabular` | a column per user counter |
| `--benchmark_context=<key>=<value>,...` | lines to add to the context of the report |
| `--benchmark_time_unit=ns\|us\|ms\|s` | the unit for benchmarks that do not say theirs |
| `--benchmark_stack_offset=<bytes>` | call the benchmark functions with their frames that much further down the stack, 0 to 4096. Default 0. What it is for is under [the protocol](#the-protocol) |

A flag that is not in the table, or a value that a flag does not take, prints
the reason and the usage, and the program exits with 1.

The filter is not a regular expression. A text with a `*` or a `?` in it is a
glob that has to match the whole name: `alloc/*` selects the names that start
with `alloc/`. Any other text selects the names it occurs in. A leading `-`
turns the selection around. An empty text, or `all`, selects everything.

```sh
ib-bench --benchmark_filter='collections/hash_map/*'
ib-bench --benchmark_filter=push
ib-bench --benchmark_filter='-fs/*'
ib-bench --benchmark_filter='sync/*' --benchmark_repetitions=10 \
    --benchmark_format=json --benchmark_out=build/sync.json
```

A benchmark is called `<module>/<suite>/<case>`, and `/<argument>` and
`/threads:<n>` where it has them: `alloc/vec/push/4096`,
`sync/mutex/lock/threads:4`.

### Reading a report

```
-----------------------------------------------------------------------
Benchmark                             Time             CPU   Iterations
-----------------------------------------------------------------------
alloc/vec/push/4096                3720 ns         3893 ns        20070 items_per_second=1.05225G/s
```

`Time` is the wall clock time of one iteration and `CPU` the CPU time of the
thread that ran it. `Iterations` is how often the measured loop ran. What
follows are the counters of the benchmark: rates, which the harness divides by
the time, and whatever else the benchmark counted. With repetitions there is a
row per repetition, and rows called `_mean`, `_median`, `_stddev`, `_cv`,
`_min` and `_max` for the aggregates over them.

On Windows the CPU clock of a thread ticks every 15.6 ms. A benchmark that ran
for half a second has a CPU time that is good to three percent and no better.
The wall clock is the one to read there.

## Writing a benchmark

A suite is a file `src/ib/<module>/<name>_bench.cpp`, next to what it
measures. xmake compiles every such file into `ib-bench` and none of them into
the library.

```cpp
#include "ib/alloc.hpp"
#include "ib/bench.hpp"

namespace ib::bench::suites
{

// Fills a vector that has the room: the cost of the element alone.
static void vec_push_reserved(State& state)
{
    const auto n = usize(state.range(0));
    auto v = Vec<i64>::with_capacity(n);     // set-up: not measured
    for (auto _ : state)                     // the measured loop
    {
        v.clear();
        for (auto i = usize{0}; i < n; ++i)
        {
            v.push(i64(i));
        }
        bench::do_not_optimize(v);           // the result is used
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(vec_push_reserved)
    .name("alloc/vec/push_reserved")
    .arg(16).arg(256).arg(4096).arg(65536)
    .unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
```

The rules the suites of this repository keep:

- **The name** is `<module>/<suite>/<case>`. The argument and the thread count
  are added by the harness.
- **Sizes.** A workload that has a size runs at four of them, so that a cost
  that grows can be told from one that does not: 16, 256, 4096 and 65536 for
  `alloc` and `collections`; 8, 64, 1024 and 65536 for `core`.
- **The unit** is set, and items or bytes processed where there are any. The
  report then has a rate, which is easier to hold against another size than a
  time is.
- **Every result goes through `bench::do_not_optimize`.** A result that nothing
  uses is not computed. An input that the compiler can see through is computed
  at compile time: pass it through the barrier once before the loop.
- **Set-up is outside the loop.** What cannot be outside is put between
  `state.pause_timing()` and `state.resume_timing()`, and then an iteration
  has to be long, because a pause leaves about a tenth of a microsecond in the
  measurement (see below). `collections/hash_map/erase` shows how to make it
  long.
- **Counters are added before the loop.** The first `set_counter` or `counter`
  for a name allocates. In the loop, count through the reference that
  `state.counter(name)` returns: setting by name looks the name up every time.
- **Nothing is printed.** The standard output is where the report goes, and in
  the JSON format it is a document. A benchmark of output writes to the null
  device, and a benchmark of the logger has a logger of its own.
- **An operation that can fail is checked** before the loop, and the benchmark
  ends with `state.skip_with_error` if it does. A read that stops early looks
  like a fast read.
- **A thread count needs a shared object**, which a function-local static is,
  and a workload that is still right when the threads interleave. On four
  threads a ring buffer can turn a put away although it is almost empty.

The suites are also built against upstream, see below. That build has a
stand-in for `ib/bench.hpp` with the part of `ib::bench` that the suites use.
A suite that is the first to use a fixture, a complexity fit or a statistic of
its own has to add that to `tools/bench/compare/shim/ib/bench.hpp`.

What `ib::bench` has beyond this example is what Google Benchmark has, under
the names `ib` gives things: `keep_running`, `keep_running_batch`, ranges and
products of arguments, argument names, fixtures (`BENCHMARK_F` and its
relatives), templates, captures, set-up and tear-down callbacks, manual and
wall clock timing, complexity fits, and statistics of your own.
`src/ib/bench/bench.hpp`, `registry.hpp` and `state.hpp` document all of it.

## How a number is made

This is upstream's method, kept as it is.

**The iteration count.** A benchmark function is called with a count of
iterations for its measured loop. The first call asks for one. While a call
comes out shorter than the least time, the next asks for more: ten times as
many as long as the last call took under a tenth of the least time, after that
as many as the rate of the last call says will fill 1.4 times the least time.
The call that is long enough is the one that is reported. So the function runs
several times, and only its last run counts. A benchmark that gives a count
with `iterations` runs once, for that count.

**Repetitions.** With repetitions the count is found once, in the first one,
and every repetition runs for it. The aggregates are over the repetitions: the
mean, the median, the standard deviation, the coefficient of variation, the
minimum and the maximum of their times, and of every counter.

**The clocks.** The wall clock and the CPU clock of the thread are read when
the measured loop starts and when it ends, never in between. Which of them
decides whether a run was long enough is the CPU clock, unless the benchmark
asks for the wall clock (`use_real_time`), for times of its own
(`use_manual_time`) or for the CPU time of the whole process
(`measure_process_cpu_time`).

**Threads.** On `n` threads the function runs `n` times at once, each with a
state of its own, and the loops start together. The iterations, times and
counters that are reported are the sums over the threads. A time per iteration
is one sum divided by the other, so it is what an iteration takes on one
thread, and a rate is per second of the run, not of all the threads' seconds
together.

**What the harness adds.** On the machine this was written on, an Intel
i5-12500H under Windows 11:

| | |
| --- | --- |
| an iteration of the measured loop | about 0.22 ns, a cycle of the CPU |
| a counter counted through its reference | 1.8 ns |
| a counter set by name: the only one, and the last of eight | 5 ns and 35 ns |
| a pause and a resume | about 120 ns left in the measured time |
| the start and the end of a run | four clock reads, about 250 ns, outside of the measurement |

A pause costs that much because the timer is two clocks, and they are read
while it stops and while it starts again: the read of the CPU clock that
starts the timer falls behind the read of the wall clock, and is measured by
it. Upstream reads its clocks in the same order and leaves the same in. The
numbers are those of `ib-bench --benchmark_filter='bench/*'`, the suite in
which the harness measures itself.

**What it does not add** is an allocation. A test counts every block that a
thread is handed between the start and the end of its measured loop, in all
three forms of the loop, with counters, pauses and manual times, on one thread
and on four. The count is zero (`src/ib/bench/hot_path_test.cpp`).

## How the harness was checked

A port of a measuring instrument is worth what the evidence that it measures
like the original is worth. There are three kinds.

**Upstream's tests, ported.** `docs/THIRD_PARTY.md` lists every test file of
upstream and what became of it. The ports run on clocks that only the
benchmarks move, so what the runner does is the same on every machine and a
test can say exactly what it must have reported: the iteration counts, the
times, the rates. Every port also compares the names of the instances that its
registrations expand to with the list that the upstream program prints for
the same registrations.

**Reports, byte for byte.** The golden tests hand the results of a run to
upstream's own reporters, with upstream's code computing the aggregates and
the complexity fit, and compare what the port prints with what they print:
console, JSON and CSV, to the last digit. `tools/bench/golden/README.md` has
the details.

**The same workload under both harnesses.** The rest of this document.

## The comparison with upstream

`tools/bench/compare` builds a second program out of the benchmark suites,
`ib-bench-upstream`, in which Google Benchmark at the pinned commit does the
measuring. The suites are compiled as they are. A header stands in for
`ib/bench.hpp` and puts the names of `ib::bench` on upstream's state,
registration and optimizer barriers; everything the suites do with `ib` is the
same code out of the same library. Both programs register the same benchmarks
under the same names, all of them.

A difference between the two programs is therefore a difference between the
harnesses, and not one of the workload, the compiler or the library.
`tools/bench/compare/README.md` has the build.

### The protocol

`tools/bench/compare.py --run` runs both programs and compares:

```sh
R=build/windows/x64/release
U=build/compare
python tools/bench/compare.py --run \
    --ib-exe $R/ib-bench.exe $R/ib-bench-pad16.exe \
        $R/ib-bench-pad32.exe $R/ib-bench-pad48.exe \
    --upstream-exe $U/ib-bench-upstream.exe $U/ib-bench-upstream-pad16.exe \
        $U/ib-bench-upstream-pad32.exe $U/ib-bench-upstream-pad48.exe \
    --filter 'bench/*' --cpus 2 --high-priority \
    --out build/bench-compare.md --json-out build/bench-compare.json
```

- **Release builds, no link time optimization, one compiler** and the same
  flags on both sides.
- **Pinned to one CPU**, with `--cpus`. On a CPU with two kinds of cores, pick
  one of the fast ones, and not the first, where the system does its own work.
  A suite that runs on four threads is pinned to four CPUs, one per core:
  `--filter 'sync/*' --cpus 0,2,4,6`.
- **Benchmark by benchmark.** One program runs a benchmark, the other runs the
  same one right after it, and then it is the turn of the next benchmark.
  Which program goes first alternates from round to round.
- **Four rounds, at four positions of the code.** Each program is given in
  four builds, and a round uses the next build of each. This is the part that
  needs explaining, below.
- **Ten repetitions of at least a second each** per run, after a tenth of a
  second of warm-up. `--repetitions`, `--min-time` and `--warmup` change that,
  and the report says what was used.
- **The wall clock** is what is compared, because of the CPU clock of
  Windows. `--metric cpu_time` compares the other.

The script computes the statistics itself from the repetitions, the same way
for both programs. It does not use the aggregate rows of either.

**A pair** is one benchmark, run by one program and then by the other. It has
the median of the repetitions of each, and it counts when the repetitions of
both scatter by 5% at most.

The two times of a pair are seconds apart, and that is on purpose. The machine
does not hold still: on the laptop this was measured on, the same loop took
1.8 ns at one time of the afternoon and 3.1 ns an hour later, and nothing had
changed but what else the machine was doing and how warm it was. An earlier
version of the script let one program run all of its benchmarks before the
other started. Ten minutes lay between the two times of a pair then, and when
the machine changed its speed in one of them, half of the benchmarks of that
round came out 1.5 times slower in one program.

**The position of the code.** How long a loop takes depends on where the
linker put it. `ib-bench-pad16`, `ib-bench-pad32` and `ib-bench-pad48` are
`ib-bench` with that many bytes in front of its code and nothing else changed:
the same object files, the same library, the same harness.
`tools/bench/pad.cpp` is those bytes, and `tools/bench/compare` builds
`ib-bench-upstream` the same four times. What an iteration takes in each:

| | `ib-bench` | `-pad16` | `-pad32` | `-pad48` |
| --- | ---: | ---: | ---: | ---: |
| `core/slice/fold/64` | 22.1 ns | 28.7 ns | 21.2 ns | 15.3 ns |
| `collections/queue/iterate/16` | 10.9 ns | 7.5 ns | 7.6 ns | 8.7 ns |
| `fs/path/push/16` | 616 ns | 514 ns | 533 ns | 568 ns |

| | `ib-bench-upstream` | `-pad16` | `-pad32` | `-pad48` |
| --- | ---: | ---: | ---: | ---: |
| `core/slice/fold/64` | 15.5 ns | 22.0 ns | 28.1 ns | 20.9 ns |
| `collections/queue/iterate/16` | 6.8 ns | 7.7 ns | 9.3 ns | 11.0 ns |
| `fs/path/push/16` | 516 ns | 522 ns | 550 ns | 620 ns |

The loop of the first benchmark is the same instructions in both programs.
It takes one of four times, and sixteen bytes decide which. Both programs go
through the same four, one step apart. A comparison of one build of each
compares two positions: it had this benchmark down as 1.4 times slower under
`ib::bench`, and with the builds one column to the right it would have been
1.3 times slower, and another column on 1.3 times faster.

A processor keeps what it knows about code by address, the decoded
instructions and the history of the branches among it, and that is as far as
this document goes into the why. Functions are aligned to 16 bytes and a cache
line has 64, so the four builds are the four places that a function can have
in a cache line.

**The time of a program** for a benchmark is the geometric mean of its medians
over the pairs that count, and **the ratio** of the two times is what the
thresholds are held against. It is the geometric mean of the ratios of the
pairs. What a position does to one program in one pair, it does to the other
program in another, and over the four it cancels: the four pairs of
`core/slice/fold/64` above have ratios of 1.43, 1.30, 0.75 and 0.73, and the
ratio over them is 1.01.

**The verdict.**

- `PASS`: the two times are within the threshold.
- `FAIL`: they are outside of it, and so is every pair that counts, all of
  them on the same side. A `DIVERGENCE` is the same with a recorded reason,
  see below.
- `UNSTABLE`: there is nothing to compare. No pair counts; or the times are
  outside of the threshold and the pairs do not agree on it, some being
  within it or on the other side; or the benchmark runs on several threads
  and one of its pairs does not count.

A difference between the harnesses is in every pair, whatever the position
and whatever the minute. That is what a `FAIL` asks for. A benchmark whose
pairs are apart and whose times are within the threshold over all of them has
passed, and the report lists it in a section of its own with the ratio of
every pair: it is one that the position of the code moves.

The case of the threads is its own because threads that contend for one object
settle into one of several states, and which one is not up to the harness:
`sync/mpmc/producer_consumer/threads:4` had repetitions of 281 ns and of 426 ns
in the same run. A run of such a benchmark that does hold still has caught one
of the states.

The mean, the standard deviation and the coefficient of variation of every run
are in the JSON report.

`compare.py --control` compares `ib-bench` with another build of itself, which
is how to see what two builds of one program differ by:

```sh
python tools/bench/compare.py --run --control \
    --ib-exe $R/ib-bench.exe --upstream-exe $R/ib-bench-pad16.exe \
    --filter 'core/slice/*' --cpus 2 --high-priority
```

Close what else is running. The script cannot see a browser.

### The thresholds

They are in `docs/bench-thresholds.json`, and depend on how long the workload
takes under upstream:

| Workload | Passes when |
| --- | --- |
| below 50 ns | the two medians are at most 2 ns apart, and `ib` at most 1.5 times upstream |
| 50 ns to 1 µs | the ratio `ib` / upstream is between 0.90 and 1.10 |
| from 1 µs | the ratio is between 0.95 and 1.05 |

Below 50 ns a ratio says little: a cycle more or less is ten percent of two
nanoseconds. Above, the same absolute difference is a smaller and smaller
share, and the band narrows. The rule is the same in both directions. A
harness that reports less than the original is as wrong as one that reports
more.

On top of that:

- **The empty benchmark.** An iteration of `bench/empty` may cost at most 2 ns
  more than under upstream.
- **The harness overhead.** For a workload of 200 ns or more, what the harness
  adds must be at most 5% of the measured time. The bands above are narrower
  than that from 50 ns on, so a benchmark that passes them is within it.
- **No allocation in the measured loop**, which is a test and not a
  measurement, see above.

A benchmark that is outside of its threshold is one of three things, and the
report says which:

- `FAIL`: a difference nobody has explained. It is a bug in `ib::bench` until
  shown otherwise.
- `UNSTABLE`: the measurement did not hold still, from one repetition to the
  next or from one position of the code to the next.
- `DIVERGENCE`: a difference with a reason, which is recorded in
  `docs/bench-thresholds.json` next to a pattern for the names it holds for,
  and in the list below. The report shows the benchmark and the reason. It is
  never left out.

`compare.py --strict` exits with 1 when there is a `FAIL`.

### Is the harness the bottleneck?

Four things say it is not.

1. The empty benchmark and its relatives in `bench/*`: an iteration of the
   loop costs what it costs under upstream, to within a fraction of a cycle.
2. The pairing: every workload has the same time under both harnesses, within
   the thresholds.
3. The sizes: every workload runs at four sizes. What a harness adds does not
   depend on the size, so it would show as an offset that stays the same while
   the time grows a thousandfold. The rates of a suite, items or bytes per
   second, would then fall towards the small sizes on one side and not on the
   other.
4. Where a workload is too short to measure, under 10 ns, the suite puts many
   of them into one iteration and reports a rate. The four sizes are that: one
   `push` is half a nanosecond, 65536 of them are 60 µs.

## The baseline

`bench/baseline/<platform>-<compiler>.json` has what `ib-bench` measured on one
machine in one session of `compare.py`: for every benchmark the time of an
iteration, the fastest and the slowest of its runs, and how much the
repetitions scattered. The time is the geometric mean of the medians of the
runs, which are the program at the four positions of its code. A run whose
repetitions scatter by more than 5% is left out, and a benchmark that has no
other run is not in the file.

`compare.py --baseline <file>` holds a new session against it and lists the
benchmarks that got slower: those whose fastest run now is more than 15%
slower than the slowest run of the baseline, with repetitions that scatter by
5% at most. The runs of one session are apart by what the position of the
code does and by what the machine does, and neither is the library getting
slower. `--write-baseline <file>` stores a new one.

This is advisory. A baseline is the run of one machine on one day, and says
nothing about another machine. It does not fail anything unless `--strict` is
given, and CI does not run it.

## Divergences from upstream

`ib::bench` keeps the behaviour of Google Benchmark v1.10.0 except where this
list says otherwise.

**Names and registration**

- Two benchmarks that are registered under one name are told apart: the second
  is `name#1`, the third `name#2`. Upstream reports both under the same name.
- `BENCHMARK_TEMPLATE_F` registers the benchmark it defines. In upstream
  v1.10.0 it only defines it, unlike its siblings for one and two template
  arguments.
- The registration macros add to `IB_BENCH_REGISTRY`, which a file can define
  as a registry of its own. The default is the registry of the process.
- A fixture is a plain struct with `set_up` and `tear_down`, not a class with
  virtual functions. A set-up or tear-down callback of a benchmark is a
  function pointer, so of the things upstream takes there, a lambda without
  captures is what works.
- The names of the API are `ib`'s: `keep_running`, `set_items_processed`,
  `do_not_optimize`, `.arg(8).unit(TimeUnit::Nanosecond)` and so on, and
  the options are chained with a dot on a reference, not with an arrow on a
  pointer.

**The command line**

- The filter is a substring or a glob, not a regular expression. `ib` has no
  regular expression engine.
- Flags are read from the command line only, not from `BENCHMARK_*`
  environment variables.
- Not there: `--benchmark_dry_run`, `--benchmark_enable_random_interleaving`,
  `--benchmark_perf_counters`, `--v`, and with them random interleaving, perf
  counters, the memory manager and the profiler manager.
- One flag more: `--benchmark_stack_offset`. Both harnesses keep their state
  at a multiple of 64 bytes, and with it the frame that calls the benchmark
  function. Upstream has no way to move what comes below.
- A flag that is not known, or a value that is not valid, ends the program
  with 1 after the reason and the usage. Upstream exits with 0 for some of
  them.
- Colors are off unless `--benchmark_color` asks for them, and they are ANSI
  escape sequences on every system. Upstream colors by default where it can,
  and uses the console API on Windows.
- A program that uses upstream's `BENCHMARK_MAIN` starts itself again with the
  randomization of its address space switched off, where the system lets it.
  `ib-bench` does not.

**Reports**

- The aggregates of a repeated benchmark have a `_min` and a `_max` after
  upstream's four. A statistic that a benchmark adds comes after those.
- The context has the name of the CPU: a line `CPU: <name>` on the console and
  a key `cpu_name` in JSON.
- Nothing in the context is estimated. Where the system does not say how fast
  the CPU is, upstream measures it; `ib::bench` reports it as unknown.
- A counter that is not in the first row of a CSV report has no column.
  Upstream drops it silently in a release build and aborts in a debug build;
  `ib::bench` drops it and says so once per counter.
- A benchmark that never ran its loop and did not skip is an error in both.
  The message names `State::skip` and `State::skip_with_error`.
- A run that selects nothing says so with the filter as it was given.
  Upstream prints the regular expression it made of it.

**Measuring**

- The complexity fit has two curves more, O(2^N) and O(N!). The automatic fit
  tries them last, and not at all where they are infinite.
- The counters of a state are kept in a vector sorted by name, not in a
  `std::map`. Looking one up by name costs something else than in upstream:
  half as much when it is the only counter, twice as much when it is the last
  of eight. The names are compared one after the other.

Everything else is meant to be the same, and where it is not, that is a bug.

## What the benchmarks found

Writing and running the suites turned up things in `ib` itself. The ones that
were bugs are fixed, each in a commit of its own.

- **`ib::serde::json` could not read a nested document.** The reader of an
  array or an object left its closing bracket unread, and the array or object
  around it took that bracket for its own end. `[[1,2],[3]]` read as one row,
  with no error. The benchmark gave it away by reading 256 KB as fast as 64
  bytes. Fixed.
- **`ib::serde::json` could not read a `String`** out of a document: the code
  for it did not compile, and no test instantiated it. Fixed.
- **`fmt` printed a wrong exponent** for values below 0.1 in the `{e}`
  format, and **copying a `Dyn`** that was not const wrapped the copy instead
  of copying it. Both fixed while the reporters were written.
- **`sync::RingBuf::push` can turn a value away while the ring is almost
  empty.** A thread that is descheduled halfway through a `pop` keeps its
  cell, and the other threads, a lap later, find that cell occupied. This is
  how the algorithm works. Code that takes a put into a large, nearly empty
  ring for certain is wrong, and a benchmark that did so hung.
- **`Box` and `Arc` allocate with `new`**, not with `alloc::System`. The hook
  of the system allocator does not see them.
- **A record that the level of a logger filters out is not free.** It costs
  about 6 ns, because the arguments are packed up before the level is looked
  at.
- **A `BufWriter` in front of a vector is slower than the vector**, by a
  factor of five for writes of eight bytes: every write goes through a
  virtual call and the bookkeeping of the buffer. The buffer pays for itself
  in front of something that costs a call into the system, not in front of
  memory.
- **Searching a text is slow**: `Str::find` runs at about 0.7 GB/s for a word
  and 1 GB/s for a single character, an order of magnitude below a search
  that looks at several bytes at a time.

These are numbers of one machine. `docs/PLAN_bench.md`, Appendix C.4, says
which toolchains built and ran any of this: Windows x64 and x86 and Linux
x86_64, with clang. The other platforms are built and tested by CI, which does
not build `ib-bench`.
