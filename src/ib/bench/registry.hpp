// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's include/benchmark/benchmark_api.h, src/benchmark_register.h and
// src/benchmark_api_internal.h to the ib standard library (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/bench/filter.hpp"
#include "ib/bench/state.hpp"

namespace ib::bench
{

// for a non-dense range, the intermediate values are powers of this
constexpr i32 RANGE_MULTIPLIER = 8;

namespace detail
{

// whether `n` is zero for the purposes of a time setting
auto is_zero(f64 n) -> bool;

// Appends the powers of `mult` in the closed interval [lo, hi]. Returns the index of the first value added.
template <trait::sint_ T>
auto add_powers(Vec<T>& dst, T lo, T hi, i32 mult) -> usize
{
    ib::assert_(lo >= 0, "bench: range start(={}) must not be negative", lo);
    ib::assert_(hi >= lo, "bench: range limit(={}) is below its start(={})", hi, lo);
    ib::assert_(mult >= 2, "bench: range multiplier(={}) must be at least 2", mult);

    const auto start = dst.len();
    const auto kmax = num::Int<T>::MAX;

    // space out the values in multiples of `mult`
    for (auto i = T{1}; i <= hi; i = T(i * mult))
    {
        if (i >= lo)
        {
            dst.push(i);
        }
        // multiplying by `mult` once more would leave the range of T
        if (i > kmax / mult)
        {
            break;
        }
    }

    return start;
}

template <trait::sint_ T>
void add_negated_powers(Vec<T>& dst, T lo, T hi, i32 mult)
{
    // lo and hi are negated below, so neither may be the minimum
    ib::assert_(lo > num::Int<T>::MIN, "bench: range start is the minimum of its type");
    ib::assert_(hi > num::Int<T>::MIN, "bench: range limit is the minimum of its type");
    ib::assert_(hi >= lo, "bench: range limit(={}) is below its start(={})", hi, lo);
    ib::assert_(hi <= 0, "bench: range limit(={}) must not be positive", hi);

    // add the positive powers, then negate and reverse them
    const auto lo_complement = T(-lo);
    const auto hi_complement = T(-hi);

    const auto start = detail::add_powers(dst, hi_complement, lo_complement, mult);

    auto slice = dst.as_mut_slice();
    auto added = slice[{start, $}];
    for (auto& val : added)
    {
        val = T(val * -1);
    }
    for (auto i = usize{0}, j = added.len(); i + 1 < j; ++i, --j)
    {
        added.swap(i, j - 1);
    }
}

// Appends `lo`, the powers of `mult` strictly between `lo` and `hi`, and `hi`.
template <trait::sint_ T>
void add_range(Vec<T>& dst, T lo, T hi, i32 mult)
{
    ib::assert_(hi >= lo, "bench: range limit(={}) is below its start(={})", hi, lo);
    ib::assert_(mult >= 2, "bench: range multiplier(={}) must be at least 2", mult);

    dst.push(lo);

    // with lo == hi out of the way, lo + 1 and hi - 1 below cannot leave the range of T
    if (lo == hi)
    {
        return;
    }

    // keeps lo_inner <= hi_inner below
    if (lo + 1 == hi)
    {
        dst.push(hi);
        return;
    }

    // all the powers of `mult` in [lo + 1, hi - 1]
    const auto lo_inner = T(lo + 1);
    const auto hi_inner = T(hi - 1);

    if (lo_inner < 0)
    {
        detail::add_negated_powers(dst, lo_inner, cmp::min(hi_inner, T{-1}), mult);
    }

    // zero is not a power of anything, a range that crosses it gets it explicitly
    if (lo < 0 && hi >= 0)
    {
        dst.push(T{0});
    }

    if (hi_inner > 0)
    {
        detail::add_powers(dst, cmp::max(lo_inner, T{1}), hi_inner, mult);
    }

    // `hi`, unless a power already landed on it
    if (hi != dst[dst.len() - 1])
    {
        dst.push(hi);
    }
}

}  // namespace detail

// The parts a benchmark instance name is made of. `str` joins the non-empty ones with '/'.
struct BenchmarkName
{
    String function_name;
    String args;
    String min_time;
    String min_warmup_time;
    String iterations;
    String repetitions;
    String time_type;
    String threads;

public:
    auto str() const -> String;
    auto clone() const -> BenchmarkName;
};

// A registered benchmark: one function and the set of inputs, thread counts and options it is run with. Each
// combination of inputs and thread count becomes one `Instance`. The setters return the benchmark so calls chain.
class Benchmark
{
    friend class Instance;
    friend class Registry;

