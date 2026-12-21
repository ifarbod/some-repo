// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's include/benchmark/types.h, statistics.h, counter.h and state.h to the
// ib standard library (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#if COMPILER(GCC) || COMPILER(CLANG)
#define IB_BENCH_ALWAYS_INLINE __attribute__((always_inline))
#elif COMPILER(MSVC)
#define IB_BENCH_ALWAYS_INLINE __forceinline
#else
#define IB_BENCH_ALWAYS_INLINE
#endif
// NOLINTEND(cppcoreguidelines-macro-usage)

namespace ib::bench
{

class State;
class ThreadManager;
class ThreadTimer;

using IterationCount = i64;
using ComplexityN = i64;

// a benchmark body: runs the measured loop on the state it is given
using Fun = void (*)(State&);

// runs around a benchmark instance, outside the measured loop
using Callback = void (*)(const State&);

enum class TimeUnit
{
    Nanosecond,
    Microsecond,
    Millisecond,
    Second,
};

constexpr auto time_unit_str(TimeUnit unit) -> Str
{
    switch (unit)
    {
        case TimeUnit::Second:
            return "s";
        case TimeUnit::Millisecond:
            return "ms";
        case TimeUnit::Microsecond:
            return "us";
        case TimeUnit::Nanosecond:
            return "ns";
    }
    return "ns";
}

// how many of the unit make up one second
constexpr auto time_unit_multiplier(TimeUnit unit) -> f64
{
    switch (unit)
    {
        case TimeUnit::Second:
            return 1.0;
        case TimeUnit::Millisecond:
            return 1e3;
        case TimeUnit::Microsecond:
            return 1e6;
        case TimeUnit::Nanosecond:
            return 1e9;
    }
    return 1e9;
}

auto time_unit_from_str(Str s) -> Option<TimeUnit>;

// The asymptotic complexity a benchmark family is fitted against. `TwoPowN` and `Factorial` are additions over
// upstream.
enum class BigO
{
    None,
    O1,
    N,
    NSquared,
    NCubed,
    LogN,
    NLogN,
    TwoPowN,
    Factorial,
    Auto,
    Lambda,
};

// a user-supplied fitting curve
using BigOFunc = f64 (*)(ComplexityN);

// how a complexity class is written in a report
constexpr auto big_o_str(BigO complexity) -> Str
{
    switch (complexity)
    {
        case BigO::N:
            return "N";
        case BigO::NSquared:
            return "N^2";
        case BigO::NCubed:
            return "N^3";
        case BigO::LogN:
            return "lgN";
        case BigO::NLogN:
            return "NlgN";
        case BigO::TwoPowN:
            return "2^N";
        case BigO::Factorial:
            return "N!";
        case BigO::O1:
            return "(1)";
        case BigO::None:
        case BigO::Auto:
        case BigO::Lambda:
            break;
    }
    return "f(N)";
}

enum class StatisticUnit
{
    Time,
    Percentage,
};

// reduces the values of the repetitions of one benchmark to a single number
using StatisticsFunc = f64 (*)(Slice<const f64>);

struct Statistics
{
    String name;
    StatisticsFunc compute;
    StatisticUnit unit;
};

// Bit set that says which reports of a repeated benchmark are shown: every repetition, or the aggregates only.
struct ReportMode
{
    static constexpr u32 UNSPECIFIED = 0;
    static constexpr u32 DEFAULT = 1U << 0U;
    static constexpr u32 FILE_AGGREGATES_ONLY = 1U << 1U;
    static constexpr u32 DISPLAY_AGGREGATES_ONLY = 1U << 2U;
    static constexpr u32 AGGREGATES_ONLY = FILE_AGGREGATES_ONLY | DISPLAY_AGGREGATES_ONLY;
};

enum class Skipped : u32
{
    No,
    WithMessage,
    WithError,
};

// A value a benchmark reports next to its times. The flags say how the raw value becomes the reported one.
struct Counter
{
    static constexpr u32 DEFAULTS = 0;

