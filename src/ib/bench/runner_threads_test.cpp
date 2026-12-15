// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/runner.hpp"
#include "ib/bench/sysinfo.hpp"
#include "ib/bench/testing.hpp"
#include "ib/sync/atomic.hpp"
#include "ib/test/test.hpp"
#include "ib/thread/join_handle.hpp"

// A benchmark on several threads. The threads are real ones, the clocks are not: every thread has a wall clock
// and a CPU clock of its own, which only it moves. An iteration takes a thread 1/1024 s of wall time and half
// of that of CPU time, so what a run reports does not depend on how the threads were scheduled.

namespace ib::bench::test
{

using testing::FakeThreadClock;

static constexpr f64 THREAD_REAL_PER_ITERATION = 1.0 / 1024.0;
static constexpr f64 THREAD_CPU_PER_ITERATION = 1.0 / 2048.0;

static constexpr usize MAX_THREADS = 16;

// what the threads of a run tell the test: how often the benchmark was called on each thread index, and what
// it was told about the run
struct ThreadProbe
{
    sync::Atomic<u32> calls[MAX_THREADS];
    sync::Atomic<u32> wrong_thread_counts;

public:
    void reset()
    {
        for (auto& count : calls)
        {
            count.store(0);
        }
        wrong_thread_counts.store(0);
    }
};

static auto thread_probe() -> ThreadProbe&
{
    static auto probe = ThreadProbe{};
    return probe;
}

static void spend_on_this_thread()
{
    FakeThreadClock::advance(THREAD_REAL_PER_ITERATION, THREAD_CPU_PER_ITERATION);
}

// Runs the first instance of `reg` through all its repetitions on the per-thread clocks.
static auto run_threads(const Registry& reg, const RunOptions& base = RunOptions{}) -> RunResults
{
    thread_probe().reset();

    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err), "the registry expands");
    ib::assert_(!instances.is_empty(), "the registry holds an instance");

    auto opts = RunOptions{};
    opts.min_time = base.min_time;
    opts.repetitions = base.repetitions;
    opts.clock = FakeThreadClock::clock();

    auto runner = Runner{instances[0], opts, nullptr};
    while (runner.has_repeats_remaining())
    {
        runner.do_one_repetition();
    }
    return runner.take_results();
}

// MARK: the threads of a run

static void body_records_its_thread(State& state)
{
    auto& probe = thread_probe();
    probe.calls[state.thread_index()].fetch_add(1);
    if (state.threads() != usize(state.range(0)))
    {
        probe.wrong_thread_counts.fetch_add(1);
    }

    for (auto _ : state)
    {
        spend_on_this_thread();
    }
}

IB_TEST(threads_call_the_benchmark_once_on_each_thread)
{
    const usize counts[] = {1, 2, 4, 7};
    for (const auto n : counts)
    {
        auto reg = Registry{};
        reg.add("threads", body_records_its_thread).arg(i64(n)).threads(n).iterations(8);
        const auto results = run_threads(reg);

        // every index from 0 to n - 1 once, and no other
        for (auto i = usize{0}; i < MAX_THREADS; ++i)
        {
            ib::assert_eq(thread_probe().calls[i].load(), i < n ? 1U : 0U);
        }
        ib::assert_eq(thread_probe().wrong_thread_counts.load(), 0U);
        ib::assert_eq(results.non_aggregates.len(), 1U);
        ib::assert_eq(results.non_aggregates[0].threads, i64(n));
    }
}

IB_TEST(threads_are_named_in_the_report)
{
    auto reg = Registry{};
    reg.add("threads", body_records_its_thread).arg(4).threads(4).iterations(8);
    const auto results = run_threads(reg);

    ib::assert_eq(results.non_aggregates[0].benchmark_name(), Str{"threads/4/iterations:8/threads:4"});
}

