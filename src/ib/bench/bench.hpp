// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's include/benchmark/benchmark.h to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

// ib::bench is a micro-benchmarking library, a port of Google Benchmark onto the ib standard library.
//
// A benchmark is a function that takes a `State&` and runs the code it measures in the state's loop:
//
//   static void vec_push(ib::bench::State& state)
//   {
//       for (auto _ : state)
//       {
//           auto v = ib::Vec<int>{};
//           v.push(1);
//           ib::bench::do_not_optimize(v);
//       }
//   }
//   BENCHMARK(vec_push);

#include "ib/bench/registry.hpp"
#include "ib/bench/state.hpp"

namespace ib::bench
{

// The version the reports state: the upstream release the port follows, marked as the ib port.
auto version() -> Str;

}  // namespace ib::bench
