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
i5-12500H under Windows 11, in cycles of its CPU and in the time that is at
4.5 GHz, the most it does:

| | cycles | |
| --- | ---: | ---: |
| an iteration of the measured loop | 1 | 0.22 ns |
| a counter counted through its reference | 8 | 1.8 ns |
| a counter set by name: the only one | 23 | 5 ns |
| a counter set by name: the last of eight | 55 | 12 ns |
| a pause and a resume, left in the measured time | 540 | 120 ns |
| the start and the end of a run: four clock reads, outside of the measurement | 1030 | 230 ns |

A pause costs that much because the timer is two clocks, and they are read
while it stops and while it starts again: the read of the CPU clock that
starts the timer falls behind the read of the wall clock, and is measured by
it. Upstream reads its clocks in the same order and leaves the same in. The
numbers are those of `ib-bench --benchmark_filter='bench/*'`, the suite in
which the harness measures itself, and a cycle is what its `bench/empty`
reports: one iteration of an empty loop takes one.

The cycle is the unit to take along. The processor of that machine runs at
4.5 GHz at its best, and at 2.4 to 3.1 GHz when it leaves its turbo off. It
did that from the afternoon of the day on which the final report was made: on
mains power, with nothing else running, and with no limit that Windows knew
of. The report is of the lower speed and says so in its head. Where this
document holds one time against another, they are in cycles, or it says which
of the two speeds they are of.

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
    --stack-offsets 0,16,32,48 --confirm 8 \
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
- **And at four positions of the stack.** A round also gives both programs
  the next of four values for `--benchmark_stack_offset`, which is the other
  part that needs explaining.
- **Eight rounds more for a failure.** With `--confirm 8`, the benchmarks that
  fail over the four rounds are run in eight more, through the four positions
  twice again, and are judged over all twelve. Why four are not enough for a
  failure is under the verdict.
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
1.8 ns at one time of the afternoon and 3.1 ns an hour later, because its
processor had stopped using its turbo. An earlier version of the script let
one program run all of its benchmarks before the other started. Ten minutes
lay between the two times of a pair then, and when the machine changed its
speed in one of them, half of the benchmarks of that round came out 1.5 times
slower in one program.

**The position of the code.** How long a loop takes depends on where the
linker put it. `ib-bench-pad16`, `ib-bench-pad32` and `ib-bench-pad48` are
`ib-bench` with that many bytes in front of its code and nothing else changed:
the same object files, the same library, the same harness.
`tools/bench/pad.cpp` is those bytes, and `tools/bench/compare` builds
`ib-bench-upstream` the same four times. What an iteration takes in each, in
cycles:

| | `ib-bench` | `-pad16` | `-pad32` | `-pad48` |
| --- | ---: | ---: | ---: | ---: |
| `core/slice/fold/64` | 97 | 128 | 90 | 67 |
| `collections/queue/iterate/16` | 47 | 31 | 32 | 39 |
| `fs/path/push/16` | 2580 | 2130 | 2170 | 2320 |

| | `ib-bench-upstream` | `-pad16` | `-pad32` | `-pad48` |
| --- | ---: | ---: | ---: | ---: |
| `core/slice/fold/64` | 91 | 68 | 95 | 124 |
| `collections/queue/iterate/16` | 48 | 33 | 33 | 37 |
| `fs/path/push/16` | 2220 | 2220 | 2520 | 2150 |

The loop of the first benchmark is the same instructions in both programs.
It takes one of four times, and sixteen bytes decide which. Both programs go
through the same four, two steps apart. A comparison of one build of each
compares two positions: the builds of the second column have this benchmark
1.9 times slower under `ib::bench`, and the ones of the fourth 1.9 times
faster.

A number of these tables is the time of the benchmark over the time of
`bench/empty`, which the same program measured right before and right after,
and the least of three such runs. That takes out the speed of the processor,
and what else ran on the core for a moment.

A processor keeps what it knows about code by address, the decoded
instructions and the history of the branches among it, and that is as far as
this document goes into the why. Functions are aligned to 16 bytes and a cache
line has 64, so the four builds are the four places that a function can have
in a cache line.

