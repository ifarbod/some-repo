# ib-bench against ib-bench-upstream

The same benchmark suites in two programs. A row is one benchmark: the time of an iteration in
each program, and whether the two are close enough.

The programs were run in pairs, one right after the other, and a pair has the median of the
repetitions of each. The time of a program is the geometric mean over the pairs, and the ratio is
the ratio of the two times: the geometric mean of the ratios of the pairs. A benchmark passes when
the two times are within the threshold. CV is the widest scatter of the repetitions in a run that
counted.

| | |
| --- | --- |
| `ib-bench` | v1.10.0-ib, release build |
| `ib-bench-upstream` | v1.10.0, release build |
| Machine | 12th Gen Intel(R) Core(TM) i5-12500H, 16 logical CPUs at 3110 MHz; L1 Data 48 KiB, L1 Instruction 32 KiB, L2 Unified 1280 KiB, L3 Unified 18432 KiB |
| Date | 2026-12-15T18:32:36+02:00 |
| Compared | the wall clock time per iteration |
| Pairs | 4 to 12: a benchmark has the pairs that it was run in |
| Note | The two programs took turns benchmark by benchmark, and which of them went first alternated from pair to pair. Pair k has the k-th of four builds of each program, with 0, 16, 32 and 48 bytes in front of its code, and the stack of the benchmark functions moved down by as many bytes in both |
| Note | Three sessions of `compare.py --run --high-priority`, put together pair by pair: `bench/*` with 10 repetitions of at least 1 s each, pinned to CPU 2; `sync/*` with 5 repetitions of at least 0.2 s each, pinned to CPU 0, 2, 4 and 6; everything else with 5 repetitions of at least 0.2 s each, pinned to CPU 2. A run has 0.1 s of warm-up |
| Note | Two benchmarks failed over the four pairs, `io/buf_reader/read_line/256` and `serde/json/serialize_rows/262144`. They were run in eight pairs more, through the four builds and stack offsets twice again, which is what `--confirm 8` does, and are judged over all twelve |
| Note | Windows 11, clang 23.1.4, release builds without link time optimization |
| Note | The processor ran without turbo: an iteration of `bench/empty`, one cycle, took 0.37 to 0.38 ns in the pairs of `bench/*` and 0.35 to 0.37 ns in the pairs of everything else, which is 2.7 to 2.8 GHz. With turbo, at 4.5 GHz, the same machine runs it in 0.22 ns, and a time that is spent computing is then six tenths of the one here |
| Thresholds | docs/bench-thresholds.json |

## Summary

| Verdict | Benchmarks |
| --- | ---: |
| PASS | 334 |
| FAIL | 0 |
| DIVERGENCE | 2 |
| UNSTABLE | 29 |
| all | 365 |

- PASS: over all pairs, the two times are within the threshold for a workload of that length.
- FAIL: they are outside of it, and so is every pair, on the same side. Nothing explains it.
- DIVERGENCE: the same, for a reason that docs/BENCHMARKING.md records.
- UNSTABLE: there is nothing to compare. No pair has repetitions that hold still to 5% in both
  programs, or the times are outside of the threshold and the pairs do not agree on it. The note
  of each says which.

Over the 347 benchmarks that have a ratio, the median of `ib-bench` / `ib-bench-upstream` is **1.000** and the
geometric mean 0.994. Half of them lie between 0.991 and 1.008; 255 are within 2% of one and 313
within 5%. `ib-bench` is the slower one in 175 and the faster one in 172.

The thresholds, by how long the workload takes in `ib-bench-upstream`:

- below 50 ns: the difference is at most 2 ns, and the ratio at most 1.5
- 50 ns to 1 us: the ratio is between 0.9 and 1.1
- from 1 us: the ratio is between 0.95 and 1.05

The empty benchmark, `bench/empty`: an iteration costs +0.000 ns more than in `ib-bench-upstream`. The budget is
2 ns: **within it**.

## Recorded divergences

The ratios of the pairs are in the order the pairs were run. A star marks a pair that does
not count, because the repetitions of one of its runs scatter.

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | ratios of the pairs | Note |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| `bench/state_counter/set/1` | 8.44 ns | 16 ns | -7.52 ns | 0.529 | 0.552 0.561 0.485 0.520 | faster on purpose: ib::bench finds a counter by its name in a sorted vector, upstream makes a std::string of the name and looks it up in a std::map |
| `bench/state_counter/set/8` | 20.5 ns | 29.1 ns | -8.6 ns | 0.704 | 0.685 0.744 0.702 0.689 | faster on purpose: ib::bench finds a counter by its name in a sorted vector, upstream makes a std::string of the name and looks it up in a std::map |

## Unstable

The ratios of the pairs are in the order the pairs were run. A star marks a pair that does
not count, because the repetitions of one of its runs scatter.

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | ratios of the pairs | Note |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| `alloc/string/from/65536` |  |  |  |  | 1.025* 0.987* 1.122* 1.020* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `alloc/vec/push/65536` |  |  |  |  | 1.018* 1.026* 1.062* 1.013* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `alloc/vec/remove_front/16` |  |  |  |  | 1.033* 1.107* 0.964* 1.017* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `collections/hash_map/remove_insert/4096` |  |  |  |  | 1.097* 0.865* 1.138* 0.885* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `collections/queue/push/65536` |  |  |  |  | 1.131* 0.994* 1.017* 0.991* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `core/slice/index/1024` | 137 ns | 117 ns | +20.5 ns | 1.176 | 1.000 1.602 0.659* 1.016 | outside of the threshold over all pairs, and within it in 2 of 3 |
| `core/slice/fold/65536` | 24.12 us | 26.16 us | -2.047 us | 0.922 | 0.998 1.327* 0.985 0.796 | outside of the threshold over all pairs, and within it in 2 of 3 |
| `core/slice/copy/1024` | 147 ns | 102 ns | +44.4 ns | 1.434 | 1.004 4.585 0.937 0.979 | outside of the threshold over all pairs, and within it in 3 of 4 |
| `fs/file/read/1048576` | 1.271 ms | 1.189 ms | +82.3 us | 1.069 | 1.088* 1.008* 1.122 1.018 | outside of the threshold over all pairs, and within it in 1 of 2 |
| `io/vec/write/64` |  |  |  |  | 1.155* 0.990* 0.754* 0.788* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `io/null/print_lines/4096` | 765.4 us | 709.3 us | +56.1 us | 1.079 | 1.005 1.402 0.995 0.968 | outside of the threshold over all pairs, and within it in 3 of 4 |
| `serde/json/serialize_floats/262144` | 1.125 ms | 1.303 ms | -178.3 us | 0.863 | 1.001 0.929* 0.985 0.652 | outside of the threshold over all pairs, and within it in 2 of 3 |
| `serde/json/serialize_strings/262144` |  |  |  |  | 0.897* 0.899* 0.887* 0.967* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `serde/json/serialize_rows/262144` | 1.412 ms | 1.513 ms | -100.3 us | 0.934 | 0.930 0.879 1.018* 0.901 0.942 0.953 0.987 0.910 0.959* 0.955* 0.989 0.918 | outside of the threshold over all pairs, and within it in 3 of 9 |
| `serde/json/serialize_dict/262144` |  |  |  |  | 1.073* 1.043* 1.090* 1.080* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `sync/arc/deref/threads:4` | 0.371 ns | 0.369 ns | +0.00233 ns | 1.006 | 1.004 0.930* 1.009 1.065* | on 4 threads, and in 2 of 4 pairs the repetitions scatter by more than 5% |
| `sync/atomic/load/threads:4` | 0.372 ns | 0.466 ns | -0.0935 ns | 0.799 | 0.624* 0.799 1.012* 1.489* | on 4 threads, and in 3 of 4 pairs the repetitions scatter by more than 5% |
| `sync/mpmc/producer_consumer/threads:4` |  |  |  |  | 0.841* 0.852* 1.079* 1.659* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `sync/mutex/lock/threads:4` |  |  |  |  | 0.937* 0.966* 0.939* 1.017* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `sync/mutex/try_lock/threads:4` | 191 ns | 214 ns | -23.2 ns | 0.892 | 0.825 1.170* 0.964 1.010* | on 4 threads, and in 2 of 4 pairs the repetitions scatter by more than 5% |
| `sync/ringbuf/push_pop/threads:4` | 942 ns | 874 ns | +68.2 ns | 1.078 | 1.015 1.134 1.088 1.071* | on 4 threads, and in 1 of 4 pairs the repetitions scatter by more than 5% |
| `thread/spawn_join/1/real_time` |  |  |  |  | 1.011* 0.216* 0.306* 1.237* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `thread/spawn_join/2/real_time` |  |  |  |  | 0.902* 3.051* 0.928* 1.295* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `thread/spawn_join/4/real_time` |  |  |  |  | 0.913* 22.258* 17.356* 1.010* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `thread/spawn_join/8/real_time` |  |  |  |  | 1.103* 0.038* 15.695* 0.973* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `thread/scope/1/real_time` |  |  |  |  | 0.930* 3.625* 0.913* 0.617* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `thread/scope/2/real_time` |  |  |  |  | 22.129* 1.174* 1.100* 0.908* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `thread/scope/4/real_time` |  |  |  |  | 0.101* 1.102* 0.525* 1.002* | in no pair of runs do the repetitions of both programs hold still to 5% |
| `thread/scope/8/real_time` |  |  |  |  | 0.913* 0.393* 1.100* 1.014* | in no pair of runs do the repetitions of both programs hold still to 5% |

## Within the threshold over all pairs, and not in every pair

