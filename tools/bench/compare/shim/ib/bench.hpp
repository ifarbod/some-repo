// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

// `ib/bench.hpp`, as a thin layer over upstream Google Benchmark.
//
// The comparison project puts the directory of this file in front of `src` on the include path. A benchmark
// suite of `ib` that includes "ib/bench.hpp" then gets this header, and is measured by upstream's harness
// instead of `ib::bench`, with not a line of it changed: the same workload under two harnesses.
//
// This is the one place in the repository where the standard library is used, and it is not part of the
// library: only tools/bench/compare builds it.
//
// Only what the suites use is here. A suite that needs more of `ib::bench` than this has, a fixture for
// example, does not build on this side, and the build says what is missing.

#include <benchmark/benchmark.h>

#include <string>
#include <utility>

#if defined(_MSC_VER) && !defined(__clang__)
// _alloca
#include <malloc.h>
#endif

#include "ib/alloc.hpp"

// the clocks of `ib`, which the suite of the harness itself reads: the real ones, out of the library
#include "ib/bench/timer.hpp"

namespace ib::bench
{

// Everything below is in a namespace of its own inside `ib::bench`. A suite does not notice: the names are found
// as `ib::bench::State` and so on. The linker does: these are other names than the ones of the real harness,
// which is in the `ib` library that the suites are linked with.
inline namespace on_upstream
{

using IterationCount = ::benchmark::IterationCount;

enum class TimeUnit
{
    Nanosecond,
    Microsecond,
    Millisecond,
    Second,
};

// The flags of a counter under the names `ib::bench` has for them. The counter itself is upstream's.
struct Counter
{
    using Flags = ::benchmark::Counter::Flags;

    static constexpr Flags DEFAULTS = ::benchmark::Counter::kDefaults;
    static constexpr Flags IS_RATE = ::benchmark::Counter::kIsRate;
    static constexpr Flags AVG_THREADS = ::benchmark::Counter::kAvgThreads;
    static constexpr Flags AVG_THREADS_RATE = ::benchmark::Counter::kAvgThreadsRate;
    static constexpr Flags IS_ITERATION_INVARIANT = ::benchmark::Counter::kIsIterationInvariant;
    static constexpr Flags IS_ITERATION_INVARIANT_RATE = ::benchmark::Counter::kIsIterationInvariantRate;
    static constexpr Flags AVG_ITERATIONS = ::benchmark::Counter::kAvgIterations;
    static constexpr Flags AVG_ITERATIONS_RATE = ::benchmark::Counter::kAvgIterationsRate;
    static constexpr Flags STRINGIFY_EXPONENT = ::benchmark::Counter::kStringifyExponent;
    static constexpr Flags INVERT = ::benchmark::Counter::kInvert;

    struct OneK
    {
        static constexpr auto Is1000 = ::benchmark::Counter::kIs1000;
        static constexpr auto Is1024 = ::benchmark::Counter::kIs1024;
    };
};

namespace detail
{

inline auto to_std(Str s) -> std::string
{
    return std::string(s.m_ptr, s.m_len);
}

inline auto to_upstream(TimeUnit unit) -> ::benchmark::TimeUnit
{
    switch (unit)
    {
        case TimeUnit::Nanosecond:
            return ::benchmark::kNanosecond;
        case TimeUnit::Microsecond:
            return ::benchmark::kMicrosecond;
        case TimeUnit::Millisecond:
            return ::benchmark::kMillisecond;
        case TimeUnit::Second:
            return ::benchmark::kSecond;
    }
    return ::benchmark::kNanosecond;
}

}  // namespace detail

// The state of upstream under the names of `ib::bench`. Every function is a call of the one it stands for, and
// is inlined into it: the measured loop of a suite is upstream's loop.
class State
{
    ::benchmark::State& m_state;

public:
    explicit State(::benchmark::State& state) : m_state{state} {}

    State(const State&) = delete;
    State& operator=(const State&) = delete;

public:
    BENCHMARK_ALWAYS_INLINE auto begin() { return m_state.begin(); }

    BENCHMARK_ALWAYS_INLINE auto end() { return m_state.end(); }

    BENCHMARK_ALWAYS_INLINE auto keep_running() -> bool { return m_state.KeepRunning(); }

    BENCHMARK_ALWAYS_INLINE auto keep_running_batch(IterationCount n) -> bool { return m_state.KeepRunningBatch(n); }

    void pause_timing() { m_state.PauseTiming(); }

    void resume_timing() { m_state.ResumeTiming(); }

    void skip(Str reason) { m_state.SkipWithMessage(detail::to_std(reason)); }

    void skip_with_error(Str msg) { m_state.SkipWithError(detail::to_std(msg)); }

    auto skipped() const -> bool { return m_state.skipped(); }

    auto error_occurred() const -> bool { return m_state.error_occurred(); }

    void set_iteration_time(f64 seconds) { m_state.SetIterationTime(seconds); }

    void set_bytes_processed(i64 bytes) { m_state.SetBytesProcessed(bytes); }

    void set_items_processed(i64 items) { m_state.SetItemsProcessed(items); }

    void set_complexity_n(i64 n) { m_state.SetComplexityN(n); }

    void set_label(Str label) { m_state.SetLabel(detail::to_std(label)); }

    // upstream keeps its counters in a map from a string, and this is how a benchmark of upstream sets one
    void set_counter(Str name, f64 value, Counter::Flags flags = Counter::DEFAULTS,
        ::benchmark::Counter::OneK one_k = ::benchmark::Counter::kIs1000)
    {
        m_state.counters[detail::to_std(name)] = ::benchmark::Counter(value, flags, one_k);
    }

    auto counter(Str name) -> ::benchmark::Counter& { return m_state.counters[detail::to_std(name)]; }

    auto range(usize idx = 0) const -> i64 { return i64(m_state.range(idx)); }

    auto threads() const -> usize { return usize(m_state.threads()); }

    auto thread_index() const -> usize { return usize(m_state.thread_index()); }

    BENCHMARK_ALWAYS_INLINE auto iterations() const -> IterationCount { return m_state.iterations(); }
};

// The optimizer barriers are upstream's. A value that cannot be written to goes to the overload that upstream
// has deprecated, which is the same barrier `ib::bench` puts around such a value.
template <typename T>
BENCHMARK_ALWAYS_INLINE void do_not_optimize(T&& value)
{
    ::benchmark::DoNotOptimize(std::forward<T>(value));
}

BENCHMARK_ALWAYS_INLINE inline void clobber_memory()
{
    ::benchmark::ClobberMemory();
}

// A registered benchmark of upstream, with the options under the names `ib::bench` has for them.
class Benchmark
{
    ::benchmark::Benchmark* m_b;

public:
    explicit Benchmark(::benchmark::Benchmark* b) : m_b{b} {}

public:
    auto name(Str new_name) -> Benchmark&
    {
        m_b->Name(detail::to_std(new_name));
        return *this;
    }

    auto arg(i64 x) -> Benchmark&
    {
        m_b->Arg(x);
        return *this;
    }

    auto args(i64 first, i64 second) -> Benchmark&
    {
        m_b->Args({first, second});
        return *this;
    }

    auto arg_name(Str val) -> Benchmark&
    {
        m_b->ArgName(detail::to_std(val));
        return *this;
    }

    auto unit(TimeUnit val) -> Benchmark&
    {
        m_b->Unit(detail::to_upstream(val));
        return *this;
    }

    auto range(i64 start, i64 limit) -> Benchmark&
    {
        m_b->Range(start, limit);
        return *this;
    }

    auto dense_range(i64 start, i64 limit, i32 step = 1) -> Benchmark&
    {
        m_b->DenseRange(start, limit, step);
        return *this;
    }

    auto range_multiplier(i32 multiplier) -> Benchmark&
    {
        m_b->RangeMultiplier(multiplier);
        return *this;
    }

    auto min_time(f64 seconds) -> Benchmark&
    {
        m_b->MinTime(seconds);
        return *this;
    }

    auto min_warmup_time(f64 seconds) -> Benchmark&
    {
        m_b->MinWarmUpTime(seconds);
        return *this;
    }

    auto iterations(IterationCount n) -> Benchmark&
    {
        m_b->Iterations(n);
        return *this;
    }

    auto repeats(usize n) -> Benchmark&
    {
        m_b->Repetitions(int(n));
        return *this;
    }

    auto measure_process_cpu_time() -> Benchmark&
    {
        m_b->MeasureProcessCPUTime();
        return *this;
    }

    auto use_real_time() -> Benchmark&
    {
        m_b->UseRealTime();
        return *this;
    }

    auto use_manual_time() -> Benchmark&
    {
        m_b->UseManualTime();
        return *this;
    }

    auto threads(usize n) -> Benchmark&
    {
        m_b->Threads(int(n));
        return *this;
    }

    auto thread_range(usize min_threads, usize max_threads, usize mult = 2) -> Benchmark&
    {
        m_b->ThreadRange(int(min_threads), int(max_threads), int(mult));
        return *this;
    }

    auto thread_per_cpu() -> Benchmark&
    {
        m_b->ThreadPerCpu();
        return *this;
    }
};

using Fun = void (*)(State&);

// How many bytes further down the stack the frames of the benchmark functions are. This is the flag
// `--benchmark_stack_offset` of `ib-bench`, which upstream does not have: upstream_main.cpp takes it off the
// command line and puts its value here.
//
// Upstream aligns its state to 64 bytes, as `ib::bench` does after it, and with the state the frame that calls
// the benchmark function. So here too a benchmark function is at one place relative to the cache lines in every
// run, and it is another place than in `ib-bench`.
inline usize stack_offset = 0;

// Registers `fun` with upstream. What upstream calls is a function that wraps its state and calls `fun`, with a
// block of `stack_offset` bytes between its frame and the one of `fun`: what the runner of `ib::bench` does in
// `run_at_stack_offset`.
inline auto register_on_upstream(const char* name, Fun fun) -> Benchmark
{
    return Benchmark{::benchmark::RegisterBenchmark(name,
        [fun](::benchmark::State& upstream_state)
        {
#if defined(_MSC_VER) && !defined(__clang__)
            auto* block = static_cast<volatile char*>(_alloca(stack_offset + 1));
#else
            auto* block = static_cast<volatile char*>(__builtin_alloca(stack_offset + 1));
#endif
            block[0] = 0;
            auto state = State{upstream_state};
            fun(state);
            // written to after the call as well, so that the call is not a jump that gives the block up first
            block[stack_offset] = 0;
        })};
}

}  // namespace on_upstream

}  // namespace ib::bench

// MARK: registration macros

// upstream has macros of the same names, which nothing here uses
#undef BENCHMARK
#undef BENCHMARK_TEMPLATE
#undef BENCHMARK_MAIN

#define IB_BENCH_CONCAT2(a, b) a##b
#define IB_BENCH_CONCAT(a, b) IB_BENCH_CONCAT2(a, b)

#define IB_BENCH_DECLARE \
    [[maybe_unused]]     \
    static ::ib::bench::Benchmark IB_BENCH_CONCAT(ib_bench_registration_, __LINE__)

#define BENCHMARK(...) \
    IB_BENCH_DECLARE = ::ib::bench::register_on_upstream(#__VA_ARGS__, static_cast<::ib::bench::Fun>(__VA_ARGS__))

#define BENCHMARK_TEMPLATE(n, ...) \
    IB_BENCH_DECLARE =             \
        ::ib::bench::register_on_upstream(#n "<" #__VA_ARGS__ ">", static_cast<::ib::bench::Fun>(n<__VA_ARGS__>))
