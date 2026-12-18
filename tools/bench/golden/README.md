# Golden reports

The golden tests compare the reports of `ib::bench` with what upstream Google
Benchmark writes for the same results, byte for byte. The expected texts are in
`src/ib/bench/golden/*_golden.inc`. They are generated, not written by hand:

1. `oracle.cc` hands results to upstream's `ConsoleReporter`, `JSONReporter`
   and `CSVReporter`.
2. `gen_golden.py` turns what the oracle prints into the string constants of
   the `.inc` files.

The results come from two places.

**The scenario** is a set of results built by hand, once in `oracle.cc` for
upstream and once in `src/ib/bench/reporter_golden_test.cpp` for the port. It
has a row for every branch of the report formats. Its expected texts are in
`reporter_golden.inc`.

**A suite** is one of upstream's output test programs, ported: its benchmarks
run through the runner of `ib::bench` on a clock that only they move, see
`golden::Suite` in `src/ib/bench/golden/suite.hpp`. The suite writes the runs
of every instance to a file, the oracle reads it, and from there on the results
go the way they go in upstream: its `ComputeStats` makes the aggregates of the
repetitions, its `ComputeBigO` the complexity fit of a family, and its
reporters print them. So a suite checks more than the reporters: the
statistics, the complexity fit and the width of the name column of the port are
compared with upstream's as well. The expected texts of the suite `<name>` are
in `<name>_golden.inc`.

What a suite does not check is the results themselves, which are the port's:
the names of the instances, their iteration counts, times and counters. The
tests assert those next to the comparison, the way upstream's tests do.

A suite also keeps the JSON report that a file named with `--benchmark_out`
would get, for the tests of benchmarks that want other reports in the file than
on the display. There are no expected texts for it: those tests count names in
it, as upstream's do.

## Making the expected texts again

Needed: Google Benchmark at the commit that `docs/THIRD_PARTY.md` pins, built
as a static library in release mode, and a C++17 compiler. Run the oracle on
Linux or macOS: on Windows upstream colors the console through the console API
and writes no escape sequences, so the colored reports come out without colors.

```sh
git clone https://github.com/google/benchmark.git
git -C benchmark checkout a6b4a9f00b36c19af9997d68a1cf6e0b5b3d032c
cmake -S benchmark -B benchmark/build -DCMAKE_BUILD_TYPE=Release \
    -DBENCHMARK_ENABLE_TESTING=OFF
cmake --build benchmark/build --target benchmark

c++ -std=c++17 -DNDEBUG -Ibenchmark/include -Ibenchmark/src \
    tools/bench/golden/oracle.cc benchmark/build/src/libbenchmark.a \
    -lpthread -o oracle
```

`-Ibenchmark/src` is for `statistics.h` and `complexity.h`, the two internal
headers the oracle needs.

Then let the suites write out their results, and generate:

```sh
mkdir runs
IB_BENCH_GOLDEN_DUMP=runs xmake run ib-test
./oracle runs > oracle.txt
python3 tools/bench/golden/gen_golden.py oracle.txt src/ib/bench/golden
xmake && xmake run ib-test
```

With `IB_BENCH_GOLDEN_DUMP` set, a suite writes `<name>.runs` to that directory
and does not compare its reports, which are about to change. Every other test
runs as usual. The two steps can be on different machines: the `.runs` files
are text and say nothing about where they were made.

## Adding a suite

Write the test with `golden::Suite{"<name>"}` and include
`ib/bench/golden/<name>_golden.inc`. The file does not exist yet, and the test
has to build before it can write out its results, so start with empty texts:

```cpp
static constexpr Str GOLDEN_<NAME>_CONSOLE[] = {""};
static constexpr Str GOLDEN_<NAME>_JSON[] = {""};
static constexpr Str GOLDEN_<NAME>_CSV[] = {""};
```

Then make the expected texts again. The generator overwrites the file.

