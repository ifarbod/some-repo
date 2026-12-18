// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"

// The harness measuring itself: what it adds to an iteration, what its own calls cost, and one workload that is
// not the harness, to hold the rest against. docs/BENCHMARKING.md uses these to show that the harness is not the
// bottleneck of what it measures.

namespace ib::bench::suites
{

// MARK: the measured loop

// The loop with as good as nothing in it: what the harness adds to every iteration of a benchmark. The barrier
// is there because a loop that does nothing at all is removed by the compiler, and then there is nothing to
// measure.
static void empty(State& state)
{
    auto sink = i64{0};
    for (auto _ : state)
    {
        bench::do_not_optimize(sink);
    }
}
BENCHMARK(empty).name("bench/empty").unit(TimeUnit::Nanosecond);

// The same through `keep_running`, the form that goes to the state for every iteration.
static void keep_running(State& state)
{
    auto sink = i64{0};
    while (state.keep_running())
    {
        bench::do_not_optimize(sink);
    }
}
BENCHMARK(keep_running).name("bench/keep_running").unit(TimeUnit::Nanosecond);

// The same in batches: one check of the state for 64 iterations.
static void keep_running_batch(State& state)
{
    constexpr auto BATCH = IterationCount{64};

    auto sink = i64{0};
    while (state.keep_running_batch(BATCH))
    {
        for (auto i = IterationCount{0}; i < BATCH; ++i)
        {
            bench::do_not_optimize(sink);
        }
    }
}
BENCHMARK(keep_running_batch).name("bench/keep_running_batch").unit(TimeUnit::Nanosecond);

// MARK: counters

static constexpr Str COUNTER_NAMES[] = {"c0", "c1", "c2", "c3", "c4", "c5", "c6", "c7"};

// A counter that is set by name in every iteration, which looks the name up every time. The argument is the
// number of counters the name is looked up among.
static void state_counter_set(State& state)
{
    const auto names = Slice<const Str>{COUNTER_NAMES}[{0, usize(state.range(0))}];
    for (const auto name : names)
    {
        state.set_counter(name, 0.0);
    }

    // the last name sorts behind all the others
    const auto name = names[names.len() - 1];
    auto n = 0.0;
    for (auto _ : state)
    {
        n += 1.0;
        state.set_counter(name, n);
    }
}
BENCHMARK(state_counter_set).name("bench/state_counter/set").arg(1).arg(8).unit(TimeUnit::Nanosecond);

// A counter that is looked up once, before the loop, and counted in through the reference: what the comment on
// `State::counter` recommends.
static void state_counter_ref(State& state)
{
    auto& n = state.counter("n");
    for (auto _ : state)
    {
        n.value += 1.0;
        bench::do_not_optimize(n.value);
    }
}
BENCHMARK(state_counter_ref).name("bench/state_counter/ref").unit(TimeUnit::Nanosecond);

// MARK: clocks

// What reading a clock costs. The harness reads two of them at each end of the measured loop, and again every
// time a benchmark pauses its timer and resumes it.
static void clock_now_real(State& state)
{
    const auto clock = Clock::system();
    for (auto _ : state)
    {
        auto now = clock.real_now();
        bench::do_not_optimize(now);
    }
}
BENCHMARK(clock_now_real).name("bench/clock_now/real").unit(TimeUnit::Nanosecond);

static void clock_now_thread_cpu(State& state)
{
    const auto clock = Clock::system();
    for (auto _ : state)
    {
        auto now = clock.thread_cpu_now();
        bench::do_not_optimize(now);
    }
}
BENCHMARK(clock_now_thread_cpu).name("bench/clock_now/thread_cpu").unit(TimeUnit::Nanosecond);

static void clock_now_process_cpu(State& state)
{
    const auto clock = Clock::system();
    for (auto _ : state)
    {
        auto now = clock.process_cpu_now();
        bench::do_not_optimize(now);
    }
}
BENCHMARK(clock_now_process_cpu).name("bench/clock_now/process_cpu").unit(TimeUnit::Nanosecond);

// What a pause adds to a measurement. The clocks are read while the timer is on its way down and on its way up
// again, so most of what the two calls cost is not measured: this is the part that is. The wall clock shows the
// whole cost, as the time the benchmark takes to run.
static void pause_resume(State& state)
{
    for (auto _ : state)
    {
        state.pause_timing();
        state.resume_timing();
    }
}
BENCHMARK(pause_resume).name("bench/pause_resume").unit(TimeUnit::Nanosecond);

// MARK: optimizer barriers

// The barrier around a value that lives in a register.
static void do_not_optimize_value(State& state)
{
    auto x = i64{0};
    for (auto _ : state)
    {
        x += 1;
        bench::do_not_optimize(x);
    }
}
BENCHMARK(do_not_optimize_value).name("bench/do_not_optimize/value").unit(TimeUnit::Nanosecond);

// an object that does not fit into a register
struct Block
{
    i64 words[8] = {};
};

// The barrier around an object in memory.
static void do_not_optimize_object(State& state)
{
    auto block = Block{};
    for (auto _ : state)
    {
        block.words[0] += 1;
        bench::do_not_optimize(block);
    }
}
BENCHMARK(do_not_optimize_object).name("bench/do_not_optimize/object").unit(TimeUnit::Nanosecond);

// The barrier that makes the compiler assume all memory was read and written.
static void clobber(State& state)
{
    for (auto _ : state)
    {
        bench::clobber_memory();
    }
}
BENCHMARK(clobber).name("bench/clobber_memory").unit(TimeUnit::Nanosecond);

// MARK: a workload

// Fills a vector that has the room. It is here as the workload that is not the harness: its time grows with its
// size, and the harness's share of it does not.
static void vector_push(State& state)
{
    const auto n = usize(state.range(0));
    auto v = Vec<i64>::with_capacity(n);
    for (auto _ : state)
    {
        v.clear();
        for (auto i = usize{0}; i < n; ++i)
        {
            v.push(i64(i));
        }
        bench::do_not_optimize(v);
        bench::clobber_memory();
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(vector_push).name("bench/vector_push").arg(16).arg(256).arg(4096).arg(65536).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
