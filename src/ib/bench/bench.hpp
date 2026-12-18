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

}  // namespace detail

// MARK: optimizer barriers

// `do_not_optimize(value)` makes the compiler treat `value` as used, and as possibly changed, by code it cannot
// see. The computation that produced the value therefore has to happen, and what follows cannot assume the value.
// It costs no instruction where inline assembly is available.
//
// `clobber_memory()` makes the compiler assume that all memory was read and written by code it cannot see, so
// stores that are pending have to be done.

#if (COMPILER(GCC) || COMPILER(CLANG)) && !OS(EMSCRIPTEN)

namespace detail
{

// whether a value of type T can be an output operand of an inline assembly statement: it has to be something
// that can be stored into
template <typename T>
concept asm_output_ = __is_array(T) || __is_assignable(T&, const T&) || __is_assignable(T&, T&&);

// whether a value of type T fits in a register
template <typename T>
concept asm_register_ = __is_trivially_copyable(T) && sizeof(T) <= sizeof(void*);

template <typename T>
inline constexpr bool ASM_POINTER = false;

template <typename T>
inline constexpr bool ASM_POINTER<T*> = true;

template <typename T>
concept asm_character_ = trait::any_<T, bool, char, wchar_t, char8_t, char16_t, char32_t>;

// whether a value of type T is in a general register as it is: an integer, a character, an enumeration or a
// pointer
template <typename T>
concept asm_general_ = asm_register_<T> && (int_<T> || asm_character_<T> || enum_<T> || ASM_POINTER<T>);

}  // namespace detail