IB_TEST(threads_iterations_and_times_are_summed)
{
    auto reg = Registry{};
    reg.add("threads", body_records_its_thread).arg(4).threads(4).iterations(64);
    const auto results = run_threads(reg);
    const auto& run = results.non_aggregates[0];

    // every thread runs the iterations that were asked for
    ib::assert_eq(run.iterations, IterationCount{4 * 64});
    ib::assert_eq(run.real_accumulated_time, 4.0 * 64.0 * THREAD_REAL_PER_ITERATION);
    ib::assert_eq(run.cpu_accumulated_time, 4.0 * 64.0 * THREAD_CPU_PER_ITERATION);

    // so the time of one iteration is what it takes one thread, however many threads there are
    ib::assert_eq(run.get_adjusted_real_time(), THREAD_REAL_PER_ITERATION * 1e9);
    ib::assert_eq(run.get_adjusted_cpu_time(), THREAD_CPU_PER_ITERATION * 1e9);
}

IB_TEST(threads_share_the_least_time)
{
    // The least time is CPU time, and it is the CPU time of all threads together. At 1/2048 s of it an iteration
    // a single thread tries 1, 10, 100, 1000 and settles on 1434 iterations. Four threads fill the same half
    // second four times as fast: 1, 10, 100, 358.
    {
        auto reg = Registry{};
        reg.add("threads", body_records_its_thread).arg(1).threads(1);
        const auto results = run_threads(reg);
        ib::assert_eq(results.non_aggregates[0].iterations, IterationCount{1434});
        ib::assert_eq(thread_probe().calls[0].load(), 5U);
    }
    {
        auto reg = Registry{};
        reg.add("threads", body_records_its_thread).arg(4).threads(4);
        const auto results = run_threads(reg);
        ib::assert_eq(results.non_aggregates[0].iterations, IterationCount{4 * 358});
        for (auto i = usize{0}; i < 4; ++i)
        {
            ib::assert_eq(thread_probe().calls[i].load(), 4U);
        }
    }
}

IB_TEST(threads_repetitions_run_on_the_same_threads)
{
    auto reg = Registry{};
    reg.add("threads", body_records_its_thread).arg(3).threads(3).iterations(4).repeats(5);
    const auto results = run_threads(reg);

    ib::assert_eq(results.non_aggregates.len(), 5U);
    for (auto i = usize{0}; i < 3; ++i)
    {
        ib::assert_eq(thread_probe().calls[i].load(), 5U);
    }
    for (const auto& run : results.non_aggregates)
    {
        ib::assert_eq(run.iterations, IterationCount{3 * 4});
        ib::assert_eq(run.threads, i64{3});
    }

    // the aggregates are over the repetitions, as with one thread
    ib::assert_eq(results.aggregates_only.len(), 6U);
    ib::assert_eq(results.aggregates_only[0].threads, i64{3});
}

static void body_keep_running(State& state)
{
    thread_probe().calls[state.thread_index()].fetch_add(1);
    while (state.keep_running())
    {
        spend_on_this_thread();
    }
}

static void body_keep_running_batch(State& state)
{
    thread_probe().calls[state.thread_index()].fetch_add(1);
    while (state.keep_running_batch(8))
    {
        for (auto i = 0; i < 8; ++i)
        {
            spend_on_this_thread();
        }
    }
}

IB_TEST(threads_run_every_kind_of_loop)
{
    {
        auto reg = Registry{};
        reg.add("threads", body_keep_running).threads(4).iterations(32);
        const auto results = run_threads(reg);
        ib::assert_eq(results.non_aggregates[0].iterations, IterationCount{4 * 32});
        ib::assert_eq(results.non_aggregates[0].cpu_accumulated_time, 4.0 * 32.0 * THREAD_CPU_PER_ITERATION);
    }
    {
        // 20 iterations in batches of 8 are 24
        auto reg = Registry{};
        reg.add("threads", body_keep_running_batch).threads(4).iterations(20);
        const auto results = run_threads(reg);
        ib::assert_eq(results.non_aggregates[0].iterations, IterationCount{4 * 24});
        ib::assert_eq(results.non_aggregates[0].cpu_accumulated_time, 4.0 * 24.0 * THREAD_CPU_PER_ITERATION);
    }
}