These 81 passed, and have a pair that is outside of the threshold by itself. Where the pairs
are the programs at different positions of their code and of their stack, that is what a
position does: the ratios of the pairs lie on both sides of one, and over the positions they
cancel.

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | ratios of the pairs | Note |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| `alloc/string/push_str/4096` | 1.804 us | 1.873 us | -68.2 ns | 0.964 | 0.907 0.970 0.970 1.009 |  |
| `alloc/string/push_str/65536` | 20.78 us | 20.97 us | -184 ns | 0.991 | 0.907 0.974 1.001 1.092 |  |
| `alloc/string/find/16` | 39.4 ns | 39.5 ns | -0.0871 ns | 0.998 | 1.047 1.374 0.823 0.838 |  |
| `alloc/string/find_char/16` | 40.1 ns | 40.9 ns | -0.758 ns | 0.981 | 0.692 0.880 1.423 1.070 |  |
| `alloc/string/find_char/4096` | 5.722 us | 5.871 us | -149 ns | 0.975 | 1.004 1.004 0.997 0.898 |  |
| `alloc/string/find_char/65536` | 91.86 us | 94.07 us | -2.212 us | 0.976 | 1.002 1.003 1.011 0.895 |  |
| `alloc/string/append_format/256` | 13.24 us | 12.95 us | +292 ns | 1.023 | 1.021 1.010 1.062 0.998 |  |
| `alloc/string/append_format/4096` | 198.7 us | 199.8 us | -1.144 us | 0.994 | 0.947 0.980 1.070 0.984 |  |
| `alloc/vec/sum/256` | 29.1 ns | 28.4 ns | +0.722 ns | 1.025 | 0.848 1.054 1.218 1.015 |  |
| `alloc/vec/sum/4096` | 485 ns | 487 ns | -1.24 ns | 0.997 | 0.876 1.002 1.132 0.996 |  |
| `alloc/vec/clone/16` | 59 ns | 57.8 ns | +1.16 ns | 1.020 | 0.994 1.213 0.909 0.989 |  |
| `bench/vector_push/16` | 13.9 ns | 12.8 ns | +1.1 ns | 1.085 | 1.152 1.161 1.008 1.030 |  |
| `bench/vector_push/256` | 203 ns | 219 ns | -15.4 ns | 0.930 | 1.139 1.015 0.689 0.938 |  |
| `bench/vector_push/4096` | 3.069 us | 3.181 us | -111 ns | 0.965 | 0.948 0.965 0.956 0.991 |  |
| `collections/hash_map/insert_reserved/4096` | 56.15 us | 57.15 us | -999 ns | 0.983 | 1.344 0.702 1.329 0.743 |  |
| `collections/hash_map/find_hit/4096` | 32.33 us | 31.37 us | +959 ns | 1.031 | 0.992 1.034 0.996 1.104 |  |
| `collections/hash_map/find_hit/65536` | 977.5 us | 946.2 us | +31.34 us | 1.033 | 1.072 1.072 0.992 0.999 |  |
| `collections/hash_map/find_miss/256` | 1.707 us | 1.738 us | -31.3 ns | 0.982 | 1.054 0.843 1.035 1.012 |  |
| `collections/hash_map/erase/16` | 26.91 us | 26.21 us | +702 ns | 1.027 | 1.079 1.023 1.024 0.985 |  |
| `collections/hash_map/erase/4096` | 51.18 us | 52.75 us | -1.576 us | 0.970 | 1.054 0.857 1.046 0.937 |  |
| `collections/hash_map/iterate/16` | 30.1 ns | 31.8 ns | -1.72 ns | 0.946 | 0.873 0.916 1.002 1.000 |  |
| `collections/hash_map/iterate/4096` | 9.81 us | 9.489 us | +321 ns | 1.034 | 1.002 1.235* 1.109 0.994 |  |
| `collections/hash_set/insert/4096` | 234.5 us | 244.6 us | -10.06 us | 0.959 | 1.092 0.887 1.091* 0.910 |  |
| `collections/hash_set/find/4096` | 121.3 us | 120.1 us | +1.292 us | 1.011 | 0.994 0.996 1.068 0.987 |  |
| `collections/queue/push/4096` | 5.556 us | 5.564 us | -8.72 ns | 0.998 | 0.957 0.988 1.053 1.040* |  |
| `collections/queue/fill_drain/65536` | 159 us | 154.4 us | +4.542 us | 1.029 | 1.000 0.966 1.130 1.008* |  |
| `collections/queue/push_pop/4096` | 8.57 us | 8.261 us | +309 ns | 1.037 | 0.977 1.030 1.005 1.144 |  |
| `collections/queue/push_pop/65536` | 136.2 us | 132.8 us | +3.427 us | 1.026 | 1.012 1.083 0.996 1.014 |  |
| `core/fmt/int/64` | 2.752 us | 2.737 us | +15.4 ns | 1.006 | 0.941 1.010 1.022 1.053 |  |
| `core/fmt/int/1024` | 44.01 us | 43.89 us | +129 ns | 1.003 | 0.940 1.026 1.004 1.046 |  |
| `core/fmt/hex/8` | 308 ns | 311 ns | -2.68 ns | 0.991 | 0.870 1.003 1.002 1.106 |  |
| `core/fmt/hex/64` | 2.381 us | 2.4 us | -18.8 ns | 0.992 | 0.905 0.985 1.000 1.087 |  |
| `core/fmt/hex/1024` | 38.15 us | 38.38 us | -237 ns | 0.994 | 0.907 0.994 1.005 1.076 |  |
| `core/fmt/hex/65536` | 2.517 ms | 2.504 ms | +12.98 us | 1.005 | 0.926 1.019 0.997 1.086 |  |
| `core/fmt/str/64` | 29.2 ns | 29.9 ns | -0.736 ns | 0.975 | 0.910 0.992 1.023 0.980 |  |
| `core/fmt/str/1024` | 37.7 ns | 37 ns | +0.765 ns | 1.021 | 1.068 1.009* 0.975 0.993* |  |
| `core/fmt/line/65536` | 10.89 ms | 10.39 ms | +504 us | 1.049 | 1.029 1.043 1.086 1.037 |  |
| `core/hash/u32/8` | 20.2 ns | 20.8 ns | -0.609 ns | 0.971 | 1.081* 0.902 0.920 1.103 |  |
| `core/slice/sum/1024` | 120 ns | 117 ns | +2.22 ns | 1.019 | 0.977 0.857 1.024 1.257 |  |
| `core/slice/index/65536` | 8.245 us | 8.65 us | -405 ns | 0.953 | 1.003 1.098* 0.866 0.997 |  |
| `core/slice/iterate/64` | 8.52 ns | 7.25 ns | +1.27 ns | 1.175 | 1.100 0.980 1.349 1.311 |  |
| `core/slice/iterate/1024` | 129 ns | 121 ns | +7.69 ns | 1.064 | 1.526 0.981 1.032 0.828 |  |
| `core/slice/fold/64` | 34.2 ns | 34 ns | +0.211 ns | 1.006 | 1.068 1.862 0.933 0.553 |  |
| `core/slice/fold/1024` | 431 ns | 411 ns | +19.9 ns | 1.048 | 0.945 1.600 0.991 0.806 |  |
| `core/slice/contains/8` | 3.68 ns | 4.04 ns | -0.359 ns | 0.911 | 0.618 1.059 0.895 1.176 |  |
| `core/slice/contains/64` | 29.6 ns | 29.6 ns | -0.0663 ns | 0.998 | 0.550 1.029 1.026 1.706 |  |
| `core/slice/contains/1024` | 401 ns | 436 ns | -35.2 ns | 0.919 | 0.589 1.013 0.997 1.202 |  |
| `core/slice/contains/65536` | 24.66 us | 23.67 us | +988 ns | 1.042 | 0.645* 0.989 1.000 1.143 |  |
| `core/slice/fill/64` | 6.41 ns | 7.03 ns | -0.621 ns | 0.912 | 1.870* 0.727 1.220 0.854 |  |
| `core/slice/eq/64` | 37.4 ns | 38.6 ns | -1.13 ns | 0.971 | 0.730 0.999 1.279 0.952 |  |
| `core/slice/eq/1024` | 602 ns | 605 ns | -3.42 ns | 0.994 | 0.876 1.003 1.141 0.975 |  |
| `core/str/cmp/1024` | 34.3 ns | 34.9 ns | -0.542 ns | 0.984 | 0.987 1.001 1.020 0.931 |  |
| `core/str/split/8` | 21.8 ns | 22.6 ns | -0.739 ns | 0.967 | 0.995 0.987 1.020 0.874 |  |
| `core/str/split/1024` | 2.724 us | 2.779 us | -54.5 ns | 0.980 | 1.017 1.001 1.026 0.885 |  |
| `core/str/split/65536` | 176.9 us | 180.6 us | -3.705 us | 0.979 | 1.009 0.993 1.025 0.896 |  |
| `fs/path/push/4` | 219 ns | 215 ns | +3.77 ns | 1.018 | 1.085 0.950 0.945 1.101 |  |
| `fs/path/push/8` | 416 ns | 411 ns | +5.03 ns | 1.012 | 1.139 0.922 0.909 1.099 |  |
| `fs/path/push/16` | 837 ns | 825 ns | +11.4 ns | 1.014 | 1.193 0.936 0.888 1.065 |  |
| `fs/path/join/4` | 1.135 us | 1.143 us | -8.23 ns | 0.993 | 0.992 0.967 0.916 1.105 |  |
| `fs/path/join/8` | 3.413 us | 3.488 us | -74.9 ns | 0.979 | 0.992 0.982 0.943 0.997 |  |
| `fs/path/join/16` | 10.96 us | 11.41 us | -451 ns | 0.960 | 1.014 0.926 0.933 0.972 |  |
| `io/buf_writer/write/64` | 75.5 us | 74.61 us | +891 ns | 1.012 | 1.066 0.961 1.003 1.021 |  |
| `io/buf_writer/write/512` | 17.74 us | 16.94 us | +797 ns | 1.047 | 1.083 0.975* 0.873* 1.013 |  |
| `io/vec/write/8` | 80.14 us | 78.95 us | +1.189 us | 1.015 | 1.108 1.034 0.939 0.986 |  |
| `io/vec/write/4096` | 5.99 us | 5.996 us | -6.45 ns | 0.999 | 1.113 0.920 0.948 1.026 |  |
| `io/buf_reader/read/8` | 378.4 us | 371.4 us | +7.03 us | 1.019 | 1.014 1.005 0.994 1.064 |  |
| `io/buf_reader/read/64` | 58.25 us | 57.35 us | +902 ns | 1.016 | 0.976 1.044 0.992 1.054 |  |
| `io/buf_reader/read/512` | 13.03 us | 12.77 us | +266 ns | 1.021 | 0.979 0.993 1.034 1.080 |  |
| `io/buf_reader/read_line/256` | 32.57 us | 32.93 us | -363 ns | 0.989 | 0.986* 0.943* 0.908* 0.927 1.056 0.961 0.906* 1.112* 1.083* 0.981 0.967 1.050 |  |
| `io/null/print_lines/16` | 3.551 us | 3.639 us | -88.4 ns | 0.976 | 0.988 0.967 1.003 0.946 |  |
| `serde/json/parse_floats/262144` | 2.168 ms | 2.105 ms | +62.21 us | 1.030 | 1.047 1.002 1.085 0.987 |  |
| `serde/json/serialize_strings/4096` | 18.61 us | 18.92 us | -309 ns | 0.984 | 0.928 1.007 1.012 0.990 |  |
| `serde/json/parse_strings/4096` | 49.03 us | 51.01 us | -1.978 us | 0.961 | 0.979 0.917 0.978 0.973 |  |
| `sync/arc/clone_drop/threads:4` | 124 ns | 125 ns | -1.23 ns | 0.990 | 0.713 1.108 0.886 1.372 |  |
| `sync/arc/deref/threads:1` | 0.458 ns | 0.376 ns | +0.0819 ns | 1.218 | 1.017 0.522* 1.000 1.775 |  |
| `sync/atomic/fetch_add/threads:4` | 74.3 ns | 68.3 ns | +6.05 ns | 1.089 | 0.985 1.030 1.323 1.046 |  |
| `sync/atomic/compare_exchange/threads:4` | 120 ns | 115 ns | +5.29 ns | 1.046 | 1.007 1.037 1.103 1.039 |  |
| `sync/atomic/load/threads:1` | 0.425 ns | 0.437 ns | -0.0116 ns | 0.973 | 0.560 1.000 0.999 1.606 |  |
| `sync/mpmc/producer_consumer/threads:2` | 136 ns | 136 ns | +0.319 ns | 1.002 | 0.898 1.084 1.148 0.903 |  |
| `sync/mutex/try_lock/threads:1` | 21.1 ns | 21.4 ns | -0.307 ns | 0.986 | 1.010 1.033 0.903 1.002 |  |
| `time/systime/now` | 36.2 ns | 35.5 ns | +0.689 ns | 1.019 | 1.089 0.994 1.003 0.995 |  |