// An empty assembly statement that names the value as an operand. clang takes "register or memory" for
// everything. Neither compiler accepts as an output a value that cannot be stored into (a const object, a struct
// with a const or reference member), and GCC wants memory for what does not fit in a register.
//
// For a value that is read and written, GCC gets one alternative and not two. Upstream gives it "+m,r", and
// that loses the value: GCC makes an output and a separate input of such an operand, and where it settles on
// memory for both, the input is a copy somewhere else. The variable itself is then only written, as far as GCC
// can tell, so the store that gave it its value is dropped, and since the statement is empty nothing is written
// either. With `int x = 123; do_not_optimize(x);` the next read of `x` through a reference finds what was on
// the stack. So an integer, an enumeration or a pointer stays in a register, and everything else goes through
// memory, where the input and the output are the same object.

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
    if constexpr (detail::asm_output_<T> && detail::asm_general_<T>)
    {
        asm volatile("" : "+r"(value) : : "memory");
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
    if constexpr (detail::asm_output_<T> && detail::asm_general_<T>)
    {
        asm volatile("" : "+r"(value) : : "memory");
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

// The registry the macros below register with: the one of the process, which is what `run` runs. A file may
// define this as another expression before it uses the macros, to collect its benchmarks somewhere else:
//   #undef IB_BENCH_REGISTRY
//   #define IB_BENCH_REGISTRY my_registry()
// The tests of this module do, so that each of them runs what it registered and nothing else.
#ifndef IB_BENCH_REGISTRY
#define IB_BENCH_REGISTRY ::ib::bench::Registry::global()
#endif

// A registration is a static reference to the `Benchmark` it made. One registration per line of a translation
// unit is enough to tell the references apart.
#define IB_BENCH_DECLARE \
    [[maybe_unused]]     \
    static ::ib::bench::Benchmark& IB_BENCH_CONCAT(ib_bench_registration_, __LINE__)

// Registers the function `fn` under its own name. The macro yields the `Benchmark`, so options chain:
//   BENCHMARK(vec_push).range(8, 8 << 10);
#define BENCHMARK(...) \
    IB_BENCH_DECLARE = IB_BENCH_REGISTRY.add(#__VA_ARGS__, static_cast<::ib::bench::Fun>(__VA_ARGS__))

// Shorthands for the most common options.
#define BENCHMARK_WITH_ARG(n, a) BENCHMARK(n).arg((a))
#define BENCHMARK_WITH_ARG2(n, a1, a2) BENCHMARK(n).args((a1), (a2))
#define BENCHMARK_WITH_UNIT(n, t) BENCHMARK(n).unit((t))
#define BENCHMARK_RANGE(n, lo, hi) BENCHMARK(n).range((lo), (hi))
#define BENCHMARK_RANGE2(n, l1, h1, l2, h2) BENCHMARK(n).range_pair((l1), (h1), (l2), (h2))

// Registers `func` under "func/test_case_name" and passes the extra arguments to it on every run:
//   static void find(State& state, usize len, char needle);
//   BENCHMARK_CAPTURE(find, short_miss, 16, 'x');
#define BENCHMARK_CAPTURE(func, test_case_name, ...) \
    IB_BENCH_DECLARE =                               \
        IB_BENCH_REGISTRY.add(#func "/" #test_case_name, [](::ib::bench::State& st) { func(st, __VA_ARGS__); })

// Registers `func` under "func/test_case_name".
#define BENCHMARK_NAMED(func, test_case_name) \
    IB_BENCH_DECLARE = IB_BENCH_REGISTRY.add(#func "/" #test_case_name, static_cast<::ib::bench::Fun>(func))

// Registers an instantiation of the function template `n` under "n<args>".
#define BENCHMARK_TEMPLATE(n, ...) \
    IB_BENCH_DECLARE = IB_BENCH_REGISTRY.add(#n "<" #__VA_ARGS__ ">", static_cast<::ib::bench::Fun>(n<__VA_ARGS__>))

// The forms for exactly one and exactly two template arguments, which upstream keeps from before it had the one
// above. The name of the second has no space after the comma: "n<a,b>".
#define BENCHMARK_TEMPLATE1(n, a) \
    IB_BENCH_DECLARE = IB_BENCH_REGISTRY.add(#n "<" #a ">", static_cast<::ib::bench::Fun>(n<a>))

#define BENCHMARK_TEMPLATE2(n, a, b) \
    IB_BENCH_DECLARE = IB_BENCH_REGISTRY.add(#n "<" #a "," #b ">", static_cast<::ib::bench::Fun>(n<a, b>))

// `BENCHMARK_CAPTURE` for a function template with one or two template arguments.
#define BENCHMARK_TEMPLATE1_CAPTURE(func, a, test_case_name, ...) \
    BENCHMARK_CAPTURE(func<a>, test_case_name, __VA_ARGS__)

#define BENCHMARK_TEMPLATE2_CAPTURE(func, a, b, test_case_name, ...)    \
    IB_BENCH_DECLARE = IB_BENCH_REGISTRY.add(#func "<" #a "," #b ">"    \
                                                   "/" #test_case_name, \
        [](::ib::bench::State& st) { func<a, b>(st, __VA_ARGS__); })

#define IB_BENCH_FIXTURE_NAME(BaseClass, Method) BaseClass##_##Method##_Benchmark

// What a benchmark of a fixture is made of: the body, and the function that is registered. That function has
// the one object of the benchmark, and calls `set_up`, the body and `tear_down` on it.
#define IB_BENCH_FIXTURE_MEMBERS(BaseClass, Method)                        \
    void benchmark_case(::ib::bench::State& st);                           \
                                                                           \
    static void run(::ib::bench::State& st)                                \
    {                                                                      \
        static auto instance = IB_BENCH_FIXTURE_NAME(BaseClass, Method){}; \
        instance.set_up(st);                                               \
        instance.benchmark_case(st);                                       \
        instance.tear_down(st);                                            \
    }

#define IB_BENCH_DECLARE_F(BaseClass, Method)                          \
    struct IB_BENCH_FIXTURE_NAME(BaseClass, Method) : public BaseClass \
    {                                                                  \
        static constexpr ::ib::Str NAME = #BaseClass "/" #Method;      \
        IB_BENCH_FIXTURE_MEMBERS(BaseClass, Method)                    \
    };

// The same for a fixture that is a class template: the benchmark is named "BaseClass<args>/Method".
#define IB_BENCH_TEMPLATE_DECLARE_F(BaseClass, Method, ...)                         \
    struct IB_BENCH_FIXTURE_NAME(BaseClass, Method) : public BaseClass<__VA_ARGS__> \
    {                                                                               \
        static constexpr ::ib::Str NAME = #BaseClass "<" #__VA_ARGS__ ">/" #Method; \
        IB_BENCH_FIXTURE_MEMBERS(BaseClass, Method)                                 \
    };

#define IB_BENCH_TEMPLATE1_DECLARE_F(BaseClass, Method, a)                \
    struct IB_BENCH_FIXTURE_NAME(BaseClass, Method) : public BaseClass<a> \
    {                                                                     \
        static constexpr ::ib::Str NAME = #BaseClass "<" #a ">/" #Method; \
        IB_BENCH_FIXTURE_MEMBERS(BaseClass, Method)                       \
    };

#define IB_BENCH_TEMPLATE2_DECLARE_F(BaseClass, Method, a, b)                    \
    struct IB_BENCH_FIXTURE_NAME(BaseClass, Method) : public BaseClass<a, b>     \
    {                                                                            \
        static constexpr ::ib::Str NAME = #BaseClass "<" #a "," #b ">/" #Method; \
        IB_BENCH_FIXTURE_MEMBERS(BaseClass, Method)                              \
    };

// Defines a benchmark of the fixture `BaseClass` without registering it, `BENCHMARK_REGISTER_F` does that.
#define BENCHMARK_DEFINE_F(BaseClass, Method) \
    IB_BENCH_DECLARE_F(BaseClass, Method)     \
    void IB_BENCH_FIXTURE_NAME(BaseClass, Method)::benchmark_case

#define BENCHMARK_TEMPLATE_DEFINE_F(BaseClass, Method, ...)     \
    IB_BENCH_TEMPLATE_DECLARE_F(BaseClass, Method, __VA_ARGS__) \
    void IB_BENCH_FIXTURE_NAME(BaseClass, Method)::benchmark_case

#define BENCHMARK_TEMPLATE1_DEFINE_F(BaseClass, Method, a) \
    IB_BENCH_TEMPLATE1_DECLARE_F(BaseClass, Method, a)     \
    void IB_BENCH_FIXTURE_NAME(BaseClass, Method)::benchmark_case

#define BENCHMARK_TEMPLATE2_DEFINE_F(BaseClass, Method, a, b) \
    IB_BENCH_TEMPLATE2_DECLARE_F(BaseClass, Method, a, b)     \
    void IB_BENCH_FIXTURE_NAME(BaseClass, Method)::benchmark_case

// Registers a benchmark that one of the `..._DEFINE_F` macros defined, under the name that macro gave it:
// "BaseClass/Method", or "BaseClass<args>/Method" for a fixture template.
#define BENCHMARK_REGISTER_F(BaseClass, Method) \
    IB_BENCH_DECLARE = IB_BENCH_REGISTRY.add(   \
        IB_BENCH_FIXTURE_NAME(BaseClass, Method)::NAME, &IB_BENCH_FIXTURE_NAME(BaseClass, Method)::run)

// Defines and registers a benchmark of the fixture `BaseClass`. The body follows the macro:
//   BENCHMARK_F(MapFixture, lookup)(ib::bench::State& state) { ... }
#define BENCHMARK_F(BaseClass, Method)       \
    IB_BENCH_DECLARE_F(BaseClass, Method)    \
    BENCHMARK_REGISTER_F(BaseClass, Method); \
    void IB_BENCH_FIXTURE_NAME(BaseClass, Method)::benchmark_case

// The same for a fixture template, with its template arguments after the method. In upstream's v1.10.0 this
// macro defines the benchmark without registering it, which its siblings with one and two arguments do; here
// all three register.
#define BENCHMARK_TEMPLATE_F(BaseClass, Method, ...)            \
    IB_BENCH_TEMPLATE_DECLARE_F(BaseClass, Method, __VA_ARGS__) \
    BENCHMARK_REGISTER_F(BaseClass, Method);                    \
    void IB_BENCH_FIXTURE_NAME(BaseClass, Method)::benchmark_case

#define BENCHMARK_TEMPLATE1_F(BaseClass, Method, a)    \
    IB_BENCH_TEMPLATE1_DECLARE_F(BaseClass, Method, a) \
    BENCHMARK_REGISTER_F(BaseClass, Method);           \
    void IB_BENCH_FIXTURE_NAME(BaseClass, Method)::benchmark_case

#define BENCHMARK_TEMPLATE2_F(BaseClass, Method, a, b)    \
    IB_BENCH_TEMPLATE2_DECLARE_F(BaseClass, Method, a, b) \
    BENCHMARK_REGISTER_F(BaseClass, Method);              \
    void IB_BENCH_FIXTURE_NAME(BaseClass, Method)::benchmark_case

#define IB_BENCH_TEMPLATE_FIXTURE_NAME(BaseClass, Method) BaseClass##_##Method##_BenchmarkTemplate

// Defines a benchmark of a fixture template once, for every set of template arguments:
//   BENCHMARK_TEMPLATE_METHOD_F(MapFixture, lookup)(ib::bench::State& state) { ... this->map ... }
//   BENCHMARK_TEMPLATE_INSTANTIATE_F(MapFixture, lookup, i32);
//   BENCHMARK_TEMPLATE_INSTANTIATE_F(MapFixture, lookup, String);
// In the body the fixture is `Base`, and its members are reached through `this->`.
#define BENCHMARK_TEMPLATE_METHOD_F(BaseClass, Method)                                   \
    template <class... Args>                                                             \
    struct IB_BENCH_TEMPLATE_FIXTURE_NAME(BaseClass, Method) : public BaseClass<Args...> \
    {                                                                                    \
        using Base = BaseClass<Args...>;                                                 \
        void benchmark_case(::ib::bench::State& st);                                     \
    };                                                                                   \
    template <class... Args>                                                             \
    void IB_BENCH_TEMPLATE_FIXTURE_NAME(BaseClass, Method)<Args...>::benchmark_case

// Registers a benchmark that `BENCHMARK_TEMPLATE_METHOD_F` defined for one set of template arguments, under
// "BaseClass<args>/Method".
#define BENCHMARK_TEMPLATE_INSTANTIATE_F(BaseClass, Method, ...)                                     \
    IB_BENCH_DECLARE = IB_BENCH_REGISTRY.add(#BaseClass "<" #__VA_ARGS__ ">/" #Method,               \
        [](::ib::bench::State& st)                                                                   \
        {                                                                                            \
            static auto instance = IB_BENCH_TEMPLATE_FIXTURE_NAME(BaseClass, Method)<__VA_ARGS__>{}; \
            instance.set_up(st);                                                                     \
            instance.benchmark_case(st);                                                             \
            instance.tear_down(st);                                                                  \
        })

// Defines `main` for a program that does nothing but run its benchmarks, as the command line asks:
//   BENCHMARK_MAIN();
#define BENCHMARK_MAIN()                           \
    auto main(i32 argc, const char* argv[]) -> i32 \
    {                                              \
        return ::ib::bench::run(argc, argv);       \
    }                                              \
    auto main(i32, const char*[]) -> i32

// NOLINTEND(cppcoreguidelines-macro-usage)
