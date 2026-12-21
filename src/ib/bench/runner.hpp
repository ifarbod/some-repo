// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/benchmark_runner.h, src/mutex.h, src/thread_manager.h and the Run
// type of include/benchmark/reporter.h to the ib standard library (no STL). See docs/THIRD_PARTY.md.

#pragma once

#include "ib/bench/registry.hpp"
#include "ib/bench/state.hpp"
#include "ib/bench/timer.hpp"
#include "ib/sync/condvar.hpp"
#include "ib/sync/mutex.hpp"

namespace ib::bench
{

// The point where the threads of a run meet: `wait` returns once every thread of the run has called it. The
// threads meet twice, before they start their timers and after they stopped them, so that all of them measure
// while all of them work.
class Barrier
{
    sync::Mutex m_lock;
    sync::Condvar m_phase_condition;
    i32 m_running_threads IB_GUARDED_BY(m_lock);

    i32 m_phase_number IB_GUARDED_BY(m_lock) = 0;

    // how many threads have entered the barrier in this phase
    i32 m_entered IB_GUARDED_BY(m_lock) = 0;

public:
    explicit Barrier(i32 num_threads);

    Barrier(const Barrier&) = IB_DECL_DELETE("the threads of a run share one Barrier");
    Barrier& operator=(const Barrier&) = IB_DECL_DELETE("the threads of a run share one Barrier");

public:
    // Called by each thread. Returns true in the last thread to arrive, false in the others.
    auto wait() -> bool;

    // Called by a thread that leaves the run for good, so that the others stop waiting for it.
    void remove_thread();

private:
    bool create_barrier(sync::Mutex::Guard& guard) IB_REQUIRES(m_lock, guard);
};

// What the threads of one run share: the barrier they start and stop at, and the results they add up.
class ThreadManager
{
public:
    struct Result
    {
        IterationCount iterations = 0;
        f64 real_time_used = 0.0;
        f64 cpu_time_used = 0.0;
        f64 manual_time_used = 0.0;
        i64 complexity_n = 0;
        String report_label;
        String skip_message;
        Skipped skipped = Skipped::No;
        UserCounters counters;
    };

private:
    sync::Mutex m_benchmark_mutex;
    Barrier m_start_stop_barrier;

public:
    // only read and written with `benchmark_mutex` held
    IB_GUARDED_BY(m_benchmark_mutex) Result results;

public:
    explicit ThreadManager(i32 num_threads);

    IB_RETURN_CAPABILITY(m_benchmark_mutex) auto benchmark_mutex() const IB_LIFETIMEBOUND->const sync::Mutex&
    {
        return m_benchmark_mutex;
    }

    auto start_stop_barrier() -> bool { return m_start_stop_barrier.wait(); }

    void notify_thread_complete() { m_start_stop_barrier.remove_thread(); }
};

// How long a benchmark runs for: a least time, or a fixed number of iterations. This is what
// `--benchmark_min_time` holds.
struct BenchTime
{
    enum class Tag
    {
        Unspecified,
        Iters,
        Time,
    };

    Tag tag = Tag::Unspecified;
    IterationCount iters = 0;
    f64 time = 0.0;

public:
    static auto of_time(f64 seconds) -> BenchTime { return BenchTime{Tag::Time, 0, seconds}; }

    static auto of_iters(IterationCount n) -> BenchTime { return BenchTime{Tag::Iters, n, 0.0}; }
};

// Parses the value of `--benchmark_min_time`: "<float>s" is a time in seconds, "<integer>x" a number of
// iterations. A float without a suffix is taken as seconds, as upstream still does. An empty value is a time of
// zero. Returns nothing for a value that is neither.
auto parse_bench_min_time(Str value) -> Option<BenchTime>;

// the least time a repetition runs for when nothing else is said, in seconds
constexpr f64 DEFAULT_MIN_TIME = 0.5;

// The most that `--benchmark_stack_offset` moves the frames of the benchmark functions down the stack: a page,
// which covers every place a frame can have relative to a cache line and to a page.
//
// A `State` is aligned to a cache line, so the frame of the runner that holds it is, and a benchmark function is
// always called from the same place relative to the cache lines, whatever the stack looks like above. A loop
// that writes to its frame can run a tenth faster or slower for that place alone. The offset is how to see what
// the place is worth, see docs/BENCHMARKING.md.
constexpr usize MAX_STACK_OFFSET = 4096;

class Instance;
struct RunResults;

// Is told what every instance produced, as soon as its last repetition is done and before any of it is
// reported: all the repetitions and the aggregates over them, whether or not the reports show them. For tools
// and tests that need the results themselves and not their text.
struct ResultsObserver
{
    void (*fun)(void* ctx, const Instance& instance, const RunResults& results) = nullptr;
    void* ctx = nullptr;
};

// What the runner takes from the command line. The defaults are the defaults of the flags.
struct RunOptions
{
    BenchTime min_time = BenchTime::of_time(DEFAULT_MIN_TIME);
    f64 min_warmup_time = 0.0;
    i32 repetitions = 1;
    bool report_aggregates_only = false;
    bool display_aggregates_only = false;