## All benchmarks

### alloc

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `alloc/box/new_drop/16` | 40.2 ns | 40.1 ns | +0.0658 ns | 1.002 | 0.9% | 1.7% | 4 of 4 | PASS |
| `alloc/box/new_drop/256` | 40.1 ns | 40.4 ns | -0.333 ns | 0.992 | 1.5% | 1.2% | 4 of 4 | PASS |
| `alloc/box/new_drop/4096` | 40.9 ns | 41.3 ns | -0.374 ns | 0.991 | 1.0% | 1.3% | 4 of 4 | PASS |
| `alloc/box/new_drop/65536` | 150 ns | 162 ns | -12 ns | 0.926 | 4.1% | 3.2% | 1 of 1 | PASS |
| `alloc/box/move/16` | 0.746 ns | 1.01 ns | -0.267 ns | 0.736 | 0.3% | 3.8% | 1 of 1 | PASS |
| `alloc/box/move/256` | 0.72 ns | 0.712 ns | +0.00794 ns | 1.011 | 1.0% | 1.1% | 2 of 2 | PASS |
| `alloc/box/move/4096` | 0.745 ns | 1.05 ns | -0.305 ns | 0.710 | 0.5% | 3.7% | 1 of 1 | PASS |
| `alloc/box/move/65536` | 0.815 ns | 0.78 ns | +0.035 ns | 1.045 | 3.7% | 3.1% | 3 of 3 | PASS |
| `alloc/system/allocate/16` | 43.3 ns | 43 ns | +0.315 ns | 1.007 | 2.9% | 2.0% | 4 of 4 | PASS |
| `alloc/system/allocate/256` | 43.8 ns | 43.9 ns | -0.151 ns | 0.997 | 1.8% | 2.0% | 4 of 4 | PASS |
| `alloc/system/allocate/4096` | 44.3 ns | 44.3 ns | +0.0164 ns | 1.000 | 1.2% | 1.0% | 4 of 4 | PASS |
| `alloc/system/allocate/65536` | 149 ns | 155 ns | -5.41 ns | 0.965 | 4.8% | 4.9% | 2 of 2 | PASS |
| `alloc/system/grow/16` | 149 ns | 146 ns | +3.52 ns | 1.024 | 1.5% | 3.3% | 4 of 4 | PASS |
| `alloc/system/grow/256` | 152 ns | 154 ns | -1.94 ns | 0.987 | 1.4% | 1.5% | 4 of 4 | PASS |
| `alloc/system/grow/4096` | 194 ns | 197 ns | -3.06 ns | 0.984 | 1.1% | 1.9% | 4 of 4 | PASS |
| `alloc/system/grow/65536` | 1.925 us | 1.916 us | +8.58 ns | 1.004 | 0.7% | 1.0% | 2 of 2 | PASS |
| `alloc/string/push/16` | 135 ns | 135 ns | -0.22 ns | 0.998 | 0.8% | 1.1% | 4 of 4 | PASS |
| `alloc/string/push/256` | 808 ns | 799 ns | +9.05 ns | 1.011 | 1.3% | 1.6% | 4 of 4 | PASS |
| `alloc/string/push/4096` | 7.446 us | 7.457 us | -11.3 ns | 0.998 | 2.9% | 1.2% | 4 of 4 | PASS |
| `alloc/string/push/65536` | 107.8 us | 108.7 us | -906 ns | 0.992 | 1.8% | 1.7% | 4 of 4 | PASS |
| `alloc/string/push_str/16` | 54.1 ns | 54.1 ns | -0.0405 ns | 0.999 | 1.4% | 1.7% | 4 of 4 | PASS |
| `alloc/string/push_str/256` | 370 ns | 375 ns | -4.96 ns | 0.987 | 1.1% | 1.3% | 4 of 4 | PASS |
| `alloc/string/push_str/4096` | 1.804 us | 1.873 us | -68.2 ns | 0.964 | 0.9% | 2.1% | 3 of 4 | PASS |
| `alloc/string/push_str/65536` | 20.78 us | 20.97 us | -184 ns | 0.991 | 0.8% | 0.9% | 2 of 4 | PASS |
| `alloc/string/from/16` | 57.3 ns | 57 ns | +0.356 ns | 1.006 | 1.3% | 3.9% | 4 of 4 | PASS |
| `alloc/string/from/256` | 59.8 ns | 59.2 ns | +0.577 ns | 1.010 | 1.8% | 0.9% | 4 of 4 | PASS |
| `alloc/string/from/4096` | 92 ns | 91.3 ns | +0.704 ns | 1.008 | 2.0% | 2.0% | 4 of 4 | PASS |
| `alloc/string/from/65536` |  |  |  |  |  |  |  | UNSTABLE |
| `alloc/string/find/16` | 39.4 ns | 39.5 ns | -0.0871 ns | 0.998 | 2.1% | 1.4% | 1 of 4 | PASS |
| `alloc/string/find/256` | 560 ns | 559 ns | +1 ns | 1.002 | 2.5% | 1.8% | 4 of 4 | PASS |
| `alloc/string/find/4096` | 8.811 us | 8.801 us | +10.4 ns | 1.001 | 1.5% | 1.6% | 4 of 4 | PASS |
| `alloc/string/find/65536` | 141.1 us | 140.6 us | +542 ns | 1.004 | 2.1% | 1.1% | 4 of 4 | PASS |
| `alloc/string/find_char/16` | 40.1 ns | 40.9 ns | -0.758 ns | 0.981 | 1.3% | 1.7% | 0 of 4 | PASS |
| `alloc/string/find_char/256` | 375 ns | 384 ns | -9.07 ns | 0.976 | 3.3% | 1.3% | 4 of 4 | PASS |
| `alloc/string/find_char/4096` | 5.722 us | 5.871 us | -149 ns | 0.975 | 0.9% | 1.8% | 3 of 4 | PASS |
| `alloc/string/find_char/65536` | 91.86 us | 94.07 us | -2.212 us | 0.976 | 1.5% | 1.4% | 3 of 4 | PASS |
| `alloc/string/format/16` | 195 ns | 197 ns | -1.77 ns | 0.991 | 2.6% | 2.9% | 4 of 4 | PASS |
| `alloc/string/format/256` | 203 ns | 204 ns | -0.757 ns | 0.996 | 1.5% | 3.6% | 4 of 4 | PASS |
| `alloc/string/format/4096` | 323 ns | 328 ns | -4.7 ns | 0.986 | 1.5% | 2.1% | 2 of 2 | PASS |
| `alloc/string/format/65536` | 2.278 us | 2.289 us | -11.2 ns | 0.995 | 1.3% | 1.7% | 2 of 2 | PASS |
| `alloc/string/append_format/16` | 1.101 us | 1.103 us | -1.56 ns | 0.999 | 0.8% | 1.7% | 4 of 4 | PASS |
| `alloc/string/append_format/256` | 13.24 us | 12.95 us | +292 ns | 1.023 | 1.9% | 3.0% | 3 of 4 | PASS |
| `alloc/string/append_format/4096` | 198.7 us | 199.8 us | -1.144 us | 0.994 | 2.5% | 1.7% | 2 of 4 | PASS |
| `alloc/string/append_format/65536` | 3.657 ms | 3.601 ms | +55.41 us | 1.015 | 4.0% | 3.0% | 4 of 4 | PASS |
| `alloc/vec/push/16` | 194 ns | 191 ns | +2.58 ns | 1.013 | 1.3% | 4.2% | 4 of 4 | PASS |
| `alloc/vec/push/256` | 682 ns | 677 ns | +5.6 ns | 1.008 | 2.9% | 1.2% | 4 of 4 | PASS |
| `alloc/vec/push/4096` | 5.7 us | 5.743 us | -43.4 ns | 0.992 | 3.1% | 1.6% | 4 of 4 | PASS |
| `alloc/vec/push/65536` |  |  |  |  |  |  |  | UNSTABLE |
| `alloc/vec/push_reserved/16` | 13.8 ns | 13.5 ns | +0.284 ns | 1.021 | 2.2% | 3.4% | 3 of 3 | PASS |
| `alloc/vec/push_reserved/256` | 194 ns | 196 ns | -1.64 ns | 0.992 | 1.4% | 1.7% | 3 of 3 | PASS |
| `alloc/vec/push_reserved/4096` | 3.042 us | 3.045 us | -2.68 ns | 0.999 | 2.9% | 3.2% | 4 of 4 | PASS |
| `alloc/vec/push_reserved/65536` | 66.69 us | 66.47 us | +220 ns | 1.003 | 0.8% | 0.8% | 4 of 4 | PASS |
| `alloc/vec/insert_front/16` | 7.86 ns | 7.73 ns | +0.129 ns | 1.017 | 3.9% | 3.3% | 3 of 3 | PASS |
| `alloc/vec/insert_front/256` | 29.6 ns | 30.3 ns | -0.635 ns | 0.979 | 0.9% | 1.9% | 2 of 2 | PASS |
| `alloc/vec/insert_front/4096` | 385 ns | 387 ns | -2.2 ns | 0.994 | 1.3% | 2.5% | 4 of 4 | PASS |
| `alloc/vec/insert_front/65536` | 11.02 us | 10.99 us | +27.5 ns | 1.002 | 2.4% | 0.6% | 3 of 3 | PASS |
| `alloc/vec/insert_middle/16` | 7.7 ns | 7.57 ns | +0.128 ns | 1.017 | 3.2% | 2.8% | 4 of 4 | PASS |
| `alloc/vec/insert_middle/256` | 18 ns | 17.9 ns | +0.0869 ns | 1.005 | 1.7% | 1.2% | 4 of 4 | PASS |
| `alloc/vec/insert_middle/4096` | 197 ns | 197 ns | +0.106 ns | 1.001 | 1.4% | 1.2% | 4 of 4 | PASS |
| `alloc/vec/insert_middle/65536` | 5.596 us | 5.601 us | -4.85 ns | 0.999 | 1.1% | 0.6% | 4 of 4 | PASS |
| `alloc/vec/remove_front/16` |  |  |  |  |  |  |  | UNSTABLE |
| `alloc/vec/remove_front/256` | 24.7 ns | 25.1 ns | -0.387 ns | 0.985 | 3.8% | 3.8% | 4 of 4 | PASS |
| `alloc/vec/remove_front/4096` | 321 ns | 321 ns | -0.152 ns | 1.000 | 1.3% | 1.2% | 4 of 4 | PASS |
| `alloc/vec/remove_front/65536` | 11.2 us | 11.22 us | -18.3 ns | 0.998 | 2.5% | 1.4% | 3 of 3 | PASS |
| `alloc/vec/remove_middle/16` | 9 ns | 9.08 ns | -0.0775 ns | 0.991 | 4.2% | 4.9% | 4 of 4 | PASS |
| `alloc/vec/remove_middle/256` | 15.4 ns | 15.3 ns | +0.142 ns | 1.009 | 4.1% | 4.9% | 2 of 2 | PASS |
| `alloc/vec/remove_middle/4096` | 164 ns | 163 ns | +0.314 ns | 1.002 | 0.7% | 1.9% | 4 of 4 | PASS |
| `alloc/vec/remove_middle/65536` | 5.609 us | 5.595 us | +14.1 ns | 1.003 | 1.7% | 1.3% | 4 of 4 | PASS |
| `alloc/vec/swap_remove/16` | 1.64 ns | 1.73 ns | -0.0952 ns | 0.945 | 2.9% | 1.3% | 4 of 4 | PASS |
| `alloc/vec/swap_remove/256` | 1.66 ns | 1.73 ns | -0.0676 ns | 0.961 | 1.9% | 1.4% | 4 of 4 | PASS |
| `alloc/vec/swap_remove/4096` | 1.75 ns | 1.84 ns | -0.0935 ns | 0.949 | 1.2% | 2.2% | 3 of 3 | PASS |
| `alloc/vec/swap_remove/65536` | 1.72 ns | 1.6 ns | +0.119 ns | 1.074 | 1.2% | 1.1% | 3 of 3 | PASS |
| `alloc/vec/sum/16` | 3.57 ns | 3.35 ns | +0.221 ns | 1.066 | 2.8% | 1.2% | 3 of 3 | PASS |
| `alloc/vec/sum/256` | 29.1 ns | 28.4 ns | +0.722 ns | 1.025 | 4.6% | 3.4% | 2 of 4 | PASS |
| `alloc/vec/sum/4096` | 485 ns | 487 ns | -1.24 ns | 0.997 | 1.3% | 3.0% | 2 of 4 | PASS |
| `alloc/vec/sum/65536` | 8.051 us | 8.04 us | +11.8 ns | 1.001 | 0.8% | 1.8% | 4 of 4 | PASS |
| `alloc/vec/clone/16` | 59 ns | 57.8 ns | +1.16 ns | 1.020 | 3.3% | 1.2% | 3 of 4 | PASS |
| `alloc/vec/clone/256` | 73.3 ns | 73.7 ns | -0.431 ns | 0.994 | 1.9% | 2.5% | 3 of 3 | PASS |
| `alloc/vec/clone/4096` | 1.103 us | 1.097 us | +5.39 ns | 1.005 | 1.2% | 0.5% | 4 of 4 | PASS |
| `alloc/vec/clone/65536` | 13.74 us | 13.8 us | -61.1 ns | 0.996 | 3.0% | 3.0% | 2 of 2 | PASS |