    String m_name;

    // what is run: a function, or an object that is called like one
    mutable Box<void(State&)> m_fun;

    u32 m_report_mode = ReportMode::UNSPECIFIED;
    Vec<String> m_arg_names;
    Vec<Vec<i64>> m_args;

    TimeUnit m_time_unit = TimeUnit::Nanosecond;
    bool m_use_default_time_unit = true;

    i32 m_range_multiplier = RANGE_MULTIPLIER;
    f64 m_min_time = 0.0;
    f64 m_min_warmup_time = 0.0;
    IterationCount m_iterations = 0;
    i32 m_repetitions = 0;
    bool m_measure_process_cpu_time = false;
    bool m_use_real_time = false;
    bool m_use_manual_time = false;
    BigO m_complexity = BigO::None;
    BigOFunc m_complexity_lambda = nullptr;
    Vec<Statistics> m_statistics;
    Vec<i32> m_thread_counts;

    Callback m_setup = nullptr;
    Callback m_teardown = nullptr;

public:
    Benchmark(Str name, Box<void(State&)> fun);
    ~Benchmark();

    Benchmark(const Benchmark&) = IB_DECL_DELETE("a Benchmark is owned by its registry");
    Benchmark& operator=(const Benchmark&) = IB_DECL_DELETE("a Benchmark is owned by its registry");

public:
    // Replaces the name the benchmark was registered with.
    auto name(Str new_name) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs the benchmark once with `x` as its only argument.
    auto arg(i64 x) IB_LIFETIMEBOUND -> Benchmark&;

    // The unit times are reported in.
    auto unit(TimeUnit val) IB_LIFETIMEBOUND -> Benchmark&;

    // The unit times are reported in, by name: "ns", "us", "ms" or "s".
    auto unit(Str val) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs the benchmark once for `start`, for each power of the range multiplier between `start` and `limit`,
    // and for `limit`.
    auto range(i64 start, i64 limit) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs the benchmark once for every value in [start, limit] that is `step` apart.
    auto dense_range(i64 start, i64 limit, i32 step = 1) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs the benchmark once with `vals` as its arguments.
    auto args(Slice<const i64> vals) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs the benchmark once with the given values as its arguments.
    auto args(trait::int_ auto first, trait::int_ auto second, trait::int_ auto... rest) IB_LIFETIMEBOUND -> Benchmark&
    {
        const i64 vals[] = {i64(first), i64(second), i64(rest)...};
        return this->args(Slice<const i64>{vals});
    }

    auto arg_pair(i64 x, i64 y) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs the benchmark once for every combination of the values of the given ranges. Each entry is one
    // range, as (start, limit).
    auto ranges(Slice<const Tuple<i64, i64>> specs) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs the benchmark once for every combination of the values of the given lists.
    auto args_product(Slice<const Slice<const i64>> arglists) IB_LIFETIMEBOUND -> Benchmark&;

    auto range_pair(i64 lo1, i64 hi1, i64 lo2, i64 hi2) IB_LIFETIMEBOUND -> Benchmark&;

    // Names the argument(s), the names appear in the instance name as "name:value".
    auto arg_name(Str val) IB_LIFETIMEBOUND -> Benchmark&;
    auto arg_names(Slice<const Str> names) IB_LIFETIMEBOUND -> Benchmark&;

    // Run before and after every run of the benchmark function, on the thread that starts the others: once
    // around each repetition, around each run of a warm-up, and around each of the runs that look for the
    // iteration count. With several threads the callbacks still run once, not once per thread. The state holds
    // the instance's arguments and thread count, not a measured loop.
    auto setup(Callback callback) IB_LIFETIMEBOUND -> Benchmark&;
    auto teardown(Callback callback) IB_LIFETIMEBOUND -> Benchmark&;

    // Passes the benchmark to `fun`, for registrations that need a loop or a condition.
    auto apply(void (*fun)(Benchmark&)) IB_LIFETIMEBOUND -> Benchmark&;

    // The multiplier `range` and `ranges` space their values with. Must be greater than 1.
    auto range_multiplier(i32 multiplier) IB_LIFETIMEBOUND -> Benchmark&;

