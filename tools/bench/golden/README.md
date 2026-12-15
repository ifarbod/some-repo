# Golden reports

`src/ib/bench/reporter_golden_test.cpp` compares the reports of `ib::bench` with
what upstream Google Benchmark writes for the same results. The expected texts
are in `src/ib/bench/golden/reporter_golden.inc`. They are generated, not
written by hand:

1. `oracle.cc` builds a fixed set of results and hands them to upstream's
   `ConsoleReporter`, `JSONReporter` and `CSVReporter`.
2. `gen_golden.py` turns what the oracle prints into the string constants of
   `reporter_golden.inc`.

The test builds the same results with the types of `ib::bench`, hands them to
the ported reporters, and expects the same text, byte for byte.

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
./oracle > oracle.txt
python3 tools/bench/golden/gen_golden.py oracle.txt \
    src/ib/bench/golden/reporter_golden.inc
```

`-Ibenchmark/src` is for `statistics.h`: the oracle computes the aggregates of
the repeated benchmark with upstream's own `ComputeStats`.

## When to do it

- After a change to the scenario. The results in `oracle.cc` and in
  `reporter_golden_test.cpp` are the same results written twice, once for each
  library: change both.
- After the pin moves to another upstream release.

A golden test that fails for another reason has found a difference to
upstream. Fix the reporter, not the expected text.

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

So the results of the scenario are picked to keep every step exact: times and
counters are small multiples of a power of two, and the repeated benchmark has
four repetitions, because a mean over four is exact and a mean over three is
not. Keep it that way when the scenario changes, and check it by building the
tests with fusing forced on, which an x86-64 machine with FMA can do:

```sh
xmake f -m release --cxflags="-mfma -ffp-contract=fast"
xmake && xmake run ib-test
```

The golden tests have to pass in that build as well as in the normal one.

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
  scenario leaves the name of the CPU empty, and two tests of their own check
  the additions.
- The two reports of a complexity fit.