### app

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `app/clap/describe` | 499 ns | 489 ns | +9.36 ns | 1.019 | 1.0% | 1.4% | 4 of 4 | PASS |
| `app/clap/parse/small` | 1.006 us | 978 ns | +27.6 ns | 1.028 | 2.0% | 4.8% | 4 of 4 | PASS |
| `app/clap/parse/medium` | 2.145 us | 2.148 us | -3.23 ns | 0.998 | 0.7% | 1.5% | 4 of 4 | PASS |
| `app/clap/get` | 52.6 ns | 53.5 ns | -0.865 ns | 0.984 | 2.6% | 3.5% | 4 of 4 | PASS |

### bench

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `bench/empty` | 0.374 ns | 0.374 ns | +0.000314 ns | 1.001 | 0.4% | 0.6% | 4 of 4 | PASS |
| `bench/keep_running` | 0.262 ns | 0.343 ns | -0.0808 ns | 0.765 | 0.5% | 0.7% | 4 of 4 | PASS |
| `bench/keep_running_batch` | 0.449 ns | 0.426 ns | +0.0232 ns | 1.054 | 0.8% | 4.2% | 2 of 2 | PASS |
| `bench/state_counter/set/1` | 8.44 ns | 16 ns | -7.52 ns | 0.529 | 1.6% | 1.2% | 0 of 4 | DIVERGENCE |
| `bench/state_counter/set/8` | 20.5 ns | 29.1 ns | -8.6 ns | 0.704 | 1.4% | 1.2% | 0 of 4 | DIVERGENCE |
| `bench/state_counter/ref` | 3.01 ns | 3.01 ns | +0.00223 ns | 1.001 | 0.4% | 0.5% | 4 of 4 | PASS |
| `bench/clock_now/real` | 44.2 ns | 44.2 ns | +0.0403 ns | 1.001 | 0.4% | 0.6% | 4 of 4 | PASS |
| `bench/clock_now/thread_cpu` | 149 ns | 149 ns | -0.59 ns | 0.996 | 2.6% | 0.5% | 4 of 4 | PASS |
| `bench/clock_now/process_cpu` | 194 ns | 194 ns | -0.753 ns | 0.996 | 0.4% | 1.0% | 4 of 4 | PASS |
| `bench/pause_resume` | 200 ns | 187 ns | +13.2 ns | 1.071 | 0.5% | 1.9% | 4 of 4 | PASS |
| `bench/do_not_optimize/value` | 0.374 ns | 0.374 ns | -0.00039 ns | 0.999 | 0.5% | 0.6% | 4 of 4 | PASS |
| `bench/do_not_optimize/object` | 0.374 ns | 0.375 ns | -8.35e-05 ns | 1.000 | 0.6% | 0.6% | 4 of 4 | PASS |
| `bench/clobber_memory` | 0.374 ns | 0.581 ns | -0.207 ns | 0.644 | 0.4% | 3.6% | 4 of 4 | PASS |
| `bench/vector_push/16` | 13.9 ns | 12.8 ns | +1.1 ns | 1.085 | 2.4% | 0.7% | 3 of 4 | PASS |
| `bench/vector_push/256` | 203 ns | 219 ns | -15.4 ns | 0.930 | 2.4% | 4.2% | 2 of 4 | PASS |
| `bench/vector_push/4096` | 3.069 us | 3.181 us | -111 ns | 0.965 | 1.0% | 1.6% | 3 of 4 | PASS |
| `bench/vector_push/65536` | 68.5 us | 68.1 us | +401 ns | 1.006 | 0.9% | 1.8% | 4 of 4 | PASS |

