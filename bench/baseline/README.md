# Baselines

A file here is what `ib-bench` measured on one machine in one session of
`tools/bench/compare.py`: for every benchmark the time of an iteration, the
fastest and the slowest of the runs it is the geometric mean of, and how much
the repetitions scattered. The runs are the program at four positions of its
code and of its stack. A benchmark whose repetitions scattered by more than 5%
in every run is not in the file.

**These numbers are machine-specific and advisory.** They say what `ib` did on
that machine on that day. They say nothing about another machine, and little
about the same machine on a day when it was busy with something else. Nothing
fails because of them, and CI does not look at them.

What they are for: after a change to the library, run the comparison on the
same machine and hold it against the file. That is the command of
`docs/BENCHMARKING.md`, "The protocol", with one option more:

```sh
python tools/bench/compare.py --run \
    --ib-exe ... --upstream-exe ... --stack-offsets 0,16,32,48 \
    --cpus 2 --high-priority \
    --baseline bench/baseline/windows-x64-clang.json --out build/bench-compare.md
```

The report then lists the benchmarks whose fastest run is more than 15% slower
than the slowest run of the baseline, with repetitions that scatter by 5% at
most.

| File | Machine | Compiler | `bench/empty` |
| --- | --- | --- | ---: |
| `windows-x64-clang.json` | Intel Core i5-12500H, Windows 11, x64 | clang 23.1.4, `-O3`, no link time optimization | 0.37 ns |

**Look at `bench/empty` before anything else.** An iteration of it is one
cycle of the CPU, so it says how fast the processor ran. The one of the file
above ran at 2.7 GHz, without its turbo; with it, it runs at 4.5 GHz, the
empty iteration takes 0.22 ns, and every time is six tenths of the one in the
file. A session of that kind lists nothing that is not almost twice as slow as
it was. A session whose `bench/empty` is at 0.37 ns can be held against the
file as it is.

To store a new one, add `--write-baseline bench/baseline/<platform>-<compiler>.json`
to a run of `compare.py`. The file has the context of the run without the name
of the machine, and the protocol it was made with.
