// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/benchmark_runner.cc, src/mutex.h, src/thread_manager.h and the
// Run members of src/reporter.cc to the ib standard library (no STL). See docs/THIRD_PARTY.md.

#include "ib/bench/runner.hpp"

#include "ib/bench/stats.hpp"
#include "ib/thread/join_handle.hpp"

#if COMPILER(MSVC) && !COMPILER(CLANG)
#include <malloc.h>
#endif

namespace ib::bench
{

// MARK: Barrier

Barrier::Barrier(i32 num_threads) : m_running_threads{num_threads} {}

auto Barrier::wait() -> bool
{
    auto guard = m_lock.lock();
    const auto last_thread = this->create_barrier(guard);
    if (last_thread)
    {
        m_phase_condition.notify_all();
    }
    return last_thread;
}

void Barrier::remove_thread()
{
    const auto guard = m_lock.lock();
    m_running_threads -= 1;
    if (m_entered != 0)
    {
        m_phase_condition.notify_all();
    }
}

// Enters the barrier and waits until every other thread has entered it too. Returns true in the last thread to
// enter.
auto Barrier::create_barrier(sync::Mutex::Guard& guard) -> bool
{
    ib::assert_(m_entered < m_running_threads, "Barrier: more threads entered({}) than are running({})", m_entered,
        m_running_threads);
    m_entered += 1;

    if (m_entered < m_running_threads)
    {
        // wait for the other threads to enter
        const auto phase_number_cp = m_phase_number;

        // TODO(iFarbod): can we use `m_phase_condition.wait_while` again like before?
        // m_phase_condition.wait_while(
            // guard, [&] { return !(m_phase_number > phase_number_cp || m_entered == m_running_threads); });

        while (!(m_phase_number > phase_number_cp || m_entered == m_running_threads))
        {
            m_phase_condition.wait(guard);
        }

        if (m_phase_number > phase_number_cp)
        {
            return false;
        }
        // else a thread has left in error, and this one turned out to be the last
    }

    // the last thread has reached the barrier
    m_phase_number += 1;
    m_entered = 0;
    return true;
}

// MARK: ThreadManager

ThreadManager::ThreadManager(i32 num_threads) : m_start_stop_barrier{num_threads} {}

// MARK: BenchTime

// a string of decimal digits as a count, nothing when it is anything else or does not fit
static auto parse_decimal(Str s) -> Option<IterationCount>
{
    if (s.is_empty() || s.len() > 18)
    {
        return {};
    }

    auto res = IterationCount{0};
    for (auto i = usize{0}; i < s.len(); ++i)
    {
        const auto c = s[i];
        if (c < '0' || c > '9')
        {
            return {};
        }
        res = res * 10 + (c - '0');
    }
    return res;
}

auto parse_bench_min_time(Str value) -> Option<BenchTime>
{
    if (value.is_empty())
    {
        return BenchTime::of_time(0.0);
    }

    const auto last = value[value.len() - 1];
    const auto body = value[{0, value.len() - 1}];

    if (last == 'x')
    {
        const auto iters = parse_decimal(body);
        if (iters.is_none() || *iters == 0)
        {
            return {};
        }
        return BenchTime::of_iters(*iters);
    }

    const auto seconds = (last == 's' ? body : value).parse<f64>();
    if (seconds.is_none() || !(*seconds >= 0.0))
    {
        return {};
    }
    return BenchTime::of_time(*seconds);
}

// MARK: Run

auto Run::benchmark_name() const -> String
{
    auto name = run_name.str();
    if (run_type == RunType::Aggregate)
    {
        name.push('_');
        name.push_str(aggregate_name.as_str());
    }
    return name;
}

auto Run::get_adjusted_real_time() const -> f64
{
    auto new_time = real_accumulated_time * bench::time_unit_multiplier(time_unit);
    if (iterations != 0)
    {
        new_time /= f64(iterations);
    }
    return new_time;
}

auto Run::get_adjusted_cpu_time() const -> f64
{
    auto new_time = cpu_accumulated_time * bench::time_unit_multiplier(time_unit);
    if (iterations != 0)
    {
        new_time /= f64(iterations);
    }
    return new_time;
}

auto Run::clone() const -> Run
{
    auto res = Run{};
    res.run_name = run_name.clone();
    res.family_index = family_index;
    res.per_family_instance_index = per_family_instance_index;
    res.run_type = run_type;
    res.aggregate_name = aggregate_name.clone();
    res.aggregate_unit = aggregate_unit;
    res.report_label = report_label.clone();
    res.skipped = skipped;
    res.skip_message = skip_message.clone();
    res.iterations = iterations;
    res.threads = threads;
    res.repetition_index = repetition_index;
    res.repetitions = repetitions;
    res.time_unit = time_unit;
    res.real_accumulated_time = real_accumulated_time;
    res.cpu_accumulated_time = cpu_accumulated_time;
    res.use_real_time_for_initial_big_o = use_real_time_for_initial_big_o;
    res.complexity = complexity;
    res.complexity_lambda = complexity_lambda;
    res.complexity_n = complexity_n;
    res.statistics = statistics;
    res.report_big_o = report_big_o;
    res.report_rms = report_rms;
    res.counters = counters.clone();
    return res;
}

// MARK: Runner

// no benchmark is given more iterations than this, however short it is
static constexpr IterationCount MAX_ITERATIONS = 1000000000000;

static auto create_run_report(
    const Instance& b, const ThreadManager::Result& results, f64 seconds, i64 repetition_index, i64 repeats) -> Run
{
    auto report = Run{};

    report.run_name = b.name().clone();
    report.family_index = b.family_index();
    report.per_family_instance_index = b.per_family_instance_index();
    report.skipped = results.skipped;
    report.skip_message = results.skip_message.clone();
    report.report_label = results.report_label.clone();
    // the total over all the threads
    report.iterations = results.iterations;
    report.time_unit = b.time_unit();
    report.threads = b.threads();
    report.repetition_index = repetition_index;
    report.repetitions = repeats;

    if (report.skipped == Skipped::No)
    {
        report.real_accumulated_time = b.use_manual_time() ? results.manual_time_used : results.real_time_used;
        report.use_real_time_for_initial_big_o = b.use_manual_time();
        report.cpu_accumulated_time = results.cpu_time_used;
        report.complexity_n = results.complexity_n;
        report.complexity = b.complexity();
        report.complexity_lambda = b.complexity_lambda();
        report.statistics = b.statistics();
        report.counters = results.counters.clone();

        // The CPU time is the total of all the threads. Dividing a counter by it would give a rate per thread,
        // so a counter that is a rate of the whole run is divided by the time of one thread.
        const auto thread_seconds = seconds / f64(b.threads());
        report.counters.finish(results.iterations, thread_seconds, f64(b.threads()));
    }
    return report;
}

// Calls the benchmark function with a block of `offset` bytes between the frame of the runner and its own. The
// frame of the runner ends at a multiple of 64 bytes, because it holds a `State`. Without the block the frame
// of a benchmark function begins at the same place relative to the cache lines in every run, and the block is
// what moves it: by `offset` exactly, for an offset that is a multiple of the alignment of the stack.
//
// A function of its own, and not inlined: the runner then calls every benchmark function from here, whatever
// the offset, and the frames of two offsets differ by nothing but the block.
#if COMPILER(GCC) || COMPILER(CLANG)
[[gnu::noinline]]
#elif COMPILER(MSVC)
__declspec(noinline)
#endif
static void run_at_stack_offset(const Benchmark& benchmark, State& st, usize offset)
{
    // one byte more than the offset, so that the block is never empty
#if COMPILER(GCC) || COMPILER(CLANG)
    auto* block = static_cast<volatile char*>(__builtin_alloca(offset + 1));
#else
    auto* block = static_cast<volatile char*>(_alloca(offset + 1));
#endif
    block[0] = 0;
    benchmark.run(st);
    // The block is written to after the call as well. A call that is the last thing a function does can be made
    // a jump, and the block would be given back before it.
    block[offset] = 0;
}

// Runs one thread of the benchmark for `iters` iterations and adds what it measured to the results the threads
// of the run share.
static void run_in_thread(const Instance& b, IterationCount iters, i32 thread_id, ThreadManager& manager,
    const Clock& clock, usize stack_offset)
{
    auto timer = ThreadTimer{clock, b.measure_process_cpu_time()};

    auto st = State{b.name().function_name.as_str(), iters, b.args(), thread_id, b.threads(), &timer, &manager};
    run_at_stack_offset(b.benchmark(), st, stack_offset);

    if (!(st.skipped() || st.iterations() >= st.max_iterations()))
    {
        st.skip_with_error("The benchmark didn't run, nor was it explicitly skipped. Please call `State::skip` or "
                           "`State::skip_with_error` in your benchmark as appropriate.");
    }

    {
        const auto guard = manager.benchmark_mutex().lock();
        auto& results = manager.results;
        results.iterations += st.iterations();
        results.cpu_time_used += timer.cpu_time_used();
        results.real_time_used += timer.real_time_used();
        results.manual_time_used += timer.manual_time_used();
        results.complexity_n += st.complexity_length_n();
        results.counters.increment(st.counters());
    }
    manager.notify_thread_complete();
}

static auto compute_min_time(const Instance& b, const BenchTime& iters_or_time) -> f64
{
    if (!detail::is_zero(b.min_time()))
    {
        return b.min_time();
    }
    // the flag gave a number of iterations, so the least time is the default one
    if (iters_or_time.tag == BenchTime::Tag::Iters)
    {
        return DEFAULT_MIN_TIME;
    }
    return iters_or_time.time;
}

static auto compute_iters(const Instance& b, const BenchTime& iters_or_time) -> IterationCount
{
    if (b.iterations() != 0)
    {
        return b.iterations();
    }
    ib::assert_(iters_or_time.tag == BenchTime::Tag::Iters, "Runner: no iteration count was given");
    return iters_or_time.iters;
}

Runner::Runner(const Instance& b, const RunOptions& opts, PerFamilyRunReports* reports_for_family)
    : m_b{&b}
    , m_reports_for_family{reports_for_family}
    , m_min_time{compute_min_time(b, opts.min_time)}
    , m_min_warmup_time{(!detail::is_zero(b.min_time()) && b.min_warmup_time() > 0.0) ? b.min_warmup_time()
                                                                                      : opts.min_warmup_time}
    , m_warmup_done{!(m_min_warmup_time > 0.0)}
    , m_repeats{b.repetitions() != 0 ? b.repetitions() : opts.repetitions}
    , m_has_explicit_iteration_count{b.iterations() != 0 || opts.min_time.tag == BenchTime::Tag::Iters}
    , m_iters{m_has_explicit_iteration_count ? compute_iters(b, opts.min_time) : 1}
    , m_stack_offset{opts.stack_offset}
    , m_clock{opts.clock}
{
    ib::assert_(m_stack_offset <= MAX_STACK_OFFSET, "Runner: stack_offset(={}) must be at most {}", m_stack_offset,
        MAX_STACK_OFFSET);

    m_results.display_report_aggregates_only = opts.report_aggregates_only || opts.display_aggregates_only;
    m_results.file_report_aggregates_only = opts.report_aggregates_only;

    // what the benchmark asked for itself wins over the flags
    if (b.report_mode() != ReportMode::UNSPECIFIED)
    {
        m_results.display_report_aggregates_only = (b.report_mode() & ReportMode::DISPLAY_AGGREGATES_ONLY) != 0;
        m_results.file_report_aggregates_only = (b.report_mode() & ReportMode::FILE_AGGREGATES_ONLY) != 0;
    }
}

auto Runner::do_n_iterations() -> IterationResults
{
    auto manager = ThreadManager{m_b->threads()};

    {
        // All threads but one run in threads of their own, and one runs right here: a benchmark that asks for
        // one thread starts none. The others have to be started first, or this thread would wait at the barrier
        // for threads that do not exist yet. The scope joins them.
        auto others = thread::Scope{};
        for (auto thread_id = 1; thread_id < m_b->threads(); ++thread_id)
        {
            others.spawn([this, thread_id, &manager]
                { run_in_thread(*m_b, m_iters, thread_id, manager, m_clock, m_stack_offset); });
        }
        run_in_thread(*m_b, m_iters, 0, manager, m_clock, m_stack_offset);
    }

    auto i = IterationResults{};
    {
        const auto guard = manager.benchmark_mutex().lock();
        i.results = mem::move(manager.results);
    }

    // with keep_running_batch a benchmark can run more iterations than it was asked to, so the count comes from
    // the results
    i.iters = i.results.iterations / m_b->threads();

    // the decisions are based on CPU time, unless the benchmark asked for another clock
    i.seconds = i.results.cpu_time_used;
    if (m_b->use_manual_time())
    {
        i.seconds = i.results.manual_time_used;
    }
    else if (m_b->use_real_time())
    {
        i.seconds = i.results.real_time_used;
    }

    return i;
}

auto Runner::predict_num_iters_needed(const IterationResults& i) const -> IterationCount
{
    // how much the iteration count has to grow by, with one nanosecond as the least time a run can have taken
    auto multiplier = this->min_time_to_apply() * 1.4 / cmp::max(i.seconds, 1e-9);

    // If the last run took at least 10% of the least time, the multiplier is used as it is. A shorter run is
    // not a measurement to extrapolate that far from: the count grows tenfold instead.
    const auto is_significant = (i.seconds / this->min_time_to_apply()) > 0.1;
    multiplier = is_significant ? multiplier : 10.0;

    // round up, and always move forward by at least one iteration
    const auto max_next_iters =
        IterationCount(__builtin_round(cmp::max(multiplier * f64(i.iters), f64(i.iters) + 1.0)));

    return cmp::min(max_next_iters, MAX_ITERATIONS);
}

auto Runner::should_report_iteration_results(const IterationResults& i) const -> bool
{
    // A run is reported when it took long enough, or when there is no point in running it again.
    return i.results.skipped != Skipped::No ||
           // too many iterations already
           i.iters >= MAX_ITERATIONS ||
           // the elapsed time is large enough
           i.seconds >= this->min_time_to_apply() ||
           // CPU time is what is measured, but the wall clock ran far beyond the least time: the benchmark mostly
           // waits. Times the benchmark reports itself are exempt.
           (i.results.real_time_used >= 5 * this->min_time_to_apply() && !m_b->use_manual_time());
}

auto Runner::min_time_to_apply() const -> f64
{
    // the warm-up runs through the same machinery as the measurement, with its own least time
    return m_warmup_done ? m_min_time : m_min_warmup_time;
}

void Runner::run_warm_up()
{
    // The iteration count the warm-up ends with is not carried over to the measurement: warm-up iterations can
    // be much slower than the ones that follow, so it would be a poor first guess.
    const auto i_backup = m_iters;

    for (;;)
    {
        m_b->setup();
        const auto i_warmup = this->do_n_iterations();
        m_b->teardown();

        if (this->should_report_iteration_results(i_warmup))
        {
            m_warmup_done = true;
            m_iters = i_backup;
            break;
        }

        // The warm-up grows its iteration count the way the measurement does. Running it differently would
        // make it hard to say what a given warm-up time buys.
        m_iters = this->predict_num_iters_needed(i_warmup);
        ib::assert_(m_iters > i_warmup.iters, "Runner: the warm-up did not move to a larger iteration count");
    }
}

void Runner::do_one_repetition()
{
    ib::assert_(this->has_repeats_remaining(), "Runner: all the repetitions are done already");

    const auto is_the_first_repetition = m_num_repetitions_done == 0;

    // After the warm-up the runner is in the state it would be in without one, but for `m_warmup_done`.
    if (!m_warmup_done)
    {
        this->run_warm_up();
    }

    // The iteration count grows until the results are significant. That run is the one reported. With
    // repetitions the count is only searched for in the first one, the others reuse it.
    auto i = IterationResults{};
    for (;;)
    {
        m_b->setup();
        i = this->do_n_iterations();
        m_b->teardown();

        const auto results_are_significant =
            !is_the_first_repetition || m_has_explicit_iteration_count || this->should_report_iteration_results(i);
        if (results_are_significant)
        {
            break;
        }

        // too short: estimate a count that should be enough, and run again
        m_iters = this->predict_num_iters_needed(i);
        ib::assert_(m_iters > i.iters, "Runner: the search did not move to a larger iteration count");
    }

    auto report = create_run_report(*m_b, i.results, i.seconds, m_num_repetitions_done, m_repeats);

    if (m_reports_for_family != nullptr)
    {
        m_reports_for_family->num_runs_done += 1;
        if (report.skipped == Skipped::No)
        {
            m_reports_for_family->runs.push(report.clone());
        }
    }

    m_results.non_aggregates.push(mem::move(report));

    m_num_repetitions_done += 1;
}

auto Runner::take_results() -> RunResults
{
    ib::assert_(!this->has_repeats_remaining(), "Runner: not all the repetitions have run yet");

    // the aggregates over the repetitions of this instance
    m_results.aggregates_only = bench::compute_stats(m_results.non_aggregates.as_slice());

    return mem::move(m_results);
}

}  // namespace ib::bench