### collections

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `collections/hash_map/insert/16` | 513 ns | 512 ns | +1.65 ns | 1.003 | 3.3% | 0.9% | 4 of 4 | PASS |
| `collections/hash_map/insert/256` | 6.153 us | 6.212 us | -58.6 ns | 0.991 | 1.6% | 1.6% | 4 of 4 | PASS |
| `collections/hash_map/insert/4096` | 240.4 us | 229.1 us | +11.26 us | 1.049 | 3.7% | 2.7% | 1 of 1 | PASS |
| `collections/hash_map/insert/65536` | 5.942 ms | 5.867 ms | +75.28 us | 1.013 | 0.6% | 1.0% | 4 of 4 | PASS |
| `collections/hash_map/insert_reserved/16` | 231 ns | 232 ns | -1.77 ns | 0.992 | 1.9% | 1.9% | 4 of 4 | PASS |
| `collections/hash_map/insert_reserved/256` | 2.217 us | 2.211 us | +6.04 ns | 1.003 | 1.5% | 4.8% | 4 of 4 | PASS |
| `collections/hash_map/insert_reserved/4096` | 56.15 us | 57.15 us | -999 ns | 0.983 | 1.3% | 1.7% | 0 of 4 | PASS |
| `collections/hash_map/insert_reserved/65536` | 2.459 ms | 2.454 ms | +5.378 us | 1.002 | 4.2% | 2.7% | 4 of 4 | PASS |
| `collections/hash_map/find_hit/16` | 97.1 ns | 98.4 ns | -1.31 ns | 0.987 | 3.9% | 0.9% | 4 of 4 | PASS |
| `collections/hash_map/find_hit/256` | 1.442 us | 1.445 us | -2.73 ns | 0.998 | 0.5% | 3.1% | 4 of 4 | PASS |
| `collections/hash_map/find_hit/4096` | 32.33 us | 31.37 us | +959 ns | 1.031 | 1.3% | 1.8% | 3 of 4 | PASS |
| `collections/hash_map/find_hit/65536` | 977.5 us | 946.2 us | +31.34 us | 1.033 | 1.0% | 4.1% | 2 of 4 | PASS |
| `collections/hash_map/find_miss/16` | 117 ns | 116 ns | +1.05 ns | 1.009 | 1.1% | 1.5% | 4 of 4 | PASS |
| `collections/hash_map/find_miss/256` | 1.707 us | 1.738 us | -31.3 ns | 0.982 | 0.9% | 1.2% | 2 of 4 | PASS |
| `collections/hash_map/find_miss/4096` | 76.95 us | 77.1 us | -148 ns | 0.998 | 1.2% | 2.9% | 4 of 4 | PASS |
| `collections/hash_map/find_miss/65536` | 1.738 ms | 1.74 ms | -2.01 us | 0.999 | 1.7% | 3.2% | 4 of 4 | PASS |
| `collections/hash_map/erase/16` | 26.91 us | 26.21 us | +702 ns | 1.027 | 0.8% | 0.9% | 3 of 4 | PASS |
| `collections/hash_map/erase/256` | 25.74 us | 25.87 us | -124 ns | 0.995 | 1.2% | 1.5% | 4 of 4 | PASS |
| `collections/hash_map/erase/4096` | 51.18 us | 52.75 us | -1.576 us | 0.970 | 1.2% | 1.0% | 1 of 4 | PASS |
| `collections/hash_map/erase/65536` | 1.14 ms | 1.151 ms | -10.75 us | 0.991 | 3.0% | 3.1% | 4 of 4 | PASS |
| `collections/hash_map/remove_insert/16` | 583 ns | 584 ns | -1.27 ns | 0.998 | 2.4% | 1.6% | 4 of 4 | PASS |
| `collections/hash_map/remove_insert/256` | 10.4 us | 10.37 us | +34.2 ns | 1.003 | 2.3% | 1.6% | 4 of 4 | PASS |
| `collections/hash_map/remove_insert/4096` |  |  |  |  |  |  |  | UNSTABLE |
| `collections/hash_map/remove_insert/65536` | 8.614 ms | 8.611 ms | +3.618 us | 1.000 | 1.5% | 0.8% | 4 of 4 | PASS |
| `collections/hash_map/iterate/16` | 30.1 ns | 31.8 ns | -1.72 ns | 0.946 | 2.2% | 2.2% | 2 of 4 | PASS |
| `collections/hash_map/iterate/256` | 545 ns | 540 ns | +5.29 ns | 1.010 | 2.7% | 2.6% | 4 of 4 | PASS |
| `collections/hash_map/iterate/4096` | 9.81 us | 9.489 us | +321 ns | 1.034 | 1.9% | 0.9% | 2 of 3 | PASS |
| `collections/hash_map/iterate/65536` | 594.1 us | 592.2 us | +1.862 us | 1.003 | 2.5% | 1.5% | 4 of 4 | PASS |
| `collections/hash_set/insert/16` | 509 ns | 496 ns | +13.3 ns | 1.027 | 1.7% | 3.3% | 4 of 4 | PASS |
| `collections/hash_set/insert/256` | 5.88 us | 5.905 us | -24.6 ns | 0.996 | 1.5% | 1.0% | 4 of 4 | PASS |
| `collections/hash_set/insert/4096` | 234.5 us | 244.6 us | -10.06 us | 0.959 | 4.9% | 4.7% | 0 of 3 | PASS |
| `collections/hash_set/insert/65536` | 5.242 ms | 5.257 ms | -14.47 us | 0.997 | 1.9% | 1.8% | 4 of 4 | PASS |
| `collections/hash_set/find/16` | 217 ns | 216 ns | +0.302 ns | 1.001 | 0.6% | 1.7% | 4 of 4 | PASS |
| `collections/hash_set/find/256` | 3.038 us | 3.05 us | -12.1 ns | 0.996 | 0.8% | 2.8% | 4 of 4 | PASS |
| `collections/hash_set/find/4096` | 121.3 us | 120.1 us | +1.292 us | 1.011 | 2.1% | 3.9% | 3 of 4 | PASS |
| `collections/hash_set/find/65536` | 2.644 ms | 2.631 ms | +13.3 us | 1.005 | 3.4% | 1.3% | 4 of 4 | PASS |
| `collections/queue/push/16` | 193 ns | 188 ns | +5.12 ns | 1.027 | 2.0% | 2.6% | 4 of 4 | PASS |
| `collections/queue/push/256` | 694 ns | 696 ns | -1.8 ns | 0.997 | 1.9% | 1.0% | 4 of 4 | PASS |
| `collections/queue/push/4096` | 5.556 us | 5.564 us | -8.72 ns | 0.998 | 1.9% | 1.4% | 2 of 3 | PASS |
| `collections/queue/push/65536` |  |  |  |  |  |  |  | UNSTABLE |
| `collections/queue/fill_drain/16` | 29.9 ns | 29.8 ns | +0.0764 ns | 1.003 | 2.1% | 3.4% | 4 of 4 | PASS |
| `collections/queue/fill_drain/256` | 631 ns | 632 ns | -0.477 ns | 0.999 | 1.6% | 2.6% | 3 of 3 | PASS |
| `collections/queue/fill_drain/4096` | 10.27 us | 10.31 us | -37.8 ns | 0.996 | 1.8% | 2.6% | 3 of 3 | PASS |
| `collections/queue/fill_drain/65536` | 159 us | 154.4 us | +4.542 us | 1.029 | 4.4% | 1.7% | 2 of 3 | PASS |
| `collections/queue/push_pop/16` | 62.4 ns | 62.2 ns | +0.211 ns | 1.003 | 1.7% | 1.2% | 4 of 4 | PASS |
| `collections/queue/push_pop/256` | 536 ns | 533 ns | +3.23 ns | 1.006 | 1.5% | 1.4% | 4 of 4 | PASS |
| `collections/queue/push_pop/4096` | 8.57 us | 8.261 us | +309 ns | 1.037 | 2.5% | 2.2% | 3 of 4 | PASS |
| `collections/queue/push_pop/65536` | 136.2 us | 132.8 us | +3.427 us | 1.026 | 1.7% | 3.6% | 3 of 4 | PASS |
| `collections/queue/iterate/16` | 13.5 ns | 13.4 ns | +0.0567 ns | 1.004 | 3.5% | 3.0% | 4 of 4 | PASS |
| `collections/queue/iterate/256` | 167 ns | 166 ns | +1.65 ns | 1.010 | 1.2% | 1.3% | 4 of 4 | PASS |
| `collections/queue/iterate/4096` | 2.11 us | 2.1 us | +9.42 ns | 1.004 | 2.7% | 2.1% | 4 of 4 | PASS |
| `collections/queue/iterate/65536` | 33.04 us | 32.88 us | +164 ns | 1.005 | 3.6% | 1.0% | 4 of 4 | PASS |