    // the value is divided by the time the benchmark took: a rate per second
    static constexpr u32 IS_RATE = 1U << 0U;

    // the value is divided by the number of threads
    static constexpr u32 AVG_THREADS = 1U << 1U;
    static constexpr u32 AVG_THREADS_RATE = IS_RATE | AVG_THREADS;

    // the value is what one iteration contributes, it is multiplied by the number of iterations
    static constexpr u32 IS_ITERATION_INVARIANT = 1U << 2U;
    static constexpr u32 IS_ITERATION_INVARIANT_RATE = IS_RATE | IS_ITERATION_INVARIANT;

    // the value is divided by the number of iterations
    static constexpr u32 AVG_ITERATIONS = 1U << 3U;
    static constexpr u32 AVG_ITERATIONS_RATE = IS_RATE | AVG_ITERATIONS;

    // the console prints the value in exponent form instead of with a unit prefix
    static constexpr u32 STRINGIFY_EXPONENT = 1U << 4U;

    // the reciprocal of the value is reported, applied after everything else
    static constexpr u32 INVERT = 1U << 31U;

    // what "k" means when the console shortens the value
    enum class OneK : u32
    {
        Is1000 = 1000,
        Is1024 = 1024,
    };

    f64 value = 0.0;
    u32 flags = DEFAULTS;
    OneK one_k = OneK::Is1000;
};

// The counters of one benchmark run, by name. They are kept sorted by name, which is the order the reports
// print them in.
//
// A counter stays where it is for as long as the set lives. A reference to one holds while others are added,
// as it does in the map upstream keeps its counters in:
//
//   auto& hits = state.counter("hits");
//   auto& misses = state.counter("misses");   // `hits` is still good
class IB_GSL_OWNER UserCounters
{
public:
    struct Entry
    {
        String name;
        Counter counter;
    };

    // The entries in the order of their names, for a range-based for loop.
    class IB_GSL_POINTER Entries
    {
        Slice<const Box<Entry>> m_inn;

    public:
        class IB_GSL_POINTER Iter
        {
            const Box<Entry>* m_ptr;

        public:
            explicit Iter(const Box<Entry>* ptr IB_LIFETIMEBOUND) : m_ptr{ptr} {}

            auto operator*() const -> const Entry& { return **m_ptr; }

            auto operator++() IB_LIFETIMEBOUND->Iter&
            {
                ++m_ptr;
                return *this;
            }

            auto operator==(const Iter& other) const -> bool = default;
        };

        explicit Entries(Slice<const Box<Entry>> inn IB_LIFETIMEBOUND) : m_inn{inn} {}

        auto len() const -> usize { return m_inn.len(); }

        auto operator[](usize idx) const -> const Entry& { return *m_inn[idx]; }

        auto begin() const -> Iter { return Iter{m_inn.m_ptr}; }

        auto end() const -> Iter { return Iter{m_inn.m_ptr + m_inn.len()}; }
    };

private:
    // each entry in an allocation of its own, which is what keeps it in place
    Vec<Box<Entry>> m_entries;

    // where a name is among the entries, or where it belongs
    struct Place
    {
        usize idx;
        bool found;
    };

    // Looks `name` up by halving: the entries are sorted. A benchmark that sets a counter by name in its loop
    // pays for this on every iteration.
    auto place_of(Str name) const -> Place;

public:
    auto len() const -> usize { return m_entries.len(); }

    auto is_empty() const -> bool { return m_entries.is_empty(); }

    auto entries() const -> Entries { return Entries{m_entries.as_slice()}; }

    auto find(Str name) const -> Option<const Counter&>;
    auto find_mut(Str name) -> Option<Counter&>;

    // The counter called `name`. It is added with a value of zero when it is not there yet.
    auto get_or_insert(Str name) -> Counter&;

