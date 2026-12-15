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

#include "ib/bench/cli.hpp"
#include "ib/bench/csv_reporter.hpp"
#include "ib/bench/json_reporter.hpp"
#include "ib/bench/registry.hpp"
#include "ib/bench/reporter.hpp"
#include "ib/bench/runner.hpp"
#include "ib/bench/state.hpp"

#if COMPILER(MSVC) && !COMPILER(CLANG)
#include <intrin.h>  // _ReadWriteBarrier
#endif

namespace ib::bench
{

// The version the reports state: the upstream release the port follows, marked as the ib port.
auto version() -> Str;

// Runs the benchmarks that are registered with the process, as the command line asks. Returns the exit code
// for `main`: 0, or 1 when the command line or the output file is no good.
auto run(i32 argc, const char* argv[]) -> i32;

// Runs what `options` selects from `registry`, or lists it, and reports to `out` in the format the options name,
// and to the file they name if any. The context that precedes a console or CSV report goes to `err`, as do the
// remarks about the selection. `context` says what the report tells about the machine and the run; the lines
// from the options are added to it. `ColorMode::Auto` is for the caller to settle, who knows where `out` leads:
// here it means no colors. Returns how many instances were selected, or what is wrong with the output file.
auto run_specified_benchmarks(const Options& options, const Registry& registry, Context context, Sink out, Sink err)
    -> Result<usize, String>;

// The same with reporters of the caller's instead of the ones the options name: `display_reporter` gets what is
// shown, the list of names included, and `file_reporter`, which may be null, what is written. Only the remarks
// about the selection are written here, to `err`.
auto run_specified_benchmarks(const Options& options, const Registry& registry, Context context,
    Dyn<Reporter> display_reporter, Reporter::Impl* file_reporter, Sink err) -> usize;

// Runs `benchmarks` one after the other and hands the results to the reporters. `context` is what the report
// says about the run as a whole, the width of its name column is filled in here. `file_reporter` may be null.
void run_benchmarks(Slice<const Instance> benchmarks, const RunOptions& opts, Context context,
    Dyn<Reporter> display_reporter, Reporter::Impl* file_reporter);

namespace detail
{

// Stores the pointer into a volatile global. A volatile store cannot be elided, so neither can whatever computed
// the pointer. Defined out of line, where the caller's optimizer cannot look.
void use_char_pointer(const volatile char* ptr);

// whether a value of type T can be an output operand of an inline assembly statement: it has to be something
// that can be stored into
template <typename T>
concept asm_output_ = __is_array(T) || __is_assignable(T&, const T&) || __is_assignable(T&, T&&);

// whether a value of type T fits in a register
template <typename T>
concept asm_register_ = __is_trivially_copyable(T) && sizeof(T) <= sizeof(void*);

}  // namespace detail

// MARK: optimizer barriers

// `do_not_optimize(value)` makes the compiler treat `value` as used, and as possibly changed, by code it cannot
// see. The computation that produced the value therefore has to happen, and what follows cannot assume the value.
// It costs no instruction where inline assembly is available.
//
// `clobber_memory()` makes the compiler assume that all memory was read and written by code it cannot see, so
// stores that are pending have to be done.

#if (COMPILER(GCC) || COMPILER(CLANG)) && !OS(EMSCRIPTEN)

// An empty assembly statement that names the value as an operand. clang takes "register or memory" for
// everything. GCC wants memory for what does not fit in a register, and neither accepts as an output a value
// that cannot be stored into (a const object, a struct with a const or reference member).

template <typename T>
IB_BENCH_ALWAYS_INLINE inline void do_not_optimize(T& value)
{
#if COMPILER(CLANG)
    if constexpr (detail::asm_output_<T>)
    {
        asm volatile("" : "+r,m"(value) : : "memory");
    }
    else
    {
        asm volatile("" : : "r,m"(value) : "memory");
    }
#else
    if constexpr (detail::asm_output_<T> && detail::asm_register_<T>)
    {
        asm volatile("" : "+m,r"(value) : : "memory");
    }
    else if constexpr (detail::asm_output_<T>)
    {
        asm volatile("" : "+m"(value) : : "memory");
    }
    else if constexpr (detail::asm_register_<T>)
    {
        asm volatile("" : : "r,m"(value) : "memory");
    }
    else
    {
        asm volatile("" : : "m"(value) : "memory");
    }
#endif
}

template <typename T>
IB_BENCH_ALWAYS_INLINE inline void do_not_optimize(T&& value)
{
#if COMPILER(CLANG)
    if constexpr (detail::asm_output_<T>)
    {
        asm volatile("" : "+r,m"(value) : : "memory");
    }
    else
    {
        asm volatile("" : : "r,m"(value) : "memory");
    }
#else
    if constexpr (detail::asm_output_<T> && detail::asm_register_<T>)
    {
        asm volatile("" : "+m,r"(value) : : "memory");
    }
    else if constexpr (detail::asm_output_<T>)
    {
        asm volatile("" : "+m"(value) : : "memory");
    }
    else if constexpr (detail::asm_register_<T>)
    {
        asm volatile("" : : "r,m"(value) : "memory");
    }
    else
    {
        asm volatile("" : : "m"(value) : "memory");
    }
#endif
}

IB_BENCH_ALWAYS_INLINE inline void clobber_memory()
{
    asm volatile("" : : : "memory");
}

#elif COMPILER(MSVC)

// MSVC has no inline assembly on x64. The address of the value escapes into a volatile global through a call the
// optimizer cannot see into, and `_ReadWriteBarrier` makes it assume that global memory changed.

template <typename T>
IB_BENCH_ALWAYS_INLINE void do_not_optimize(T& value)
{
    detail::use_char_pointer(&reinterpret_cast<const volatile char&>(value));
    _ReadWriteBarrier();
}

template <typename T>
IB_BENCH_ALWAYS_INLINE void do_not_optimize(T&& value)
{
    detail::use_char_pointer(&reinterpret_cast<const volatile char&>(value));
    _ReadWriteBarrier();
}

IB_BENCH_ALWAYS_INLINE void clobber_memory()
{
    _ReadWriteBarrier();
}

#else

// no inline assembly (wasm): the address of the value escapes through an out-of-line call

template <typename T>
IB_BENCH_ALWAYS_INLINE inline void do_not_optimize(T& value)
{
    detail::use_char_pointer(&reinterpret_cast<const volatile char&>(value));
}

template <typename T>
IB_BENCH_ALWAYS_INLINE inline void do_not_optimize(T&& value)
{
    detail::use_char_pointer(&reinterpret_cast<const volatile char&>(value));
}

IB_BENCH_ALWAYS_INLINE inline void clobber_memory()
{
#if COMPILER(GCC) || COMPILER(CLANG)
    // a fence for the compiler only: no instruction, but nothing is moved across it
    __atomic_signal_fence(4);
#endif
}

#endif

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