### core

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `core/fmt/int/8` | 389 ns | 388 ns | +1.83 ns | 1.005 | 1.9% | 1.4% | 4 of 4 | PASS |
| `core/fmt/int/64` | 2.752 us | 2.737 us | +15.4 ns | 1.006 | 1.6% | 2.9% | 2 of 4 | PASS |
| `core/fmt/int/1024` | 44.01 us | 43.89 us | +129 ns | 1.003 | 2.3% | 1.6% | 3 of 4 | PASS |
| `core/fmt/int/65536` | 2.809 ms | 2.796 ms | +12.95 us | 1.005 | 1.3% | 1.4% | 4 of 4 | PASS |
| `core/fmt/hex/8` | 308 ns | 311 ns | -2.68 ns | 0.991 | 1.1% | 4.4% | 2 of 4 | PASS |
| `core/fmt/hex/64` | 2.381 us | 2.4 us | -18.8 ns | 0.992 | 1.2% | 1.3% | 2 of 4 | PASS |
| `core/fmt/hex/1024` | 38.15 us | 38.38 us | -237 ns | 0.994 | 2.6% | 2.1% | 2 of 4 | PASS |
| `core/fmt/hex/65536` | 2.517 ms | 2.504 ms | +12.98 us | 1.005 | 1.7% | 0.8% | 2 of 4 | PASS |
| `core/fmt/float/8` | 478 ns | 477 ns | +0.179 ns | 1.000 | 1.3% | 1.3% | 4 of 4 | PASS |
| `core/fmt/float/64` | 3.301 us | 3.318 us | -16.3 ns | 0.995 | 1.1% | 0.9% | 4 of 4 | PASS |
| `core/fmt/float/1024` | 54.99 us | 54.59 us | +393 ns | 1.007 | 1.5% | 1.4% | 4 of 4 | PASS |
| `core/fmt/float/65536` | 3.498 ms | 3.51 ms | -12.02 us | 0.997 | 1.5% | 1.7% | 4 of 4 | PASS |
| `core/fmt/str/8` | 25.9 ns | 26.1 ns | -0.241 ns | 0.991 | 1.5% | 1.9% | 4 of 4 | PASS |
| `core/fmt/str/64` | 29.2 ns | 29.9 ns | -0.736 ns | 0.975 | 1.8% | 2.3% | 3 of 4 | PASS |
| `core/fmt/str/1024` | 37.7 ns | 37 ns | +0.765 ns | 1.021 | 4.0% | 4.0% | 1 of 2 | PASS |
| `core/fmt/str/65536` | 1.822 us | 1.826 us | -3.3 ns | 0.998 | 1.9% | 3.0% | 4 of 4 | PASS |
| `core/fmt/line/8` | 1.284 us | 1.256 us | +27.3 ns | 1.022 | 1.3% | 1.5% | 4 of 4 | PASS |
| `core/fmt/line/64` | 10.47 us | 10.09 us | +381 ns | 1.038 | 2.2% | 1.5% | 4 of 4 | PASS |
| `core/fmt/line/1024` | 166.4 us | 161.8 us | +4.597 us | 1.028 | 1.1% | 1.4% | 4 of 4 | PASS |
| `core/fmt/line/65536` | 10.89 ms | 10.39 ms | +504 us | 1.049 | 2.9% | 2.1% | 3 of 4 | PASS |
| `core/hash/str/8` | 24.5 ns | 24.7 ns | -0.269 ns | 0.989 | 3.2% | 1.9% | 4 of 4 | PASS |
| `core/hash/str/64` | 105 ns | 105 ns | -0.41 ns | 0.996 | 1.3% | 2.8% | 4 of 4 | PASS |
| `core/hash/str/1024` | 1.484 us | 1.484 us | -0.0786 ns | 1.000 | 2.6% | 1.7% | 4 of 4 | PASS |
| `core/hash/str/65536` | 94.52 us | 94.01 us | +510 ns | 1.005 | 1.7% | 1.7% | 4 of 4 | PASS |
| `core/hash/bytes/8` | 4.29 ns | 4.28 ns | +0.0099 ns | 1.002 | 3.0% | 3.1% | 4 of 4 | PASS |
| `core/hash/bytes/64` | 48.4 ns | 49.4 ns | -1.09 ns | 0.978 | 1.0% | 1.9% | 4 of 4 | PASS |
| `core/hash/bytes/1024` | 1.444 us | 1.449 us | -4.65 ns | 0.997 | 1.3% | 1.4% | 4 of 4 | PASS |
| `core/hash/bytes/65536` | 96.31 us | 95.5 us | +810 ns | 1.008 | 1.5% | 1.8% | 4 of 4 | PASS |
| `core/hash/u64/8` | 34.7 ns | 34.8 ns | -0.0354 ns | 0.999 | 4.0% | 1.2% | 4 of 4 | PASS |
| `core/hash/u64/64` | 244 ns | 244 ns | -0.621 ns | 0.997 | 1.6% | 2.1% | 4 of 4 | PASS |
| `core/hash/u64/1024` | 3.8 us | 3.787 us | +12.5 ns | 1.003 | 1.5% | 2.5% | 4 of 4 | PASS |
| `core/hash/u64/65536` | 241.4 us | 240.8 us | +560 ns | 1.002 | 1.7% | 2.2% | 4 of 4 | PASS |
| `core/hash/u32/8` | 20.2 ns | 20.8 ns | -0.609 ns | 0.971 | 1.7% | 3.2% | 2 of 3 | PASS |
| `core/hash/u32/64` | 140 ns | 140 ns | -0.641 ns | 0.995 | 2.5% | 1.9% | 4 of 4 | PASS |
| `core/hash/u32/1024` | 2.029 us | 2.014 us | +15.6 ns | 1.008 | 2.6% | 3.2% | 4 of 4 | PASS |
| `core/hash/u32/65536` | 129.5 us | 129.2 us | +258 ns | 1.002 | 1.8% | 1.7% | 4 of 4 | PASS |
| `core/slice/sum/8` | 1.58 ns | 1.59 ns | -0.0155 ns | 0.990 | 1.1% | 1.9% | 4 of 4 | PASS |
| `core/slice/sum/64` | 7 ns | 6.96 ns | +0.0404 ns | 1.006 | 1.8% | 2.0% | 4 of 4 | PASS |
| `core/slice/sum/1024` | 120 ns | 117 ns | +2.22 ns | 1.019 | 4.0% | 3.5% | 2 of 4 | PASS |
| `core/slice/sum/65536` | 8.022 us | 8.072 us | -49.8 ns | 0.994 | 2.1% | 2.9% | 4 of 4 | PASS |
| `core/slice/index/8` | 1.59 ns | 1.59 ns | +0.00294 ns | 1.002 | 2.1% | 1.7% | 4 of 4 | PASS |
| `core/slice/index/64` | 7.11 ns | 7.2 ns | -0.0917 ns | 0.987 | 3.2% | 2.7% | 4 of 4 | PASS |
| `core/slice/index/1024` | 137 ns | 117 ns | +20.5 ns | 1.176 | 1.3% | 1.2% | 2 of 3 | UNSTABLE |
| `core/slice/index/65536` | 8.245 us | 8.65 us | -405 ns | 0.953 | 3.1% | 2.6% | 2 of 3 | PASS |
| `core/slice/iterate/8` | 1.63 ns | 1.62 ns | +0.00936 ns | 1.006 | 2.5% | 1.0% | 3 of 3 | PASS |
| `core/slice/iterate/64` | 8.52 ns | 7.25 ns | +1.27 ns | 1.175 | 3.4% | 2.4% | 2 of 4 | PASS |
| `core/slice/iterate/1024` | 129 ns | 121 ns | +7.69 ns | 1.064 | 5.0% | 1.9% | 2 of 4 | PASS |
| `core/slice/iterate/65536` | 8.195 us | 8.198 us | -2.3 ns | 1.000 | 1.6% | 1.9% | 4 of 4 | PASS |
| `core/slice/fold/8` | 3.55 ns | 3.52 ns | +0.03 ns | 1.009 | 1.5% | 4.2% | 3 of 3 | PASS |
| `core/slice/fold/64` | 34.2 ns | 34 ns | +0.211 ns | 1.006 | 1.8% | 1.8% | 0 of 4 | PASS |
| `core/slice/fold/1024` | 431 ns | 411 ns | +19.9 ns | 1.048 | 3.3% | 3.0% | 2 of 4 | PASS |
| `core/slice/fold/65536` | 24.12 us | 26.16 us | -2.047 us | 0.922 | 1.2% | 2.1% | 2 of 3 | UNSTABLE |
| `core/slice/contains/8` | 3.68 ns | 4.04 ns | -0.359 ns | 0.911 | 3.6% | 3.6% | 3 of 4 | PASS |
| `core/slice/contains/64` | 29.6 ns | 29.6 ns | -0.0663 ns | 0.998 | 4.3% | 1.6% | 2 of 4 | PASS |
| `core/slice/contains/1024` | 401 ns | 436 ns | -35.2 ns | 0.919 | 2.0% | 2.7% | 2 of 4 | PASS |
| `core/slice/contains/65536` | 24.66 us | 23.67 us | +988 ns | 1.042 | 3.6% | 1.9% | 2 of 3 | PASS |
| `core/slice/fill/8` | 1.69 ns | 1.69 ns | -0.00543 ns | 0.997 | 1.2% | 1.3% | 4 of 4 | PASS |
| `core/slice/fill/64` | 6.41 ns | 7.03 ns | -0.621 ns | 0.912 | 4.0% | 4.6% | 2 of 3 | PASS |
| `core/slice/fill/1024` | 103 ns | 103 ns | +0.129 ns | 1.001 | 1.0% | 1.6% | 4 of 4 | PASS |
| `core/slice/fill/65536` | 12.25 us | 12.34 us | -84.1 ns | 0.993 | 2.1% | 4.1% | 4 of 4 | PASS |
| `core/slice/copy/8` | 3.22 ns | 3.24 ns | -0.0209 ns | 0.994 | 1.0% | 2.0% | 4 of 4 | PASS |
| `core/slice/copy/64` | 5.34 ns | 6.3 ns | -0.967 ns | 0.847 | 0.9% | 1.9% | 1 of 1 | PASS |
| `core/slice/copy/1024` | 147 ns | 102 ns | +44.4 ns | 1.434 | 2.3% | 4.3% | 3 of 4 | UNSTABLE |
| `core/slice/copy/65536` | 13.66 us | 13.87 us | -208 ns | 0.985 | 3.9% | 2.5% | 4 of 4 | PASS |
| `core/slice/eq/8` | 5.54 ns | 5.59 ns | -0.0497 ns | 0.991 | 2.7% | 2.3% | 4 of 4 | PASS |
| `core/slice/eq/64` | 37.4 ns | 38.6 ns | -1.13 ns | 0.971 | 1.4% | 2.5% | 2 of 4 | PASS |
| `core/slice/eq/1024` | 602 ns | 605 ns | -3.42 ns | 0.994 | 2.9% | 1.6% | 2 of 4 | PASS |
| `core/slice/eq/65536` | 37.14 us | 37.17 us | -34 ns | 0.999 | 1.2% | 1.6% | 4 of 4 | PASS |
| `core/str/eq/8` | 3.56 ns | 3.56 ns | +0.00109 ns | 1.000 | 3.3% | 2.1% | 4 of 4 | PASS |
| `core/str/eq/64` | 5 ns | 5.01 ns | -0.0163 ns | 0.997 | 1.7% | 1.0% | 4 of 4 | PASS |
| `core/str/eq/1024` | 34.9 ns | 35.1 ns | -0.195 ns | 0.994 | 1.1% | 1.6% | 4 of 4 | PASS |
| `core/str/eq/65536` | 3.131 us | 3.139 us | -7.98 ns | 0.997 | 1.8% | 1.3% | 4 of 4 | PASS |
| `core/str/cmp/8` | 3.93 ns | 3.93 ns | +0.00278 ns | 1.001 | 1.5% | 1.3% | 4 of 4 | PASS |
| `core/str/cmp/64` | 5.43 ns | 5.41 ns | +0.0208 ns | 1.004 | 0.7% | 1.0% | 4 of 4 | PASS |
| `core/str/cmp/1024` | 34.3 ns | 34.9 ns | -0.542 ns | 0.984 | 2.1% | 1.7% | 3 of 4 | PASS |
| `core/str/cmp/65536` | 3.149 us | 3.148 us | +1.13 ns | 1.000 | 1.8% | 2.1% | 2 of 2 | PASS |
| `core/str/split/8` | 21.8 ns | 22.6 ns | -0.739 ns | 0.967 | 1.2% | 1.7% | 3 of 4 | PASS |
| `core/str/split/64` | 175 ns | 179 ns | -4.06 ns | 0.977 | 1.8% | 2.0% | 4 of 4 | PASS |
| `core/str/split/1024` | 2.724 us | 2.779 us | -54.5 ns | 0.980 | 1.7% | 2.3% | 3 of 4 | PASS |
| `core/str/split/65536` | 176.9 us | 180.6 us | -3.705 us | 0.979 | 2.9% | 1.2% | 3 of 4 | PASS |
| `core/str/chars/8` | 30.7 ns | 30.6 ns | +0.111 ns | 1.004 | 1.1% | 1.3% | 4 of 4 | PASS |
| `core/str/chars/64` | 154 ns | 157 ns | -2.56 ns | 0.984 | 2.1% | 4.4% | 4 of 4 | PASS |
| `core/str/chars/1024` | 2.223 us | 2.216 us | +7.26 ns | 1.003 | 1.0% | 1.5% | 4 of 4 | PASS |
| `core/str/chars/65536` | 178.4 us | 180.3 us | -1.948 us | 0.989 | 1.8% | 1.2% | 4 of 4 | PASS |
| `core/str/parse/8` | 415 ns | 415 ns | +0.744 ns | 1.002 | 1.2% | 2.0% | 4 of 4 | PASS |
| `core/str/parse/64` | 3.305 us | 3.28 us | +24.6 ns | 1.007 | 0.6% | 0.9% | 4 of 4 | PASS |
| `core/str/parse/1024` | 52.66 us | 52.43 us | +227 ns | 1.004 | 0.8% | 2.0% | 4 of 4 | PASS |
| `core/str/parse/65536` | 3.376 ms | 3.376 ms | -615 ns | 1.000 | 2.6% | 2.4% | 4 of 4 | PASS |