    // How many bytes further down the stack the frames of the benchmark functions are, see `MAX_STACK_OFFSET`.
    usize stack_offset = 0;

    // the clocks the runs are timed with, a test passes a clock of its own here
    Clock clock = Clock::system();

    // not called when its function is null
    ResultsObserver observer;
};

// The result of one repetition of an instance, or an aggregate that was computed over the repetitions.
struct Run
{
    enum class RunType
    {
        Iteration,
        Aggregate,
    };

    // the repetition index of an aggregate, which belongs to no single repetition
    static constexpr i64 NO_REPETITION_INDEX = -1;

    BenchmarkName run_name;
    i64 family_index = 0;
    i64 per_family_instance_index = 0;
    RunType run_type = RunType::Iteration;
    String aggregate_name;
    StatisticUnit aggregate_unit = StatisticUnit::Time;
    String report_label;
    Skipped skipped = Skipped::No;
    String skip_message;

    // the iterations of all the threads together
    IterationCount iterations = 1;
    i64 threads = 1;
    i64 repetition_index = 0;
    i64 repetitions = 0;
    TimeUnit time_unit = TimeUnit::Nanosecond;

    // seconds, over all the iterations
    f64 real_accumulated_time = 0.0;
    f64 cpu_accumulated_time = 0.0;

    // the complexity the family asked for, and the N this run reported
    bool use_real_time_for_initial_big_o = false;
    BigO complexity = BigO::None;
    BigOFunc complexity_lambda = nullptr;
    ComplexityN complexity_n = 0;

    // the aggregates the instance wants computed over its repetitions
    Slice<const Statistics> statistics;

    // set on the two reports a complexity fit produces
    bool report_big_o = false;
    bool report_rms = false;

    UserCounters counters;

public:
    // the name of the instance, with "_<aggregate>" appended on an aggregate
    auto benchmark_name() const -> String;

    // the time of one iteration, in `time_unit`
    auto get_adjusted_real_time() const -> f64;
    auto get_adjusted_cpu_time() const -> f64;

    auto clone() const -> Run;
};

// The runs of one family, collected for the complexity fit that follows its last instance.
struct PerFamilyRunReports
{
    i32 num_runs_total = 0;
    i32 num_runs_done = 0;
    Vec<Run> runs;
};

// Everything one instance produced.
struct RunResults
{
    Vec<Run> non_aggregates;
    Vec<Run> aggregates_only;

    bool display_report_aggregates_only = false;
    bool file_report_aggregates_only = false;
};

// Runs one instance: finds an iteration count that takes long enough, runs the repetitions with it and collects
// their reports.
//
// The count starts at one iteration. While a run comes out too short, the next one gets more: ten times as many
// as long as the last run took under a tenth of the least time, after that as many as the last run's rate says
// will take 1.4 times the least time. The run that is long enough is the one that is reported. Later
// repetitions reuse its count.
class Runner
{
    struct IterationResults
    {
        ThreadManager::Result results;
        IterationCount iters = 0;
        f64 seconds = 0.0;
    };

    RunResults m_results;

    const Instance* m_b;
    PerFamilyRunReports* m_reports_for_family;

    f64 m_min_time;
    f64 m_min_warmup_time;
    bool m_warmup_done;
    i32 m_repeats;
    bool m_has_explicit_iteration_count;

    i32 m_num_repetitions_done = 0;

    // kept between repetitions: only the first one has to search for it
    IterationCount m_iters;

    usize m_stack_offset;

    Clock m_clock;

public:
    // `b` and `reports_for_family` (which may be null) must outlive the runner
    Runner(const Instance& b IB_LIFETIMEBOUND, const RunOptions& opts,
        PerFamilyRunReports* reports_for_family IB_LIFETIMEBOUND);

public:
    auto num_repeats() const -> i32 { return m_repeats; }

    auto has_repeats_remaining() const -> bool { return m_repeats != m_num_repetitions_done; }

    void do_one_repetition();

    // The reports of all the repetitions. Call it once, after the last repetition.
    auto take_results() -> RunResults;

    auto reports_for_family() const -> PerFamilyRunReports* { return m_reports_for_family; }

    auto min_time() const -> f64 { return m_min_time; }

    auto has_explicit_iters() const -> bool { return m_has_explicit_iteration_count; }

    auto iters() const -> IterationCount { return m_iters; }

private:
    auto do_n_iterations() -> IterationResults;
    auto predict_num_iters_needed(const IterationResults& i) const -> IterationCount;
    auto should_report_iteration_results(const IterationResults& i) const -> bool;
    auto min_time_to_apply() const -> f64;
    void run_warm_up();
};

}  // namespace ib::bench