**The position of the stack.** What a benchmark function works with is in its
frame, and where the frame begins is not up to the benchmark. Upstream keeps
its `State` at a multiple of 64 bytes, a cache line, and `ib::bench` does the
same after it. The function of the harness that holds the state and calls the
benchmark therefore has its frame at a multiple of 64 bytes too, whatever is
above it on the stack. In every run of a program a benchmark function is
called at the same place relative to the cache lines: one of four, since
frames are 16 bytes apart. `--benchmark_stack_offset=<bytes>` takes a block of
that many bytes off the stack between the two frames, and so moves it. What
an iteration takes with the frame that much further down, in cycles:

| `--benchmark_stack_offset` | 0 | 16 | 32 | 48 |
| --- | ---: | ---: | ---: | ---: |
| `core/fmt/hex/8` in `ib-bench` | 824 | 853 | 826 | 942 |
| `core/fmt/hex/8` in `ib-bench-upstream` | 945 | 846 | 842 | 848 |
| `alloc/string/find_char/4096` in `ib-bench` | 16 080 | 16 320 | 16 090 | 14 690 |
| `alloc/string/find_char/4096` in `ib-bench-upstream` | 16 280 | 16 200 | 16 370 | 16 320 |

An offset of 64 is an offset of 0 again. The loops are the same instructions
in both programs, they call the same functions of the library, and moving the
code does nothing to these times. Each program reports the time of the place
where its harness happens to leave the stack. Four builds of each had
`core/fmt/hex` at 1.09 to 1.12 times upstream and `find_char` at 0.89, in
every pair of runs and at every position of the code: what a difference
between two harnesses looks like, and it was none.

The search shows where the time goes. Its loop calls `CharSearcher::next` for
every byte, and a call writes five words: the address it returns to, the
position of the search, and the three words of the step it hands back. The
searcher and the step are locals of the benchmark function. The loop takes
3.6 cycles for a byte at the one place and 4.0 at the others, which is one
store a cycle. This fits a core that writes two stores to its cache in one
cycle when they go to the same line: in a test program that put the two
objects at 46 places against each other, which is not in this repository, the
loop took 3.6 cycles wherever the stores of a call pair up within a cache line
and 4.0 everywhere else. Where the two objects lie is the place of the frame,
and the layout the compiler gave the frame, which is not the same in the two
builds: the step is 24 bytes below the searcher in one and 40 in the other,
because what a harness has inline is compiled into the benchmark function with
it.

`ib-bench-upstream` takes the same flag, see `tools/bench/compare/README.md`,
and `compare.py --stack-offsets 0,16,32,48` gives both programs the next of
the four in every round. A time that `ib-bench` reports for a loop that writes
to its frame is the time at one of the four places. The flag shows the others.

**The time of a program** for a benchmark is the geometric mean of its medians
over the pairs that count, and **the ratio** of the two times is what the
thresholds are held against. It is the geometric mean of the ratios of the
pairs. What a position does to one program in one pair, it does to the other
program in another, and over the four it cancels: the four pairs of
`core/slice/fold/64` have ratios of 1.07, 1.86, 0.93 and 0.55 in the final
report, and the ratio over them is 1.01.

For the stack it cancels as far as the compiler gave the benchmark function
the same frame in both builds. Where it did not, a few percent remain:
`find_char` above is fast at one place in `ib-bench` and at none in
`ib-bench-upstream`, and over the four places it is at 0.97 of upstream. That
is a difference between two compilations of one function, and still none
between the harnesses.

**The verdict.**

- `PASS`: the two times are within the threshold.
- `FAIL`: they are outside of it, and so is every pair that counts, all of
  them on the same side. A `DIVERGENCE` is the same with a recorded reason,
  see below.
- `UNSTABLE`: there is nothing to compare. No pair counts; or the times are
  outside of the threshold and the pairs do not agree on it, some being
  within it or on the other side; or the benchmark runs on several threads
  and one of its pairs does not count.

A difference between the harnesses is in every pair, whatever the positions
and whatever the minute. That is what a `FAIL` asks for. A benchmark whose
pairs are apart and whose times are within the threshold over all of them has
passed, and the report lists it in a section of its own with the ratio of
every pair: it is one that the position of the code or of the stack moves.