// MARK: counters

static void body_counters(State& state)
{
    for (auto _ : state)
    {
        spend_on_this_thread();
    }
    state.set_counter("plain", 1.0);
    state.set_counter("average", 1.0, Counter::AVG_THREADS);
    state.set_counter("rate", 1.0, Counter::IS_RATE);
    state.set_counter("average_rate", 1.0, Counter::AVG_THREADS_RATE);
    state.set_counter("index", f64(state.thread_index()));
    state.set_items_processed(state.iterations());
}

IB_TEST(threads_counters_are_summed_over_the_threads)
{
    auto reg = Registry{};
    reg.add("threads", body_counters).threads(4).iterations(64);
    const auto results = run_threads(reg);
    const auto& counters = results.non_aggregates[0].counters;

    // what every thread reported, added up
    ib::assert_eq(counters.find("plain")->value, 4.0);
    ib::assert_eq(counters.find("index")->value, 0.0 + 1.0 + 2.0 + 3.0);

    // and divided by the threads again where the benchmark asked for the average
    ib::assert_eq(counters.find("average")->value, 1.0);
}

IB_TEST(threads_rates_are_per_second_of_one_thread)
{
    auto reg = Registry{};
    reg.add("threads", body_counters).threads(4).iterations(64);
    const auto results = run_threads(reg);
    const auto& run = results.non_aggregates[0];

    // The CPU time of the run is the total of the threads. A rate over that would be the rate of one thread, so
    // the rate of the run is over the time one thread took.
    const auto thread_seconds = run.cpu_accumulated_time / 4.0;
    ib::assert_eq(thread_seconds, 64.0 * THREAD_CPU_PER_ITERATION);
    ib::assert_eq(run.counters.find("rate")->value, 4.0 / thread_seconds);
    ib::assert_eq(run.counters.find("average_rate")->value, 1.0 / thread_seconds);

    // four threads that each do 64 items in 1/32 s do 8192 items a second together
    ib::assert_eq(run.counters.find("items_per_second")->value, 8192.0);
}

// MARK: errors

static void body_one_thread_fails(State& state)
{
    if (state.thread_index() == 2)
    {
        state.skip_with_error("thread 2 gave up");
    }
    for (auto _ : state)
    {
        spend_on_this_thread();
    }
}

IB_TEST(threads_one_failure_fails_the_run)
{
    auto reg = Registry{};
    reg.add("threads", body_one_thread_fails).threads(4).iterations(8);
    const auto results = run_threads(reg);
    const auto& run = results.non_aggregates[0];

    ib::assert_(run.skipped == Skipped::WithError, "the run is reported as failed");
    ib::assert_eq(run.skip_message, Str{"thread 2 gave up"});
    ib::assert_eq(run.threads, i64{4});
}

static void body_one_thread_never_loops(State& state)
{
    if (state.thread_index() == 1)
    {
        return;
    }
    for (auto _ : state)
    {
        spend_on_this_thread();
    }
}

IB_TEST(threads_a_thread_that_never_ran_fails_the_run)
{
    // the other threads must not wait at the barrier for the one that left
    auto reg = Registry{};
    reg.add("threads", body_one_thread_never_loops).threads(4).iterations(8);
    const auto results = run_threads(reg);

    ib::assert_(results.non_aggregates[0].skipped == Skipped::WithError, "the run is reported as failed");
    ib::assert_(results.non_aggregates[0].skip_message.starts_with("The benchmark didn't run"),
        "the message says what happened");
}

// MARK: the clocks a benchmark asks for

