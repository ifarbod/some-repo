# The comparison with upstream Google Benchmark

`ib::bench` is a port of Google Benchmark. This project is how the port is
held against its original: the benchmark suites of `ib` are built a second
time, into a program that upstream's harness runs, and the results of the two
programs are compared.

| Program | Harness | Built by |
| --- | --- | --- |
| `ib-bench` | `ib::bench` | xmake, target `ib-bench` |
| `ib-bench-upstream` | Google Benchmark v1.10.0, the pinned commit | this project |

Both are made of the same files, `src/ib/**/*_bench.cpp`. On this side they
get `shim/ib/bench.hpp` where they include `ib/bench.hpp`: a header that puts
the names of `ib::bench` on upstream's `State`, registration and optimizer
barriers, and adds nothing of its own to a measured loop. What a suite does
with `Vec`, `HashMap` or a file is the same code on both sides, out of the same
`ib` library. So a difference between the two programs is a difference
between the harnesses.

Each program is built four times. `ib-bench-pad16`, `ib-bench-pad32` and
`ib-bench-pad48` are `ib-bench` with that many bytes in front of its code, and
`ib-bench-upstream-pad16` and the others are the same for this side. Where the
linker puts a loop decides how long it takes, by more than the two harnesses
differ, so the comparison runs both programs at all four positions.
`tools/bench/pad.cpp` is the bytes, and `docs/BENCHMARKING.md` has the numbers.

Where the stack is decides as much. Both harnesses call a benchmark function
at one place relative to the cache lines, and each at a place of its own.
`ib-bench` has a flag that moves it, `--benchmark_stack_offset=<bytes>`, and
`ib-bench-upstream` takes the same flag: its `main` takes it off the command
line before upstream reads the rest, and the stand-in header moves the stack
as the runner of `ib::bench` does. The comparison runs both programs at four
of those places as well.

This is a development tool. It is the one build in the repository that uses
the C++ standard library, it is not part of the xmake build, and nothing of it
is linked into `ib`.

## Building

Build `ib` and the four `ib-bench` programs in release mode without link time
optimization, then this project with the same compiler:

```sh
xmake f -m release --lto=n
xmake build ib
xmake build ib-bench
xmake build ib-bench-pad16
xmake build ib-bench-pad32
xmake build ib-bench-pad48

cmake -S tools/bench/compare -B build/compare -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_COMPILER=clang++ \
    -DIB_LIBRARY=$PWD/build/linux/x86_64/release/libib.a
cmake --build build/compare
```

That makes `ib-bench-upstream` and its three padded copies out of one set of
object files. The pad is written for clang and GCC; another compiler gets the
one program.

`IB_LIBRARY` is the static library xmake built; on Windows it is
`build/windows/x64/release/ib.lib`. Upstream is fetched from GitHub at the
commit that `docs/THIRD_PARTY.md` pins. To use a checkout that is there
already, pass `-DIB_BENCH_UPSTREAM_DIR=<path>`; a checkout of another commit
is used with a warning.

The flags that decide what code comes out are the ones xmake gives `ib-bench`:
C++26, `-O3`, `NDEBUG`, hidden visibility. A comparison of a debug build of one
side with anything says nothing.

## Running

The two programs register the same benchmarks under the same names, and both
take upstream's flags and `--benchmark_stack_offset`. `ib-bench` selects by
substring or glob where upstream selects by regular expression, so the same
benchmarks are `'bench/*'` on one side and `'^bench/'` on the other.

```sh
build/linux/x86_64/release/ib-bench --benchmark_filter='bench/*' \
    --benchmark_repetitions=10 --benchmark_min_time=1s \
    --benchmark_format=json --benchmark_out=build/ib-bench.json
build/compare/ib-bench-upstream --benchmark_filter='^bench/' \
    --benchmark_repetitions=10 --benchmark_min_time=1s \
    --benchmark_format=json --benchmark_out=build/upstream-bench.json

python tools/bench/compare.py --ib build/ib-bench.json \
    --upstream build/upstream-bench.json --out build/bench-compare.md
```

`tools/bench/compare.py` can also run the two programs itself, in the order
and with the pinning that `docs/BENCHMARKING.md` asks for. That document has
the method, the thresholds and what the comparison found.

## What does not carry over

- The stand-in header has what the suites use and no more. A suite that takes
  a fixture, a complexity fit or a custom statistic into use has to get it
  added to `shim/ib/bench.hpp`, or it does not build on this side.
- `bench/clock_now/*` reads the clocks of `ib` under both harnesses. It says
  what a clock costs, not what one harness does differently from the other.
- Upstream restarts a program that uses its `BENCHMARK_MAIN` with address
  space layout randomization switched off, where the system lets it.
  `ib-bench-upstream` has a `main` of its own that does not, because `ib-bench`
  does not either.
