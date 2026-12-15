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

// Runs the benchmarks that are registered with the process, as the command line asks. Returns the exit code
// for `main`.
auto run(i32 argc, const char* argv[]) -> i32;

// The base of benchmarks that share set-up and tear-down. `BENCHMARK_F` makes one object per registered
// benchmark and calls `set_up`, the benchmark body and `tear_down` on it for every run. The object lives as long
// as the process, so what one run leaves in its members the next run finds. A fixture replaces `set_up` and
// `tear_down` by declaring its own; they are not virtual.
struct Fixture
{
    void set_up(State&) {}

    void tear_down(State&) {}
};

}  // namespace ib::bench

// MARK: registration macros

// NOLINTBEGIN(cppcoreguidelines-macro-usage)

#define IB_BENCH_CONCAT2(a, b) a##b
#define IB_BENCH_CONCAT(a, b) IB_BENCH_CONCAT2(a, b)

// A registration is a static reference to the `Benchmark` it made. One registration per line of a translation
// unit is enough to tell the references apart.
#define IB_BENCH_DECLARE \
    [[maybe_unused]]     \
    static ::ib::bench::Benchmark& IB_BENCH_CONCAT(ib_bench_registration_, __LINE__)

// Registers the function `fn` under its own name. The macro yields the `Benchmark`, so options chain:
//   BENCHMARK(vec_push).range(8, 8 << 10);
#define BENCHMARK(...) \
    IB_BENCH_DECLARE = ::ib::bench::register_benchmark(#__VA_ARGS__, static_cast<::ib::bench::Fun>(__VA_ARGS__))

// Registers `func` under "func/test_case_name" and passes the extra arguments to it on every run:
//   static void find(State& state, usize len, char needle);
//   BENCHMARK_CAPTURE(find, short_miss, 16, 'x');
#define BENCHMARK_CAPTURE(func, test_case_name, ...)    \
    IB_BENCH_DECLARE = ::ib::bench::register_benchmark( \
        #func "/" #test_case_name, [](::ib::bench::State& st) { func(st, __VA_ARGS__); })

// Registers `func` under "func/test_case_name".
#define BENCHMARK_NAMED(func, test_case_name) \
    IB_BENCH_DECLARE = ::ib::bench::register_benchmark(#func "/" #test_case_name, static_cast<::ib::bench::Fun>(func))

// Registers an instantiation of the function template `n` under "n<args>".
#define BENCHMARK_TEMPLATE(n, ...) \
    IB_BENCH_DECLARE =             \
        ::ib::bench::register_benchmark(#n "<" #__VA_ARGS__ ">", static_cast<::ib::bench::Fun>(n<__VA_ARGS__>))

#define IB_BENCH_FIXTURE_NAME(BaseClass, Method) BaseClass##_##Method##_Benchmark

#define IB_BENCH_DECLARE_F(BaseClass, Method)                                  \
    struct IB_BENCH_FIXTURE_NAME(BaseClass, Method) : public BaseClass         \
    {                                                                          \
        void benchmark_case(::ib::bench::State& st);                           \
                                                                               \
        static void run(::ib::bench::State& st)                                \
        {                                                                      \
            static auto instance = IB_BENCH_FIXTURE_NAME(BaseClass, Method){}; \
            instance.set_up(st);                                               \
            instance.benchmark_case(st);                                       \
            instance.tear_down(st);                                            \
        }                                                                      \
    };

// Defines a benchmark of the fixture `BaseClass` without registering it, `BENCHMARK_REGISTER_F` does that.
#define BENCHMARK_DEFINE_F(BaseClass, Method) \
    IB_BENCH_DECLARE_F(BaseClass, Method)     \
    void IB_BENCH_FIXTURE_NAME(BaseClass, Method)::benchmark_case

// Registers a benchmark that `BENCHMARK_DEFINE_F` defined, under "BaseClass/Method".
#define BENCHMARK_REGISTER_F(BaseClass, Method) \
    IB_BENCH_DECLARE =                          \
        ::ib::bench::register_benchmark(#BaseClass "/" #Method, &IB_BENCH_FIXTURE_NAME(BaseClass, Method)::run)

// Defines and registers a benchmark of the fixture `BaseClass`. The body follows the macro:
//   BENCHMARK_F(MapFixture, lookup)(ib::bench::State& state) { ... }
#define BENCHMARK_F(BaseClass, Method)       \
    IB_BENCH_DECLARE_F(BaseClass, Method)    \
    BENCHMARK_REGISTER_F(BaseClass, Method); \
    void IB_BENCH_FIXTURE_NAME(BaseClass, Method)::benchmark_case

// NOLINTEND(cppcoreguidelines-macro-usage)
