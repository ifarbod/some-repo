// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// Nothing, of a chosen size, in front of the code of a benchmark program.
//
// How long a loop takes depends on where it is. A processor keeps what it knows about code by address, the
// decoded instructions and the history of the branches among it, and the same instructions 16 bytes further on
// can take almost twice as long: docs/BENCHMARKING.md has the numbers. A benchmark program is therefore built
// four times: as `ib-bench`, and as `ib-bench-pad16`, `ib-bench-pad32` and `ib-bench-pad48`, which are the same
// object files and the same library with that many bytes in front. This file is the first one that is linked,
// and all that it adds to the code is IB_BENCH_PAD bytes that nothing runs.
//
// Functions are aligned to 16 bytes and a cache line is 64 bytes long, so the four programs are the four places
// that a function can have in a cache line. The comparison with upstream runs all of them, and
// tools/bench/compare builds `ib-bench-upstream` the same four times.

#if defined(IB_BENCH_PAD) && IB_BENCH_PAD > 0
#if defined(__clang__) || defined(__GNUC__)
#define IB_BENCH_PAD_TEXT_(n) #n
#define IB_BENCH_PAD_TEXT(n) IB_BENCH_PAD_TEXT_(n)

// NOLINTNEXTLINE(hicpp-no-assembler)
asm(".text\n.skip " IB_BENCH_PAD_TEXT(IB_BENCH_PAD) ", 0xcc\n");
#else
#error "IB_BENCH_PAD needs a compiler that takes assembly outside of a function: clang or GCC"
#endif
#endif