The condition is necessary and not enough. Before the stack was moved, nine
benchmarks were a `FAIL` by it, with ratios that agreed to a percent over four
builds, and every one of them was the stack. A `FAIL` is a reason to look, and
what to look at first is whether the two programs do the same thing somewhere
else in memory.

Four pairs are also few for it. A pair in which a run scatters does not count,
so a failure can rest on a single pair, and a program is not the same from one
run to the next: the system puts its heap and its stack somewhere else every
time. `io/buf_reader/read_line/256` takes one of two times that are a tenth
apart, in either program and at one position of code and stack, and which of
the two changes from run to run and between the repetitions of one run. In the
final session it failed over its four pairs, of which one counted, and
`serde/json/serialize_rows/262144` failed with three. `--confirm 8` runs such
a benchmark in eight pairs more. Over its twelve, the first is at 0.99 of
upstream and passes. The second is at 0.93, with three of the nine pairs that
count within the threshold: `UNSTABLE`, and [the results](#the-results) have
the reason. A difference between the harnesses is in the new pairs as well:
with its reason taken out of the thresholds, `bench/state_counter/set/1` fails
over four pairs and over twelve.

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

### The results

`docs/BENCHMARK_REPORT.md` is the report of the final session: every benchmark
of both programs, by the protocol above. Its head says how it was made. The
processor ran at the lower of its two speeds, 2.7 to 2.8 GHz, and the times
of this section are of that speed.

| Verdict | Benchmarks |
| --- | ---: |
| `PASS` | 334 |
| `FAIL` | 0 |
| `DIVERGENCE` | 2 |
| `UNSTABLE` | 29 |
| all | 365 |

Of the 347 benchmarks that have a ratio, the median of `ib-bench` over
`ib-bench-upstream` is 1.000 and the geometric mean 0.994. Half of them lie
between 0.991 and 1.008; 255 are within 2% of one and 313 within 5%.
`ib-bench` is the slower one in 175 and the faster one in 172. An iteration of
`bench/empty` takes the same time in both, to a thousandth of a nanosecond.

| Module | Benchmarks | `PASS` | `DIVERGENCE` | `UNSTABLE` | Median ratio |
| --- | ---: | ---: | ---: | ---: | ---: |
| `alloc` | 80 | 77 | | 3 | 0.999 |
| `app` | 4 | 4 | | | 1.009 |
| `bench` | 17 | 15 | 2 | | 0.999 |
| `collections` | 52 | 50 | | 2 | 1.003 |
| `core` | 88 | 85 | | 3 | 0.999 |
| `fs` | 27 | 26 | | 1 | 1.006 |
| `io` | 21 | 19 | | 2 | 1.005 |
| `log` | 4 | 4 | | | 1.009 |
| `serde` | 30 | 26 | | 4 | 0.998 |
| `sync` | 25 | 19 | | 6 | 1.002 |
| `thread` | 10 | 2 | | 8 | 0.993 |
| `time` | 7 | 7 | | | 1.004 |

81 of the 334 have a pair that is outside of the threshold by itself: the
positions, which cancel over the four. The two divergences are the counter
that is set by name, see [the list](#divergences-from-upstream).

Two benchmarks failed over their four pairs and were run in eight more, as
`--confirm 8` does. One passed and one is unstable, see the verdict above.

The session before this one, with one position of the stack, had 324 `PASS`,
9 `FAIL`, 2 `DIVERGENCE` and 30 `UNSTABLE`. All nine were the place of a
frame: `core/fmt/hex` at its four sizes, `core/str/split` and
`alloc/string/find_char` at two each, and `io/buf_reader/read/8`. They pass
now, at 0.97 to 1.02 of upstream.

**The 29 that are unstable**, by what makes them so:

| | Benchmarks |
| --- | --- |
| Starting a thread does not take a steady time | `thread/spawn_join/*` and `thread/scope/*`, 8 |
| Four threads on one object | `sync/arc/deref`, `sync/atomic/load`, `sync/mpmc/producer_consumer`, `sync/mutex/lock`, `sync/mutex/try_lock` and `sync/ringbuf/push_pop` at `threads:4`, 6 |
| The loop allocates 64 KB or more, and the heap of the system decides what that costs | `alloc/string/from/65536`, `alloc/vec/push/65536`, `collections/queue/push/65536`, `collections/hash_map/remove_insert/4096`, `fs/file/read/1048576`, and `serde/json/serialize_floats`, `_strings`, `_rows` and `_dict` at `262144`, 9 |
| One run of a program is apart from its other runs | `alloc/vec/remove_front/16`, `core/slice/index/1024`, `core/slice/fold/65536`, `core/slice/copy/1024`, `io/vec/write/64`, `io/null/print_lines/4096`, 6 |

*Threads.* In this session, starting one thread and joining it took between
40 µs and 1.7 ms, in both programs alike. When `thread/*` was run again by
itself afterwards, it took 65 to 90 µs, with single repetitions of twice that.
In the session before, with the processor at 4.5 GHz, the same eight
benchmarks held still: 36 µs for a thread, and 0.97 to 0.99 of upstream. What
four threads do to one object is under the verdict above.

*The heap.* A block of 64 KB or more that a loop allocates, frees and
allocates again is the same memory every time, or it is not: the heap of
Windows can give the pages of a free block back to the system, and then the
first write to each of them is a page fault. Which it does depends on the
state the heap is in, and so on everything the process has allocated before,
the harness included. The page faults of an iteration, counted for the whole
process over runs of a fixed number of iterations, and what the iteration
took, at the lower speed of the processor:

| | `ib-bench` | `ib-bench-upstream` |
| --- | --- | --- |
| `alloc/string/from/65536` | none: 2.6 to 4.6 µs. Or 15: 35 µs | none: 2.2 µs. Or 14: 33 µs |
| `serde/json/serialize_strings/262144` | none: 1.12 ms | none: 1.13 ms. Or 68: 1.24 ms |
| `serde/json/serialize_rows/262144` | none: 1.29 ms | 48: 1.40 to 1.59 ms |
| `alloc/vec/push/65536` | 57: 0.18 to 0.20 ms | none: 0.10 to 0.11 ms |
| `fs/file/read/1048576` | 865: 1.41 to 1.43 ms | 773: 1.24 to 1.33 ms |

In the first row either program does both within three runs, and in the second
`ib-bench-upstream` does. `ib-bench` is the faster one in the third row and
the slower one in the fourth, and in the session the two programs were within
7% of each other in both: there, a benchmark function is called several times
before its time counts, and the heap is in another state again. None of this
is in the measured loop of either harness. It is two programs with two heaps.
A count is the page faults that the system reports for a process that ran with
`--benchmark_min_time=2001x`, less those of one that ran with `1x`, over 2000;
for the three benchmarks that take a millisecond it is `201x` and 200.

*A run apart.* `core/slice/copy/1024` took 4.6 times as long in one run of
`ib-bench` as in its other three, with repetitions that held still, and the
same build at the same stack offset copied its kilobyte in 92 ns in one later
run and in 194 ns in the next. Where the system puts the stack and the heap of
a process is new in every run, and so is how the two buffers of a copy lie
against each other. `core/slice/index/1024` is the position of the code, and
the pair that cancels it did not count, because a run in it scattered by
5.1%.

### Is the harness the bottleneck?

Six things say it is not.

1. The empty benchmark and its relatives in `bench/*`: an iteration of the
   loop costs what it costs under upstream, to within a fraction of a cycle.
2. The pairing: a workload has the same time under both harnesses. No
   benchmark fails, the median ratio of the 347 that can be compared is 1.000,
   and half of them are within a percent of it, see
   [the results](#the-results).
3. The sizes: every workload runs at four sizes. What a harness adds does not
   depend on the size, so it would show as an offset that stays the same while
   the time grows a thousandfold. The rates of a suite, items or bytes per
   second, would then fall towards the small sizes on one side and not on the
   other.
4. Where a workload is too short to measure, under 10 ns, the suite puts many
   of them into one iteration and reports a rate. The four sizes are that: one
   `push` is three cycles, and 65536 of them are a time that a clock can tell
   from another.
5. The code. Where one build of each program had a benchmark apart, the
   measured loop was read in both: `sync/atomic/load`, `core/slice/fold`,
   `collections/queue/iterate`, `core/str/split`, `core/fmt/hex` and
   `alloc/string/find_char`. It is the same instructions in the same order,
   with other registers and other places in the frame. What a harness has in
   the loop is a counter that is decremented and a jump.
6. One program with both harnesses in it. The two builds of the suites link
   into one executable, with one copy of the library at one address, and
   either harness can run its build of a benchmark there. The differences
   between the two programs stayed as they were, so they were not the
   programs. They went with the frame of the benchmark function, see
   [the protocol](#the-protocol).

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

`bench/baseline/windows-x64-clang.json` is the final session, and with it the
processor at the lower of its two speeds: `bench/empty` is in the file at
0.37 ns. Read that entry first. A session in which it is at 0.22 ns has every
time at six tenths of the baseline, and a benchmark that got one and a half
times slower would still not be listed.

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
  `std::map`, and a name is found in it by halving. Setting a counter by name
  costs less than in upstream, which makes a `std::string` of the name before
  it looks: half as much for the only counter of a state, 23 cycles against
  43, and seven tenths for the last of eight, 55 cycles against 78. The
  comparison reports `bench/state_counter/set/*` as a `DIVERGENCE` for it.
- Under GCC, `do_not_optimize` names a value that it may change with one
  operand constraint: a register for an integer, an enumeration or a pointer,
  memory for everything else. Upstream gives GCC both for a small value,
  `"+m,r"`, and GCC then loses a value that it knows: after
  `int x = 123; DoNotOptimize(x);`, reading `x` through a reference finds what
  was on the stack. A floating point number or a small struct goes through
  memory here, a store and a load that upstream does not always have. Under
  clang the operands are upstream's.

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
- **A 64-bit `Atomic` was not aligned to its size** on 32-bit x86 outside of
  Windows, where the ABI aligns a 64-bit integer to 4 bytes. clang warns of
  an atomic operation on such a value, which fails this build, and nothing in
  the library had one until the tests of the harness counted in 64 bits.
  Fixed.
- **A boxed function that takes a reference did not compile under the MSVC
  of CI.** `Box<R(T...)>` made the function that calls the boxed object as a
  lambda, and the MSVC of Visual Studio 2026 18.12 gets the parameters of
  that lambda wrong for `Box<void(State&)>`, which the harness is the first
  to ask for. They are plain functions now.
- **A record that the level of a logger filters out is not free.** It costs
  about 27 cycles, 6 ns at 4.5 GHz, because the arguments are packed up
  before the level is looked at.
- **A `BufWriter` in front of a vector is slower than the vector**, by a
  factor of five for writes of eight bytes: every write goes through a
  virtual call and the bookkeeping of the buffer. The buffer pays for itself
  in front of something that costs a call into the system, not in front of
  memory.
- **Searching a text is slow**: `Str::find` takes about 6 cycles a byte for a
  word and 4 for a single character, 0.7 GB/s and 1.1 GB/s at 4.5 GHz, an
  order of magnitude below a search that looks at several bytes at a time.
  For a character, every byte is a call of `CharSearcher::next` that writes
  five words to memory, and what the loop waits for is those stores, see
  [the protocol](#the-protocol).
- **A loop that allocates 64 KB or more measures the heap of the system**, in
  the state the process has left it in. Building a `String` of 64 KB takes
  2.2 µs when the heap hands the same pages out again and 33 µs when it has
  given them back in between, at 2.7 GHz, and one program does either from
  one run to the next. The largest size of the suites that allocate in their
  loop is where the reports scatter, see [the results](#the-results). A
  benchmark of the container alone would keep its buffer.
- **What starting a thread takes is not a constant of the machine**: 36 µs
  with the processor at 4.5 GHz, and anything from 40 µs to 1.7 ms, from one
  repetition to the next, on the evening it ran without its turbo.
- **An `assert_` with a message makes the frame of its function larger.** A
  panic puts its message together on the stack of the function the assertion
  is written in, in an object of 568 bytes. `State::range` had such an
  assertion, and it is inlined into every benchmark that asks for an
  argument: 64 of the 132 benchmark functions had a frame 350 to 440 bytes
  larger than the same function under upstream. In the harness the failure is
  a function of its own now. In the library the same holds for every small
  function that asserts with a message and is inlined into a loop. It costs
  stack, and no time that could be measured here.
- **Where a loop is, and where its frame is, are worth more than most of the
  above.** The same code runs up to 1.9 times slower or faster when it is
  moved by 16 bytes, and a loop that writes to its frame a tenth when the
  frame is, see [the protocol](#the-protocol). A difference of that size
  between two builds of `ib` is not yet a difference between the two versions
  of its source.

These are numbers of one machine. `docs/PLAN_bench.md`, Appendix C.4, says
which toolchains built and ran any of this: Windows x64 and x86 and Linux
x86_64, with clang. The other platforms are built and tested by CI, which does
not build `ib-bench`.

## TOML

`xmake build ibx-bench` builds the suites of `ibx`: `src/ibx/toml/toml_bench.cpp`
and `src/ibx/toml_edit/toml_edit_bench.cpp`. The documents are a manifest, tables of
data, comments, and escaped strings, of about 64 bytes, 4 KB and 256 KB. The
counter `allocs` is how many buffers the containers allocate in one call.

### The comparison with other libraries

[`tools/bench/toml`](../tools/bench/toml/README.md) runs the same operations with
Rust's `toml` 1.2.3 and `toml_edit` 0.25.22, toml11 4.4.0 and toml++ 3.4.0. The
operations are:

| Operation | What is timed |
| --- | --- |
| `parse` | text to a table, and freeing it |
| `serialize` | a table to text |
| `de`, `ser` | text to structs, and back. The C++ libraries go through their table |
| `access` | one integer, four keys deep |
| `edit_parse`, `edit_format` | a document that keeps its format: reading and writing |
| `edit_key` | setting one value, and writing the document |

Measured on 2026-12-28 on a Core i7-12700H with Windows 11 (10.0.22631), with
clang 23.1.5 at `-O3`, and rustc 1.101.0 (`x86_64-pc-windows-gnu`) at
`opt-level = 3`. No side has link-time optimization. A cell is the median of
three runs, and half of their spread. The files `cargo-*` are the manifests of
upstream's own benchmarks.

| Operation | ib | rust | toml11 | tomlplusplus |
| --- | --- | --- | --- | --- |
| parse config-64 | 2.2 us (±2%) | 1.3 us (±1%) | 61.2 us (±2%) | 1.7 us (±2%) |
| parse cargo-cargo | 81.6 us (±3%) | 49.5 us (±3%) | 1.77 ms (±1%) | 69.1 us (±1%) |
| parse cargo-tokio | 569.0 us (±4%) | 385.6 us (±4%) | 11.56 ms (±3%) | 454.1 us (±1%) |
| parse cargo-web-sys | 1.62 ms (±1%) | 1.38 ms (±2%) | 30.65 ms (±1%) | 1.66 ms (±3%) |
| parse config-4k | 180.4 us (±1%) | 124.3 us (±3%) | 3.87 ms (±1%) | 146.3 us (±3%) |
| parse config-256k | 11.72 ms (±2%) | 7.99 ms (±1%) | 239.50 ms (±0%) | 8.78 ms (±1%) |
| parse data-256k | 12.22 ms (±2%) | 7.89 ms (±0%) | 475.01 ms (±0%) | 11.50 ms (±1%) |
| parse comments-256k | 2.31 ms (±2%) | 1.69 ms (±3%) | 83.57 ms (±0%) | 3.57 ms (±3%) |
| parse escapes-256k | 6.03 ms (±3%) | 4.81 ms (±2%) | 127.57 ms (±4%) | 4.96 ms (±1%) |
| serialize config-256k | 3.33 ms (±1%) | 5.37 ms (±1%) | 26.72 ms (±2%) | 3.47 ms (±2%) |
| serialize data-256k | 2.58 ms (±1%) | 2.60 ms (±2%) | 27.61 ms (±1%) | 7.46 ms (±2%) |
| de data-256k | 10.35 ms (±2%) | 6.79 ms (±0%) | 476.21 ms (±10%) | 12.71 ms (±1%) |
| ser data-256k | 2.33 ms (±0%) | 2.48 ms (±3%) | 43.88 ms (±2%) | 10.58 ms (±2%) |
| access config-4k | 104.3 ns (±2%) | 43.0 ns (±1%) | 32.4 ns (±1%) | 92.4 ns (±1%) |
| edit_parse cargo-cargo | 126.1 us (±1%) | 85.8 us (±0%) |  |  |
| edit_parse cargo-web-sys | 2.41 ms (±0%) | 1.50 ms (±3%) |  |  |
| edit_parse config-4k | 249.9 us (±3%) | 188.7 us (±3%) |  |  |
| edit_parse config-256k | 16.73 ms (±1%) | 11.84 ms (±1%) |  |  |
| edit_format config-256k | 1.72 ms (±1%) | 2.06 ms (±6%) |  |  |
| edit_key config-4k | 28.1 us (±4%) | 31.2 us (±1%) |  |  |
| edit_key config-256k | 1.76 ms (±2%) | 2.12 ms (±1%) |  |  |

- Parsing takes 1.2 to 1.7 times as long as in Rust, and between 0.65 and 1.3
  times as long as in toml++. Most of it is building the trees: the
  lexer and the parser are about an eighth of the time for `config-256k`.
- Writing takes as long as in Rust or less, and less than in the C++ libraries.
- `access` is more than twice as slow as in Rust.
- toml11 is far behind in everything but `access`. It was built as a single
  header with the flags of the others, and nothing was tuned for it.

The numbers are from one machine and one day. With Linux, another allocator or
another compiler they will differ.

## JSON5

[`tools/bench/json5`](../tools/bench/json5/README.md) runs the same operations with
`ib::json5` and Rust's `json5` 1.3.9, and with `serde_json` 1.0.158 where the
document is JSON:

| Operation | What is timed |
| --- | --- |
| `parse` | text to any value, with the keys in their order, and freeing it |
| `skip` | checking the syntax of the text |
| `serialize` | any value to text |
| `de`, `ser` | text to structs, and back |

`config` has comments, keys without quotes and hexadecimal numbers, `data` is JSON,
and `chromium` is the document of 180 KB in the tests of the crate.

Measured on 2026-12-31 on the machine and with the compilers of the TOML table
above. A cell is the median of three runs, and half of their spread.

| Operation | ib | json5 | serde_json |
| --- | --- | --- | --- |
| parse config-64 | 1.8 us (±1%) | 989.3 ns (±1%) |  |
| parse config-4k | 105.5 us (±1%) | 60.7 us (±0%) |  |
| parse config-256k | 7.06 ms (±2%) | 3.93 ms (±1%) |  |
| parse chromium | 2.22 ms (±2%) | 1.27 ms (±2%) |  |
| parse data-4k | 134.8 us (±2%) | 62.9 us (±1%) | 39.1 us (±2%) |
| parse data-256k | 9.25 ms (±0%) | 3.93 ms (±2%) | 2.46 ms (±2%) |
| parse comments-256k | 1.36 ms (±0%) | 756.2 us (±0%) |  |
| parse escapes-256k | 3.94 ms (±0%) | 7.98 ms (±4%) | 1.18 ms (±3%) |
| skip config-256k | 1.52 ms (±0%) | 1.84 ms (±1%) |  |
| skip data-256k | 1.54 ms (±2%) | 1.70 ms (±2%) | 268.5 us (±5%) |
| serialize config-256k | 1.52 ms (±1%) | 2.81 ms (±2%) |  |
| serialize chromium | 564.2 us (±1%) | 1.03 ms (±1%) |  |
| serialize data-256k | 1.94 ms (±5%) | 3.45 ms (±0%) | 938.4 us (±0%) |
| serialize escapes-256k | 1.25 ms (±8%) | 2.45 ms (±2%) | 284.3 us (±10%) |
| de data-256k | 3.09 ms (±2%) | 2.44 ms (±0%) | 1.27 ms (±4%) |
| ser data-256k | 1.76 ms (±1%) | 3.55 ms (±1%) | 854.8 us (±7%) |

- Writing takes about half as long as with the crate.
- The parser itself is a little faster than the crate's, as `skip` shows, but
  `parse` takes 1.8 to 2.4 times as long. `skip` is a fifth of it: the rest is
  building `serde::Content`, which is large and has a place for every kind of
  value, and freeing it.
- Structs take 1.3 times as long to read as with the crate.