A curve that a benchmark passes to `complexity` has to exist on both sides:
give it a name with `golden::Suite::name_curve`, and add a curve of that name
to `NamedCurve` in `oracle.cc`. The same goes for a statistic that a benchmark
adds, in `StatisticOf`. The two that upstream's `reporter_output_test` adds
have the same empty name there; the oracle tells them apart by their unit.

## When to make them again

- After a change to the scenario. The results in `oracle.cc` and in
  `reporter_golden_test.cpp` are the same results written twice: change both.
- After a change to the benchmarks of a suite.
- After the pin moves to another upstream release.

A golden test that fails for another reason has found a difference to
upstream. Fix the port, not the expected text.

## Numbers that hold on every machine

JSON prints seventeen significant digits, so the last bit of every number is
part of the expected text. Two machines agree on that bit only while the
arithmetic behind the number is exact. Where it rounds, a compiler that fuses
a multiplication and an addition into one instruction (FMA: every arm64
compiler may, GCC does wherever the CPU can) gets another last digit than one
that does not. The standard deviation shows it worst: upstream computes it as
the difference of two nearly equal numbers, and with three repetitions of
0.118, 0.121 and 0.127 seconds the fused and the unfused result already differ
in the fourteenth digit.

So the results are picked to keep every step exact. Times and counters are
small multiples of a power of two: an iteration of a suite takes 1/1024 s, an
entry of the complexity suite 2^-24 s, and a time that a benchmark reports
itself is 2^-23 s where upstream's test has 150 ns. Repetitions that differ
from each other come in twos or fours, because a mean over four is exact and a
mean over three is not. Three repetitions, which some of upstream's tests ask
for, are fine while all three are the same: the sum of three equal values and
of their squares is exact, a third of it rounds back to the value, and the
deviation is zero whichever way it is computed. None of this holds for a value
that rounds, like a rate that is a quotient: a benchmark with such a counter is
not repeated at all. The sizes of a
complexity fit are powers of two, and where the fit is not perfect the times
are skewed so that the coefficient is still a power of two. Keep it that way,
and check it by building the tests with fusing forced on, which an x86-64
machine with FMA can do:

```sh
xmake f -m release --cxflags="-mfma -ffp-contract=fast"
xmake && xmake run ib-test
```

The golden tests have to pass in that build as well as in the normal one.

## Line endings

An expected text is an array of strings with one literal per line, and every
line break is written out as `"\n"`. No literal spans lines. A checkout may
turn the line endings of the `.inc` files into CRLF, and what ends up in a raw
string that spans lines then depends on the compiler and on what runs in front
of it: xmake's compile cache preprocesses the file first, and the literal comes
out with a carriage return at the end of every line.

The array is there for MSVC, which takes at most 64 kB in one string however
many literals it is made of. A text is cut into strings of forty lines.

A report can hold characters that a source file should not: the escape
sequences of the colors, and whatever a benchmark puts into an error message.
A line with such a character is written as an ordinary literal with the
character as an octal escape. A carriage return is one of them. The generator
takes a carriage return in front of a line break for a line ending that some
system converted, and drops it; anywhere else it is part of the report.

## What is not upstream's in the expected texts

- The date. Upstream reads it from the clock, the oracle replaces it with
  `2026-01-02T03:04:05+00:00`.
- The library version in the JSON context: `v1.10.0-ib`.

Everything else that depends on the machine is pinned in the oracle before
upstream reports it: the CPU, its caches, the load average, the host name, the
ASLR state and the name of the executable.

## What the golden tests do not cover

- The line `CPU: <name>` of the console context and the key `cpu_name` of the
  JSON context. Upstream prints neither, they are additions of this port. The
  golden machine has no CPU name, and two tests of their own check the
  additions.
- The curves `2^N` and `N!` of the complexity fit, which upstream does not
  have.
- Names that upstream would not produce. The port tells benchmarks that are
  registered under one name apart with `#1`, `#2`; the oracle prints the names
  it is given.