    // Sets the counter called `name`, adding it when it is not there yet.
    void set(Str name, Counter counter);

    // Makes room for the places of `additional` more counters. The counters themselves are allocated as they
    // are added.
    void reserve(usize additional) { m_entries.reserve(additional); }

    void clear() { m_entries.clear(); }

    auto clone() const -> UserCounters;

public:
    // Adds the values of `other` to the counters of the same name, and takes over the counters that are only in
    // `other`. This is how the counters of the threads of a run are combined.
    void increment(const UserCounters& other);

    // Turns the raw values into the reported ones, as the flags of each counter say.
    void finish(IterationCount iterations, f64 cpu_time, f64 num_threads);

    // whether both hold counters of exactly the same names
    auto same_names(const UserCounters& other) const -> bool;
};

// What a benchmark function is handed: the loop that is measured, the arguments of the instance being run, and
// the place results other than time are reported to.
//
//   static void copy(State& state)
//   {
//       auto src = make_input(usize(state.range(0)));
//       for (auto _ : state)
//       {
//           auto dst = src.clone();
//           do_not_optimize(dst);
//       }
//       state.set_bytes_processed(state.iterations() * state.range(0));
//   }
//
// Everything before the loop and after it is not timed. Inside the loop the state only counts: the clocks are
// read when the loop starts and when it ends.
//
// The state is aligned to a cache line, as upstream's is. MSVC warns that this pads the class, which it is for.
IB_WARNING_DISABLE_MSVC_PUSH(4324)
class IB_ALIGN_TO_CACHE_LINE State
{
    // the members the measured loop touches come first, so that they share the first cache line

    // while this is 0, `keep_running` and its relatives return false
    IterationCount m_total_iterations = 0;

    // the iterations a batch ran beyond the ones that were asked for
    IterationCount m_batch_leftover = 0;

    IterationCount m_max_iterations;

    bool m_started = false;
    bool m_finished = false;
    Skipped m_skipped = Skipped::No;

    Slice<const i64> m_range;
    ComplexityN m_complexity_n = 0;
    UserCounters m_counters;

    Str m_name;
    i32 m_thread_index;
    i32 m_threads;

    ThreadTimer* m_timer;
    ThreadManager* m_manager;

public:
    struct StateIterator;

    // A state is made by the runner, once per run and thread. `name` and `ranges` must outlive it. `timer` and
    // `manager` may be null for a state that is only read, like the one a set-up callback gets.
    State(Str name IB_LIFETIMEBOUND, IterationCount max_iters, Slice<const i64> ranges IB_LIFETIMEBOUND, i32 thread_i,
        i32 n_threads, ThreadTimer* timer IB_LIFETIMEBOUND, ThreadManager* manager IB_LIFETIMEBOUND);

    State(const State&) = IB_DECL_DELETE("a State belongs to one run of a benchmark");
    State& operator=(const State&) = IB_DECL_DELETE("a State belongs to one run of a benchmark");

public:
    // The measured loop, as a range: `for (auto _ : state)`. This is the cheapest form, the iteration count
    // lives in a register for the whole loop.
    IB_BENCH_ALWAYS_INLINE auto begin() IB_LIFETIMEBOUND -> StateIterator;
    IB_BENCH_ALWAYS_INLINE auto end() -> StateIterator;

    // The measured loop, as a condition: `while (state.keep_running())`. Returns true while another iteration
    // is to be run. The first call starts the timer and the call that returns false stops it.
    IB_BENCH_ALWAYS_INLINE auto keep_running() -> bool { return this->keep_running_internal(1, false); }

    // Like `keep_running`, for a body that runs `n` iterations per call. `n` must be positive. The loop may run
    // past the iteration count by less than one batch, `iterations` reports what was really run.
    IB_BENCH_ALWAYS_INLINE auto keep_running_batch(IterationCount n) -> bool
    {
        return this->keep_running_internal(n, true);
    }