    // The least time, in seconds, a repetition has to run for. Cannot be combined with `iterations`.
    auto min_time(f64 seconds) IB_LIFETIMEBOUND -> Benchmark&;

    // The least time, in seconds, the benchmark is run for before the measured repetitions.
    auto min_warmup_time(f64 seconds) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs exactly `n` iterations per repetition instead of searching for a count. Cannot be combined with
    // `min_time`.
    auto iterations(IterationCount n) IB_LIFETIMEBOUND -> Benchmark&;

    // How many times the benchmark is repeated. More than one produces the aggregate reports.
    auto repeats(usize n) IB_LIFETIMEBOUND -> Benchmark&;

    // Reports only the aggregates of a repeated benchmark, on the display and in the output file.
    auto report_aggregates_only(bool value = true) IB_LIFETIMEBOUND -> Benchmark&;

    // Displays only the aggregates of a repeated benchmark, the output file still gets every repetition.
    auto display_aggregates_only(bool value = true) IB_LIFETIMEBOUND -> Benchmark&;

    // Measures the CPU time of the whole process instead of the benchmark's thread.
    auto measure_process_cpu_time() IB_LIFETIMEBOUND -> Benchmark&;

    // Uses the wall clock instead of CPU time to decide how many iterations to run.
    auto use_real_time() IB_LIFETIMEBOUND -> Benchmark&;

    // Uses the times the benchmark reports itself with `State::set_iteration_time`.
    auto use_manual_time() IB_LIFETIMEBOUND -> Benchmark&;

    // Fits the measurements of the family against `big_o`, `BigO::Auto` picks the best fit.
    auto complexity(BigO big_o = BigO::Auto) IB_LIFETIMEBOUND -> Benchmark&;

    // Fits the measurements of the family against a curve of the caller's own.
    auto complexity(BigOFunc curve) IB_LIFETIMEBOUND -> Benchmark&;

    // Adds an aggregate that is computed over the repetitions.
    auto compute_statistics(Str stat_name, StatisticsFunc compute,
        StatisticUnit stat_unit = StatisticUnit::Time) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs the benchmark on `n` threads at once. Can be given more than once.
    auto threads(usize n) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs the benchmark on `min_threads`, on each power of `mult` up to `max_threads`, and on `max_threads`.
    auto thread_range(usize min_threads, usize max_threads, usize mult = 2) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs the benchmark on every thread count in [min_threads, max_threads] that is `stride` apart.
    auto dense_thread_range(usize min_threads, usize max_threads, usize stride = 1) IB_LIFETIMEBOUND -> Benchmark&;

    // Runs the benchmark on as many threads as the machine has logical CPUs.
    auto thread_per_cpu() IB_LIFETIMEBOUND -> Benchmark&;

public:
    auto get_name() const -> Str;
    auto get_arg_name(usize idx) const -> Str;

    // the number of arguments every instance takes, -1 while that is not known yet
    auto args_cnt() const -> i32;

    // the unit times are reported in, `default_unit` unless one was set
    auto time_unit(TimeUnit default_unit) const -> TimeUnit;

    void run(State& state) const;
};

// One combination of a benchmark's inputs and thread count: the thing that is actually run and reported.
class Instance
{
    BenchmarkName m_name;
    const Benchmark* m_benchmark;
    i32 m_family_index;
    i32 m_per_family_instance_index;
    u32 m_report_mode;
    Slice<const i64> m_args;
    TimeUnit m_time_unit;
    bool m_measure_process_cpu_time;
    bool m_use_real_time;
    bool m_use_manual_time;
    BigO m_complexity;
    BigOFunc m_complexity_lambda;
    Slice<const Statistics> m_statistics;
    i32 m_repetitions;
    f64 m_min_time;
    f64 m_min_warmup_time;
    IterationCount m_iterations;
    i32 m_threads;
    Callback m_setup;
    Callback m_teardown;

public:
    // `function_name` is the benchmark's name as it is reported, see `Registry::find` for when the two differ
    Instance(const Benchmark& benchmark IB_LIFETIMEBOUND, Str function_name, i32 family_idx,
        i32 per_family_instance_idx, Slice<const i64> arg_vals IB_LIFETIMEBOUND, i32 thread_count,
        TimeUnit default_time_unit);

public:
    auto name() const IB_LIFETIMEBOUND -> const BenchmarkName& { return m_name; }

    auto family_index() const -> i32 { return m_family_index; }