static void body_plain(State& state)
{
    for (auto _ : state)
    {
        spend_on_this_thread();
    }
}

IB_TEST(threads_real_time_decides_when_asked)
{
    // 1/1024 s of wall time an iteration, on four threads: 1, 10, 100, 179
    auto reg = Registry{};
    reg.add("threads", body_plain).threads(4).use_real_time();
    const auto results = run_threads(reg);
    const auto& run = results.non_aggregates[0];

    ib::assert_eq(run.benchmark_name(), Str{"threads/real_time/threads:4"});
    ib::assert_eq(run.iterations, IterationCount{4 * 179});
    ib::assert_eq(run.real_accumulated_time, 4.0 * 179.0 * THREAD_REAL_PER_ITERATION);
}

IB_TEST(threads_process_cpu_time_is_measured_by_every_thread)
{
    // Every thread reads the CPU time of the whole process, which the others move while it reads. What they
    // measure together is no fixed number. It is at least what the threads spent, when each measured only its
    // own share, and at most four times that, when each measured all of it.
    auto reg = Registry{};
    reg.add("threads", body_plain).threads(4).iterations(64).measure_process_cpu_time();
    const auto results = run_threads(reg);
    const auto& run = results.non_aggregates[0];

    const auto spent = 4.0 * 64.0 * THREAD_CPU_PER_ITERATION;
    ib::assert_eq(run.benchmark_name(), Str{"threads/iterations:64/process_time/threads:4"});
    ib::assert_ge(run.cpu_accumulated_time, spent);
    ib::assert_le(run.cpu_accumulated_time, spent * 4.0);
    ib::assert_eq(run.real_accumulated_time, 4.0 * 64.0 * THREAD_REAL_PER_ITERATION);
}

// MARK: registration

IB_TEST(threads_per_cpu_is_the_number_of_cpus)
{
    auto reg = Registry{};
    reg.add("threads", body_plain).thread_per_cpu();

    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err), "the registry expands");
    ib::assert_eq(instances.len(), 1U);

    const auto cpus = cmp::max(CpuInfo::get().num_cpus, 1);
    ib::assert_eq(instances[0].threads(), cpus);
    ib::assert_eq(instances[0].name().str(), string::format("threads/threads:{}", cpus));
}

// MARK: the barrier

IB_TEST(barrier_lets_all_threads_pass_together)
{
    constexpr auto THREADS = 6;
    constexpr auto ROUNDS = 50;

    auto barrier = Barrier{THREADS};
    auto last_arrivals = sync::Atomic<u32>{};
    auto passed = sync::Atomic<u32>{};

    {
        auto scope = thread::Scope{};
        for (auto i = 0; i < THREADS; ++i)
        {
            scope.spawn(
                [&]
                {
                    for (auto round = 0; round < ROUNDS; ++round)
                    {
                        if (barrier.wait())
                        {
                            last_arrivals.fetch_add(1);
                        }
                        passed.fetch_add(1);
                    }
                });
        }
    }

    // every thread came through every round, and in each round exactly one of them was the last to arrive
    ib::assert_eq(passed.load(), u32(THREADS * ROUNDS));
    ib::assert_eq(last_arrivals.load(), u32(ROUNDS));
}

IB_TEST(barrier_stops_waiting_for_a_thread_that_left)
{
    constexpr auto THREADS = 4;

    auto barrier = Barrier{THREADS};
    auto passed = sync::Atomic<u32>{};

    {
        auto scope = thread::Scope{};

        // three threads wait for a fourth
        for (auto i = 0; i < THREADS - 1; ++i)
        {
            scope.spawn(
                [&]
                {
                    static_cast<void>(barrier.wait());
                    passed.fetch_add(1);
                });
        }

        // which leaves instead of arriving
        scope.spawn([&] { barrier.remove_thread(); });
    }

    ib::assert_eq(passed.load(), u32(THREADS - 1));
}

}  // namespace ib::bench::test