    // Stops the timer until `resume_timing`. Only valid inside the measured loop. Both read the clocks, which
    // costs far more than a short loop body: prefer doing the untimed work outside of the loop.
    void pause_timing();
    void resume_timing();

    // Ends the run without a result. The benchmark is reported as skipped, with `reason`. The measured loop
    // stops at its next check, or does not start at all.
    void skip(Str reason);

    // Like `skip`, but the benchmark is reported as failed with `msg`.
    void skip_with_error(Str msg);

    auto skipped() const -> bool { return m_skipped != Skipped::No; }

    auto error_occurred() const -> bool { return m_skipped == Skipped::WithError; }

    // whether the measured loop is running right now
    auto in_timed_section() const -> bool { return m_started && !m_finished && !this->skipped(); }

    // Reports the time of one iteration, for a benchmark that was registered with `use_manual_time`.
    void set_iteration_time(f64 seconds);

    // The number of bytes the run processed in total. Reported as bytes per second.
    void set_bytes_processed(i64 bytes)
    {
        m_counters.set("bytes_per_second", Counter{f64(bytes), Counter::IS_RATE, Counter::OneK::Is1024});
    }

    auto bytes_processed() const -> i64
    {
        if (const auto counter = m_counters.find("bytes_per_second"))
        {
            return i64(counter->value);
        }
        return 0;
    }

    // The number of items the run processed in total. Reported as items per second.
    void set_items_processed(i64 items)
    {
        m_counters.set("items_per_second", Counter{f64(items), Counter::IS_RATE, Counter::OneK::Is1000});
    }

    auto items_processed() const -> i64
    {
        if (const auto counter = m_counters.find("items_per_second"))
        {
            return i64(counter->value);
        }
        return 0;
    }

    // The size of the input this run worked on, the N the complexity of the benchmark is fitted against.
    void set_complexity_n(ComplexityN complexity_n) { m_complexity_n = complexity_n; }

    auto complexity_length_n() const -> ComplexityN { return m_complexity_n; }

    // A note that is printed next to the result.
    void set_label(Str label);

    // Sets the counter called `name` to `value`. The flags say what becomes of the value when the run is
    // reported, see `Counter`: as it is, as a rate per second, per iteration, per thread, or inverted.
    //
    // The first call for a name adds the counter, which allocates. Do it before the loop. A counter that is
    // there keeps its place, so setting it again does not allocate, and neither does `counter`.
    void set_counter(Str name, f64 value, u32 flags = Counter::DEFAULTS, Counter::OneK one_k = Counter::OneK::Is1000)
    {
        m_counters.set(name, Counter{value, flags, one_k});
    }

    // The counter called `name`, to read it or to count in it: `state.counter("misses").value += 1.0`. It is
    // added with a value of zero when it is not there yet.
    auto counter(Str name) -> Counter& { return m_counters.get_or_insert(name); }

    // All counters this run reports, with the two rates of `set_bytes_processed` and `set_items_processed`
    // among them.
    auto counters() IB_LIFETIMEBOUND -> UserCounters& { return m_counters; }

    auto counters() const IB_LIFETIMEBOUND -> const UserCounters& { return m_counters; }

    // The argument at `idx` of the instance being run.
    auto range(usize idx = 0) const -> i64
    {
        // Not an `assert_` with its message: this is compiled into the benchmark, see range_out_of_bounds().
        if (idx >= m_range.len()) [[unlikely]]
        {
            this->range_out_of_bounds(idx);
        }
        return m_range.m_ptr[idx];
    }

    auto range_size() const -> usize { return m_range.len(); }

    // the number of threads the instance runs on, and which of them this is
    auto threads() const -> usize { return usize(m_threads); }

    auto thread_index() const -> usize { return usize(m_thread_index); }