    auto per_family_instance_index() const -> i32 { return m_per_family_instance_index; }

    auto report_mode() const -> u32 { return m_report_mode; }

    auto args() const -> Slice<const i64> { return m_args; }

    auto time_unit() const -> TimeUnit { return m_time_unit; }

    auto measure_process_cpu_time() const -> bool { return m_measure_process_cpu_time; }

    auto use_real_time() const -> bool { return m_use_real_time; }

    auto use_manual_time() const -> bool { return m_use_manual_time; }

    auto complexity() const -> BigO { return m_complexity; }

    auto complexity_lambda() const -> BigOFunc { return m_complexity_lambda; }

    auto statistics() const -> Slice<const Statistics> { return m_statistics; }

    auto repetitions() const -> i32 { return m_repetitions; }

    auto min_time() const -> f64 { return m_min_time; }

    auto min_warmup_time() const -> f64 { return m_min_warmup_time; }

    auto iterations() const -> IterationCount { return m_iterations; }

    auto threads() const -> i32 { return m_threads; }

    auto benchmark() const -> const Benchmark& { return *m_benchmark; }

    // Calls the set-up or tear-down callback of the benchmark, if it has one, with a state that holds the
    // arguments and the thread count of this instance.
    void setup() const;
    void teardown() const;
};

// The set of registered benchmarks. `global` is the one the `BENCHMARK` macros fill, tests make their own.
class Registry
{
    Vec<Box<Benchmark>> m_families;

public:
    Registry();
    ~Registry();

    Registry(const Registry&) = IB_DECL_DELETE("a Registry owns its benchmarks");
    Registry& operator=(const Registry&) = IB_DECL_DELETE("a Registry owns its benchmarks");

    // the registry of the process, it is never destroyed
    static auto global() -> Registry&;

public:
    // Registers a benchmark. The reference stays valid until `clear`.
    auto add(Str name, Fun fun) -> Benchmark&;
    auto add(Str name, Box<void(State&)> fun) -> Benchmark&;

    // Registers anything that can be called with a `State&` and is no plain function: a lambda that captures,
    // or an object with a call operator. With more arguments, `fun` is called with the state and then with
    // them, on every run. `fun` and the arguments are copied in and live as long as the benchmark.
    //
    //   reg.add("find/short", find, Str{"needle"}, 16);    // runs find(state, "needle", 16)
    template <typename F, typename... Args>
        requires(sizeof...(Args) > 0 || !requires(F f) { static_cast<Fun>(f); })
    auto add(Str name, F fun, Args... args) -> Benchmark&
    {
        if constexpr (sizeof...(Args) == 0)
        {
            return this->add(name, Box<void(State&)>::new_(mem::move(fun)));
        }
        else
        {
            return this->add(name, Box<void(State&)>::new_([fun = mem::move(fun), ... args = mem::move(args)](
                                                               State& state) mutable { fun(state, args...); }));
        }
    }

    void clear();

    auto len() const -> usize;

    // Appends the instances of every registered benchmark that `filter` selects to `out`, in registration
    // order. A name that was registered before gets "#1", "#2", ... appended. Instances whose name starts with
    // "DISABLED_" are left out. Remarks for the user, like a family that expands to a very large number of
    // instances, are appended to `err`.
    auto find(Vec<Instance>& out, String& err, TimeUnit default_time_unit = TimeUnit::Nanosecond,
        const Filter& filter = Filter{}) const -> bool;
};

// Registers a benchmark with the registry of the process. Like `Registry::add`, it takes a function, or anything
// else that can be called with a `State&`, and arguments to call it with.
auto register_benchmark(Str name, Fun fun) -> Benchmark&;

template <typename F, typename... Args>
    requires(sizeof...(Args) > 0 || !requires(F f) { static_cast<Fun>(f); })
auto register_benchmark(Str name, F fun, Args... args) -> Benchmark&
{
    return Registry::global().add(name, mem::move(fun), mem::move(args)...);
}

// Removes every benchmark from the registry of the process.
void clear_registered_benchmarks();

// The values `Benchmark::range(lo, hi)` produces with `multi` as the range multiplier.
auto create_range(i64 lo, i64 hi, i32 multi) -> Vec<i64>;

// The values `Benchmark::dense_range(start, limit, step)` produces.
auto create_dense_range(i64 start, i64 limit, i32 step) -> Vec<i64>;

}  // namespace ib::bench