### fs

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `fs/file/write/4096` | 210.3 us | 211.9 us | -1.616 us | 0.992 | 3.9% | 3.0% | 3 of 3 | PASS |
| `fs/file/write/65536` | 3.191 ms | 3.258 ms | -66.3 us | 0.980 | 2.9% | 4.2% | 2 of 2 | PASS |
| `fs/file/write/1048576` | 3.5 ms | 3.426 ms | +73.6 us | 1.021 | 4.0% | 2.1% | 2 of 2 | PASS |
| `fs/file/read/4096` | 59.13 us | 59.28 us | -142 ns | 0.998 | 1.4% | 1.4% | 4 of 4 | PASS |
| `fs/file/read/65536` | 73.85 us | 73.47 us | +386 ns | 1.005 | 1.7% | 1.1% | 3 of 3 | PASS |
| `fs/file/read/1048576` | 1.271 ms | 1.189 ms | +82.3 us | 1.069 | 2.5% | 4.8% | 1 of 2 | UNSTABLE |
| `fs/file/read_chunks/4096` | 4.207 us | 4.188 us | +19.3 ns | 1.005 | 1.0% | 1.4% | 4 of 4 | PASS |
| `fs/file/read_chunks/65536` | 35.49 us | 35.24 us | +242 ns | 1.007 | 3.7% | 1.9% | 4 of 4 | PASS |
| `fs/file/read_chunks/1048576` | 535.6 us | 536.6 us | -975 ns | 0.998 | 1.8% | 2.7% | 4 of 4 | PASS |
| `fs/file/metadata` | 63.62 us | 63.24 us | +379 ns | 1.006 | 4.1% | 1.0% | 4 of 4 | PASS |
| `fs/file/create_remove` | 277 us | 276.3 us | +676 ns | 1.002 | 4.0% | 3.2% | 3 of 3 | PASS |
| `fs/path/push/2` | 89.4 ns | 89.5 ns | -0.156 ns | 0.998 | 1.6% | 2.1% | 4 of 4 | PASS |
| `fs/path/push/4` | 219 ns | 215 ns | +3.77 ns | 1.018 | 3.3% | 1.1% | 3 of 4 | PASS |
| `fs/path/push/8` | 416 ns | 411 ns | +5.03 ns | 1.012 | 2.3% | 1.6% | 3 of 4 | PASS |
| `fs/path/push/16` | 837 ns | 825 ns | +11.4 ns | 1.014 | 2.5% | 1.3% | 2 of 4 | PASS |
| `fs/path/join/2` | 326 ns | 326 ns | +0.435 ns | 1.001 | 3.2% | 1.6% | 4 of 4 | PASS |
| `fs/path/join/4` | 1.135 us | 1.143 us | -8.23 ns | 0.993 | 1.1% | 0.9% | 2 of 4 | PASS |
| `fs/path/join/8` | 3.413 us | 3.488 us | -74.9 ns | 0.979 | 1.1% | 2.6% | 3 of 4 | PASS |
| `fs/path/join/16` | 10.96 us | 11.41 us | -451 ns | 0.960 | 2.0% | 1.6% | 2 of 4 | PASS |
| `fs/path/parents/2` | 130 ns | 129 ns | +1.54 ns | 1.012 | 1.7% | 1.4% | 4 of 4 | PASS |
| `fs/path/parents/4` | 275 ns | 269 ns | +5.77 ns | 1.021 | 1.8% | 1.4% | 4 of 4 | PASS |
| `fs/path/parents/8` | 524 ns | 520 ns | +3.38 ns | 1.006 | 2.3% | 0.9% | 4 of 4 | PASS |
| `fs/path/parents/16` | 1.027 us | 1.021 us | +5.8 ns | 1.006 | 1.7% | 0.8% | 4 of 4 | PASS |
| `fs/path/parts/2` | 214 ns | 213 ns | +1.24 ns | 1.006 | 1.4% | 3.0% | 4 of 4 | PASS |
| `fs/path/parts/4` | 215 ns | 213 ns | +2.33 ns | 1.011 | 0.9% | 1.3% | 4 of 4 | PASS |
| `fs/path/parts/8` | 214 ns | 213 ns | +1.79 ns | 1.008 | 1.5% | 3.7% | 4 of 4 | PASS |
| `fs/path/parts/16` | 214 ns | 213 ns | +1.44 ns | 1.007 | 1.5% | 0.8% | 4 of 4 | PASS |

### io

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `io/buf_writer/write/8` | 442.3 us | 443.3 us | -1.007 us | 0.998 | 1.4% | 1.1% | 4 of 4 | PASS |
| `io/buf_writer/write/64` | 75.5 us | 74.61 us | +891 ns | 1.012 | 2.6% | 2.0% | 3 of 4 | PASS |
| `io/buf_writer/write/512` | 17.74 us | 16.94 us | +797 ns | 1.047 | 4.9% | 4.6% | 1 of 2 | PASS |
| `io/buf_writer/write/4096` | 8.806 us | 8.821 us | -15.2 ns | 0.998 | 1.5% | 2.2% | 2 of 2 | PASS |
| `io/vec/write/8` | 80.14 us | 78.95 us | +1.189 us | 1.015 | 1.6% | 0.9% | 2 of 4 | PASS |
| `io/vec/write/64` |  |  |  |  |  |  |  | UNSTABLE |
| `io/vec/write/512` | 7.433 us | 7.55 us | -117 ns | 0.985 | 3.7% | 2.7% | 3 of 3 | PASS |
| `io/vec/write/4096` | 5.99 us | 5.996 us | -6.45 ns | 0.999 | 4.7% | 4.8% | 1 of 4 | PASS |
| `io/buf_reader/read/8` | 378.4 us | 371.4 us | +7.03 us | 1.019 | 2.0% | 1.0% | 3 of 4 | PASS |
| `io/buf_reader/read/64` | 58.25 us | 57.35 us | +902 ns | 1.016 | 3.0% | 3.1% | 3 of 4 | PASS |
| `io/buf_reader/read/512` | 13.03 us | 12.77 us | +266 ns | 1.021 | 2.7% | 1.9% | 3 of 4 | PASS |
| `io/buf_reader/read/4096` | 7.621 us | 7.527 us | +94.1 ns | 1.012 | 2.3% | 1.6% | 4 of 4 | PASS |
| `io/buf_reader/read_line/16` | 288 us | 287.1 us | +904 ns | 1.003 | 1.4% | 2.2% | 4 of 4 | PASS |
| `io/buf_reader/read_line/64` | 86.33 us | 87.16 us | -823 ns | 0.991 | 2.8% | 1.7% | 3 of 3 | PASS |
| `io/buf_reader/read_line/256` | 32.57 us | 32.93 us | -363 ns | 0.989 | 4.9% | 4.5% | 4 of 6 | PASS |
| `io/buf_reader/read_line/1024` | 23.12 us | 22.97 us | +151 ns | 1.007 | 2.8% | 0.9% | 4 of 4 | PASS |
| `io/null/write_line` | 219 ns | 219 ns | -0.392 ns | 0.998 | 1.6% | 1.0% | 4 of 4 | PASS |
| `io/null/print_lines/1` | 922 ns | 914 ns | +8.22 ns | 1.009 | 1.5% | 1.3% | 4 of 4 | PASS |
| `io/null/print_lines/16` | 3.551 us | 3.639 us | -88.4 ns | 0.976 | 2.4% | 1.8% | 3 of 4 | PASS |
| `io/null/print_lines/256` | 43.94 us | 44.89 us | -950 ns | 0.979 | 1.9% | 2.9% | 4 of 4 | PASS |
| `io/null/print_lines/4096` | 765.4 us | 709.3 us | +56.1 us | 1.079 | 1.7% | 1.4% | 3 of 4 | UNSTABLE |

### log

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `log/filtered_out` | 9.98 ns | 10 ns | -0.0496 ns | 0.995 | 2.8% | 1.3% | 4 of 4 | PASS |
| `log/emit/str` | 37.5 ns | 37.5 ns | +0.0796 ns | 1.002 | 0.8% | 1.3% | 4 of 4 | PASS |
| `log/emit/fmt` | 153 ns | 149 ns | +3.24 ns | 1.022 | 0.7% | 1.1% | 4 of 4 | PASS |
| `log/emit/file` | 532 ns | 524 ns | +7.81 ns | 1.015 | 1.6% | 1.7% | 4 of 4 | PASS |