    // The iterations run so far. After the loop, this is what the times are divided by.
    auto iterations() const -> IterationCount
    {
        if (!m_started) [[unlikely]]
        {
            return 0;
        }
        return m_max_iterations - m_total_iterations + m_batch_leftover;
    }

    // the iterations the loop is asked to run
    auto max_iterations() const -> IterationCount { return m_max_iterations; }

    // the name of the benchmark, without its arguments
    auto name() const -> Str { return m_name; }

private:
    void start_keep_running();
    void finish_keep_running();

    // Panics, for `range()`. It is a function of its own because a panic puts its message together on the stack
    // of the function it is written in, and `range()` is written into the benchmark that calls it. With the
    // message there, the frame of every benchmark that asks for an argument was 400 bytes larger than the
    // benchmark needed. A harness leaves the code it measures the way it would be without the harness.
    [[noreturn]]
    void range_out_of_bounds(usize idx) const;

    IB_BENCH_ALWAYS_INLINE auto keep_running_internal(IterationCount n, bool is_batch) -> bool
    {
        // m_total_iterations is 0 until start_keep_running() sets it
        if (m_total_iterations >= n) [[likely]]
        {
            m_total_iterations -= n;
            return true;
        }
        if (!m_started)
        {
            this->start_keep_running();
            if (!this->skipped() && m_total_iterations >= n)
            {
                m_total_iterations -= n;
                return true;
            }
        }
        // for a run that is not batched, m_total_iterations is 0 by now
        if (is_batch && m_total_iterations != 0)
        {
            m_batch_leftover = n - m_total_iterations;
            m_total_iterations = 0;
            return true;
        }
        this->finish_keep_running();
        return false;
    }
};
IB_WARNING_DISABLE_MSVC_POP

struct IB_GSL_POINTER State::StateIterator
{
    // what `*it` yields: nothing, the loop variable only exists to be ignored
    struct [[maybe_unused]] Value
    {
    };

    IterationCount m_cached = 0;
    State* m_parent = nullptr;

public:
    IB_BENCH_ALWAYS_INLINE StateIterator() = default;

    IB_BENCH_ALWAYS_INLINE explicit StateIterator(State* st IB_LIFETIMEBOUND)
        : m_cached{st->skipped() ? 0 : st->m_max_iterations}, m_parent{st}
    {
    }

    IB_BENCH_ALWAYS_INLINE auto operator*() const -> Value { return Value{}; }

    IB_BENCH_ALWAYS_INLINE auto operator++() IB_LIFETIMEBOUND->StateIterator&
    {
        --m_cached;
        return *this;
    }

    IB_BENCH_ALWAYS_INLINE auto operator!=(const StateIterator&) const -> bool
    {
        if (m_cached != 0) [[likely]]
        {
            return true;
        }
        m_parent->finish_keep_running();
        return false;
    }
};

inline IB_BENCH_ALWAYS_INLINE auto State::begin() IB_LIFETIMEBOUND -> StateIterator
{
    return StateIterator{this};
}

inline IB_BENCH_ALWAYS_INLINE auto State::end() -> StateIterator
{
    // `end` is evaluated after `begin` and right before the first iteration: this is where the timer starts
    this->start_keep_running();
    return StateIterator{};
}

// Pauses the timer of `state` for as long as it lives.
class ScopedPauseTiming
{
    State& m_state;

public:
    explicit ScopedPauseTiming(State& state IB_LIFETIMEBOUND) : m_state{state} { m_state.pause_timing(); }

    ~ScopedPauseTiming()
    {
        if (!m_state.skipped())
        {
            m_state.resume_timing();
        }
    }

    ScopedPauseTiming(const ScopedPauseTiming&) = IB_DECL_DELETE("a ScopedPauseTiming resumes exactly once");
    ScopedPauseTiming& operator=(const ScopedPauseTiming&) = IB_DECL_DELETE("a ScopedPauseTiming resumes exactly once");
};

}  // namespace ib::bench