### serde

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `serde/json/serialize_ints/64` | 594 ns | 603 ns | -8.79 ns | 0.985 | 1.8% | 1.6% | 4 of 4 | PASS |
| `serde/json/serialize_ints/4096` | 23.58 us | 23.4 us | +173 ns | 1.007 | 2.4% | 1.7% | 4 of 4 | PASS |
| `serde/json/serialize_ints/262144` | 1.478 ms | 1.464 ms | +13.8 us | 1.009 | 1.1% | 1.9% | 3 of 3 | PASS |
| `serde/json/parse_ints/64` | 813 ns | 818 ns | -5.4 ns | 0.993 | 1.5% | 1.5% | 4 of 4 | PASS |
| `serde/json/parse_ints/4096` | 50.13 us | 49.82 us | +310 ns | 1.006 | 2.9% | 1.2% | 4 of 4 | PASS |
| `serde/json/parse_ints/262144` | 3.26 ms | 3.295 ms | -34.91 us | 0.989 | 3.0% | 3.1% | 3 of 3 | PASS |
| `serde/json/serialize_floats/64` | 505 ns | 510 ns | -5.27 ns | 0.990 | 4.4% | 1.5% | 4 of 4 | PASS |
| `serde/json/serialize_floats/4096` | 18.48 us | 18.6 us | -121 ns | 0.993 | 2.1% | 2.0% | 4 of 4 | PASS |
| `serde/json/serialize_floats/262144` | 1.125 ms | 1.303 ms | -178.3 us | 0.863 | 2.0% | 2.3% | 2 of 3 | UNSTABLE |
| `serde/json/parse_floats/64` | 520 ns | 521 ns | -1.15 ns | 0.998 | 1.3% | 1.3% | 4 of 4 | PASS |
| `serde/json/parse_floats/4096` | 33.37 us | 33.09 us | +280 ns | 1.008 | 3.1% | 1.9% | 4 of 4 | PASS |
| `serde/json/parse_floats/262144` | 2.168 ms | 2.105 ms | +62.21 us | 1.030 | 5.0% | 2.8% | 3 of 4 | PASS |
| `serde/json/serialize_strings/64` | 654 ns | 658 ns | -3.54 ns | 0.995 | 1.5% | 3.2% | 4 of 4 | PASS |
| `serde/json/serialize_strings/4096` | 18.61 us | 18.92 us | -309 ns | 0.984 | 1.1% | 1.7% | 3 of 4 | PASS |
| `serde/json/serialize_strings/262144` |  |  |  |  |  |  |  | UNSTABLE |
| `serde/json/parse_strings/64` | 1.062 us | 1.036 us | +25.8 ns | 1.025 | 4.5% | 0.7% | 4 of 4 | PASS |
| `serde/json/parse_strings/4096` | 49.03 us | 51.01 us | -1.978 us | 0.961 | 3.0% | 3.3% | 3 of 4 | PASS |
| `serde/json/parse_strings/262144` | 3.437 ms | 3.431 ms | +6.622 us | 1.002 | 1.2% | 2.6% | 3 of 3 | PASS |
| `serde/json/serialize_rows/64` | 701 ns | 708 ns | -7.12 ns | 0.990 | 0.7% | 1.2% | 4 of 4 | PASS |
| `serde/json/serialize_rows/4096` | 23.52 us | 23.32 us | +201 ns | 1.009 | 4.9% | 2.6% | 4 of 4 | PASS |
| `serde/json/serialize_rows/262144` | 1.412 ms | 1.513 ms | -100.3 us | 0.934 | 1.8% | 4.8% | 3 of 9 | UNSTABLE |
| `serde/json/parse_rows/64` | 1.13 us | 1.129 us | +0.435 ns | 1.000 | 1.8% | 1.2% | 4 of 4 | PASS |
| `serde/json/parse_rows/4096` | 59.03 us | 59 us | +32 ns | 1.001 | 1.8% | 2.1% | 4 of 4 | PASS |
| `serde/json/parse_rows/262144` | 3.872 ms | 3.928 ms | -56.27 us | 0.986 | 3.3% | 3.7% | 4 of 4 | PASS |
| `serde/json/serialize_dict/64` | 740 ns | 741 ns | -1.45 ns | 0.998 | 2.2% | 1.3% | 4 of 4 | PASS |
| `serde/json/serialize_dict/4096` | 24.37 us | 24.52 us | -156 ns | 0.994 | 2.6% | 2.2% | 4 of 4 | PASS |
| `serde/json/serialize_dict/262144` |  |  |  |  |  |  |  | UNSTABLE |
| `serde/json/parse_dict/64` | 1.262 us | 1.253 us | +9.78 ns | 1.008 | 1.3% | 0.8% | 4 of 4 | PASS |
| `serde/json/parse_dict/4096` | 77.76 us | 77.79 us | -26.7 ns | 1.000 | 1.4% | 2.5% | 4 of 4 | PASS |
| `serde/json/parse_dict/262144` | 6.297 ms | 6.302 ms | -4.913 us | 0.999 | 1.0% | 0.7% | 4 of 4 | PASS |

### sync

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `sync/arc/clone_drop/threads:1` | 17.5 ns | 18 ns | -0.498 ns | 0.972 | 3.0% | 2.1% | 4 of 4 | PASS |
| `sync/arc/clone_drop/threads:4` | 124 ns | 125 ns | -1.23 ns | 0.990 | 1.9% | 1.7% | 0 of 4 | PASS |
| `sync/arc/new_drop/threads:1` | 51 ns | 51 ns | +0.00979 ns | 1.000 | 1.8% | 2.4% | 4 of 4 | PASS |
| `sync/arc/new_drop/threads:4` | 50.4 ns | 50.5 ns | -0.0876 ns | 0.998 | 1.5% | 2.0% | 4 of 4 | PASS |
| `sync/arc/deref/threads:1` | 0.458 ns | 0.376 ns | +0.0819 ns | 1.218 | 2.1% | 1.9% | 2 of 3 | PASS |
| `sync/arc/deref/threads:4` | 0.371 ns | 0.369 ns | +0.00233 ns | 1.006 | 1.4% | 2.5% | 2 of 2 | UNSTABLE |
| `sync/atomic/fetch_add/threads:1` | 9.24 ns | 9.12 ns | +0.121 ns | 1.013 | 2.1% | 1.8% | 4 of 4 | PASS |
| `sync/atomic/fetch_add/threads:4` | 74.3 ns | 68.3 ns | +6.05 ns | 1.089 | 2.4% | 3.1% | 3 of 4 | PASS |
| `sync/atomic/compare_exchange/threads:1` | 12.1 ns | 12.1 ns | +0.0258 ns | 1.002 | 2.1% | 1.3% | 4 of 4 | PASS |
| `sync/atomic/compare_exchange/threads:4` | 120 ns | 115 ns | +5.29 ns | 1.046 | 3.0% | 4.5% | 3 of 4 | PASS |
| `sync/atomic/load/threads:1` | 0.425 ns | 0.437 ns | -0.0116 ns | 0.973 | 3.2% | 1.9% | 3 of 4 | PASS |
| `sync/atomic/load/threads:4` | 0.372 ns | 0.466 ns | -0.0935 ns | 0.799 | 0.7% | 3.7% | 1 of 1 | UNSTABLE |
| `sync/atomic/store/threads:1` | 6.32 ns | 6.33 ns | -0.0129 ns | 0.998 | 1.0% | 0.6% | 4 of 4 | PASS |
| `sync/atomic/store/threads:4` | 56.3 ns | 55.7 ns | +0.673 ns | 1.012 | 3.0% | 3.8% | 4 of 4 | PASS |
| `sync/mpmc/send_recv` | 20.6 ns | 20.5 ns | +0.0879 ns | 1.004 | 1.8% | 1.2% | 4 of 4 | PASS |
| `sync/mpmc/producer_consumer/threads:2` | 136 ns | 136 ns | +0.319 ns | 1.002 | 4.9% | 4.9% | 2 of 4 | PASS |
| `sync/mpmc/producer_consumer/threads:4` |  |  |  |  |  |  |  | UNSTABLE |
| `sync/mutex/lock/threads:1` | 19.6 ns | 19.5 ns | +0.119 ns | 1.006 | 2.5% | 2.3% | 4 of 4 | PASS |
| `sync/mutex/lock/threads:4` |  |  |  |  |  |  |  | UNSTABLE |
| `sync/mutex/try_lock/threads:1` | 21.1 ns | 21.4 ns | -0.307 ns | 0.986 | 3.4% | 1.3% | 3 of 4 | PASS |
| `sync/mutex/try_lock/threads:4` | 191 ns | 214 ns | -23.2 ns | 0.892 | 4.9% | 3.2% | 1 of 2 | UNSTABLE |
| `sync/ringbuf/push_pop/threads:1` | 20.7 ns | 20.9 ns | -0.201 ns | 0.990 | 3.7% | 3.6% | 4 of 4 | PASS |
| `sync/ringbuf/push_pop/threads:4` | 942 ns | 874 ns | +68.2 ns | 1.078 | 1.7% | 4.0% | 2 of 3 | UNSTABLE |
| `sync/ringbuf/fill_drain` | 41.63 us | 41.69 us | -61.2 ns | 0.999 | 2.3% | 2.7% | 4 of 4 | PASS |
| `sync/ringbuf/full_empty` | 4.45 ns | 4.42 ns | +0.0241 ns | 1.005 | 1.0% | 1.5% | 4 of 4 | PASS |

### thread

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `thread/spawn_join/1/real_time` |  |  |  |  |  |  |  | UNSTABLE |
| `thread/spawn_join/2/real_time` |  |  |  |  |  |  |  | UNSTABLE |
| `thread/spawn_join/4/real_time` |  |  |  |  |  |  |  | UNSTABLE |
| `thread/spawn_join/8/real_time` |  |  |  |  |  |  |  | UNSTABLE |
| `thread/scope/1/real_time` |  |  |  |  |  |  |  | UNSTABLE |
| `thread/scope/2/real_time` |  |  |  |  |  |  |  | UNSTABLE |
| `thread/scope/4/real_time` |  |  |  |  |  |  |  | UNSTABLE |
| `thread/scope/8/real_time` |  |  |  |  |  |  |  | UNSTABLE |
| `thread/current_id` | 0.741 ns | 0.741 ns | -0.000742 ns | 0.999 | 3.0% | 2.2% | 4 of 4 | PASS |
| `thread/yield_now` | 105 ns | 107 ns | -1.47 ns | 0.986 | 2.2% | 4.4% | 4 of 4 | PASS |

### time

| Benchmark | ib-bench | ib-bench-upstream | delta | ratio | CV | CV | Pairs within | Verdict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `time/instant/now` | 39.6 ns | 39.4 ns | +0.165 ns | 1.004 | 1.6% | 1.2% | 4 of 4 | PASS |
| `time/instant/elapsed` | 40.4 ns | 40.4 ns | +0.0675 ns | 1.002 | 0.9% | 1.5% | 4 of 4 | PASS |
| `time/systime/now` | 36.2 ns | 35.5 ns | +0.689 ns | 1.019 | 1.8% | 1.5% | 3 of 4 | PASS |
| `time/datetime/from_utc` | 68.2 ns | 68.2 ns | -0.0298 ns | 1.000 | 1.1% | 2.1% | 4 of 4 | PASS |
| `time/datetime/from_local` | 78.8 ns | 80.2 ns | -1.38 ns | 0.983 | 0.7% | 3.4% | 4 of 4 | PASS |
| `time/datetime/format` | 269 ns | 266 ns | +3.76 ns | 1.014 | 2.1% | 2.0% | 4 of 4 | PASS |
| `time/duration/format` | 57.7 ns | 57.5 ns | +0.211 ns | 1.004 | 0.9% | 2.1% | 4 of 4 | PASS |

