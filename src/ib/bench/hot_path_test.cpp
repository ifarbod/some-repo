// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// The measured loop of a benchmark must not allocate. A benchmark of an allocator, or of anything that depends
// on the state of the heap, would otherwise be measuring the harness along with its subject. The tests below
// run benchmarks through the runner and count every block that a thread is handed while it is in its measured
// loop: from the check that starts the timer to the check that stops it.
//
// Memory comes from two places in ib. The containers take their buffers from the system allocator, which has a
// hook for this. `Box` and `Arc` take their objects from `new`. To count those too, this file replaces the
// allocation function of the language for the whole test program, see the end of the file.
//
// ThreadSanitizer and MemorySanitizer bring an `operator new` of their own that a program cannot replace. In a
// build with one of them, only the blocks of the system allocator are counted. Valgrind does the same at run
// time, which the tests find out with a probe, since the replacement of this file is the one it replaced.

#include "ib/alloc/alloc.hpp"
#include "ib/bench/bench.hpp"
#include "ib/sync/atomic.hpp"
#include "ib/test/test.hpp"

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#if defined(__SANITIZE_THREAD__) || defined(__SANITIZE_MEMORY__)
#define IB_BENCH_TEST_REPLACES_NEW 0
#elif defined(__has_feature)
#if __has_feature(thread_sanitizer) || __has_feature(memory_sanitizer)
#define IB_BENCH_TEST_REPLACES_NEW 0
#endif
#endif
#ifndef IB_BENCH_TEST_REPLACES_NEW
#define IB_BENCH_TEST_REPLACES_NEW 1
#endif
// NOLINTEND(cppcoreguidelines-macro-usage)

#if IB_BENCH_TEST_REPLACES_NEW
// malloc, free and abort, for the replaced `operator new`
#include <stdlib.h>
#endif

namespace ib::bench::test
{

// whether the objects that `new` makes are counted, found out by a probe when a count starts
static constinit auto g_counts_new = false;

// what the threads in a measured loop were handed, since the last reset
static constinit auto g_system_blocks = sync::Atomic<u64>{};
static constinit auto g_new_blocks = sync::Atomic<u64>{};

// how many measured loops were watched: a count of zero blocks means nothing when no loop ran
static constinit auto g_hot_loops = sync::Atomic<u64>{};

// Whether the calling thread is in a measured loop. A constant is all it is initialized with, so the first read
// on a thread runs no code that could allocate with `new` itself.
static auto in_hot_loop() -> bool&
{
    static thread_local auto in = false;
    return in;
}

// The measured loop of a benchmark, on the thread that runs it: every block the thread is handed while one of
// these is alive is counted.
struct HotLoop
{
    HotLoop()
    {
        g_hot_loops.fetch_add(1);
        in_hot_loop() = true;
    }

    ~HotLoop() { in_hot_loop() = false; }

    HotLoop(const HotLoop&) = IB_DECL_DELETE("a HotLoop marks one stretch of one thread");
    HotLoop& operator=(const HotLoop&) = IB_DECL_DELETE("a HotLoop marks one stretch of one thread");
};

static void count_system_block(void* /*ctx*/, alloc::Layout /*layout*/)
{
    if (in_hot_loop())
    {
        g_system_blocks.fetch_add(1);
    }
}

static constinit const auto COUNTING_HOOK = alloc::Hook{.on_allocate = count_system_block};

// Counts for as long as it lives, from zero.
struct CountAllocations
{
    const alloc::Hook* prev;

    // Whether a `new` in a measured loop is counted. Under Valgrind the allocation function of this file never
    // runs, so a `new` inside a marked loop leaves the count where it was.
    static auto probe_counts_new() -> bool
    {
#if IB_BENCH_TEST_REPLACES_NEW
        const auto prev_in = in_hot_loop();
        in_hot_loop() = true;
        const auto before = g_new_blocks.load();
        {
            auto b = Box<i64>::new_(i64{0});
            bench::do_not_optimize(b);
        }
        const auto after = g_new_blocks.load();
        in_hot_loop() = prev_in;
        return after != before;
#else
        return false;
#endif
    }

public:
    CountAllocations()
    {
        prev = alloc::set_hook(&COUNTING_HOOK);
        g_counts_new = probe_counts_new();
        g_system_blocks.store(0);
        g_new_blocks.store(0);
        g_hot_loops.store(0);
    }

    ~CountAllocations() { alloc::set_hook(prev); }

    CountAllocations(const CountAllocations&) = IB_DECL_DELETE("the counts are the ones of the process");
    CountAllocations& operator=(const CountAllocations&) = IB_DECL_DELETE("the counts are the ones of the process");
};

// a reporter that has nothing to say: the tests are about what happens before a report
struct HotPathReporter
{
    usize reports = 0;
    usize failures = 0;

public:
    auto report_context(const Context&) -> bool { return true; }

    void report_runs(Slice<const Run> runs)
    {
        reports += runs.len();
        for (const auto& run : runs)
        {
            failures += run.skipped == Skipped::No ? 0 : 1;
        }
    }

    void finalize() {}

    void list(Slice<const Instance>) {}
};

// Runs the benchmarks of `reg` on the clocks of the system, and returns how many reports came out of it. Every
// benchmark here is registered with an iteration count, so no run waits for time to pass.
static auto run_hot(const Registry& reg) -> usize
{
    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err), "the registry expands");

    auto reporter = HotPathReporter{};
    bench::run_benchmarks(instances.as_slice(), RunOptions{}, Context{}, Dyn<Reporter>{reporter}, nullptr);
    ib::assert_eq(reporter.failures, 0U);
    return reporter.reports;
}

// MARK: the loops

static constexpr IterationCount HOT_ITERATIONS = 4096;

// Set-up, as a benchmark does it before its loop. The first call that names a counter adds it, and that
// allocates: the name is copied and the counter gets a place of its own.
static void add_counters(State& state)
{
    state.set_counter("hits", 0.0);
    state.set_counter("rate", 0.0, Counter::IS_RATE);
    state.set_items_processed(0);
    state.set_bytes_processed(0);
}

// what the body of a loop does with the counters that are there
static void count_in_loop(State& state, i64 n)
{
    state.set_counter("hits", f64(n));
    state.set_counter("rate", f64(n), Counter::IS_RATE, Counter::OneK::Is1024);
    state.counter("hits").value += 1.0;
    state.set_items_processed(n);
    state.set_bytes_processed(n * 8);
}

static void hot_keep_running(State& state)
{
    add_counters(state);

    auto n = i64{0};
    {
        const auto hot = HotLoop{};
        while (state.keep_running())
        {
            n += 1;
            count_in_loop(state, n);
        }
    }
    ib::assert_eq(n, i64(HOT_ITERATIONS));
}

static void hot_range_for(State& state)
{
    add_counters(state);

    auto n = i64{0};
    {
        const auto hot = HotLoop{};
        for (auto _ : state)
        {
            n += 1;
            count_in_loop(state, n);
        }
    }
    ib::assert_eq(n, i64(HOT_ITERATIONS));
}

static void hot_batch(State& state)
{
    add_counters(state);

    auto n = i64{0};
    {
        const auto hot = HotLoop{};
        while (state.keep_running_batch(100))
        {
            n += 100;
            count_in_loop(state, n);
        }
    }

    // the last batch runs past the count
    ib::assert_eq(n, i64{4100});
    ib::assert_eq(state.iterations(), IterationCount{4100});
}

static void hot_pause_resume(State& state)
{
    const auto hot = HotLoop{};
    for (auto _ : state)
    {
        state.pause_timing();
        state.resume_timing();

        const auto pause = ScopedPauseTiming{state};
    }
}

static void hot_manual_time(State& state)
{
    const auto hot = HotLoop{};
    for (auto _ : state)
    {
        state.set_iteration_time(1e-9);
    }
}

// everything a loop can ask its state
static void hot_reads(State& state)
{
    // the sum is only there to be computed: it may wrap around
    auto sum = u64{0};
    auto n = i64{0};
    {
        const auto hot = HotLoop{};
        while (state.keep_running())
        {
            n += 1;
            sum += u64(state.range(0)) + u64(state.range()) + u64(state.range_size());
            sum += u64(state.threads()) + u64(state.thread_index());
            sum += u64(state.iterations()) + u64(state.max_iterations());
            sum += u64(state.name().len()) + u64(state.counters().len());
            sum += u64(state.items_processed()) + u64(state.bytes_processed());
            sum += u64(state.complexity_length_n());
            sum += state.skipped() ? 1U : 0U;
            sum += state.error_occurred() ? 1U : 0U;
            sum += state.in_timed_section() ? 1U : 0U;
            state.set_complexity_n(n);
            bench::do_not_optimize(sum);
            bench::clobber_memory();
        }
    }
    ib::assert_eq(n, i64(HOT_ITERATIONS));
    ib::assert_eq(state.complexity_length_n(), i64(HOT_ITERATIONS));
}

IB_TEST(hot_path_measured_loop_does_not_allocate)
{
    auto reg = Registry{};
    reg.add("keep_running", hot_keep_running).iterations(HOT_ITERATIONS);
    reg.add("range_for", hot_range_for).iterations(HOT_ITERATIONS);
    reg.add("batch", hot_batch).iterations(HOT_ITERATIONS);
    reg.add("pause_resume", hot_pause_resume).iterations(HOT_ITERATIONS);
    reg.add("manual_time", hot_manual_time).iterations(HOT_ITERATIONS).use_manual_time();
    reg.add("reads", hot_reads).arg(7).iterations(HOT_ITERATIONS);

    // the clocks that a benchmark can ask for are read at both ends of the loop
    reg.add("real_time", hot_range_for).iterations(HOT_ITERATIONS).use_real_time();
    reg.add("process_cpu_time", hot_range_for).iterations(HOT_ITERATIONS).measure_process_cpu_time();

    // repetitions run the loop again
    reg.add("repeated", hot_keep_running).iterations(HOT_ITERATIONS).repeats(3);

    const auto counting = CountAllocations{};
    const auto reports = run_hot(reg);

    // eight runs, and three repetitions with their six aggregates
    ib::assert_eq(reports, 8U + 3U + 6U);
    ib::assert_eq(g_hot_loops.load(), 8U + 3U);

    ib::assert_eq(g_system_blocks.load(), 0U);
    ib::assert_eq(g_new_blocks.load(), 0U);
}

IB_TEST(hot_path_measured_loop_does_not_allocate_on_any_thread)
{
    auto reg = Registry{};
    reg.add("keep_running", hot_keep_running).iterations(HOT_ITERATIONS).threads(2).threads(4);
    reg.add("range_for", hot_range_for).iterations(HOT_ITERATIONS).threads(4);
    reg.add("batch", hot_batch).iterations(HOT_ITERATIONS).threads(3);
    reg.add("pause_resume", hot_pause_resume).iterations(HOT_ITERATIONS).threads(4);

    const auto counting = CountAllocations{};
    const auto reports = run_hot(reg);

    // every thread of a run is in a loop of its own, and waits there for the others to start and to finish
    ib::assert_eq(reports, 5U);
    ib::assert_eq(g_hot_loops.load(), 2U + 4U + 4U + 3U + 4U);

    ib::assert_eq(g_system_blocks.load(), 0U);
    ib::assert_eq(g_new_blocks.load(), 0U);
}

// MARK: the count itself

// a loop that fills a vector: the buffer comes from the system allocator, and comes again when it is full
static void cold_vector(State& state)
{
    auto v = Vec<i64>{};
    const auto hot = HotLoop{};
    for (auto _ : state)
    {
        v.push(i64(v.len()));
    }
}

// a loop that makes an object on the heap in every iteration: `new`
static void cold_box(State& state)
{
    const auto hot = HotLoop{};
    for (auto _ : state)
    {
        auto b = Box<i64>::new_(i64{1});
        bench::do_not_optimize(b);
    }
}

// a loop that names a counter for the first time, which is what the comment on `State::set_counter` warns of
static void cold_counter(State& state)
{
    const auto hot = HotLoop{};
    for (auto _ : state)
    {
        state.set_counter("late", 1.0);
    }
}

IB_TEST(hot_path_count_sees_what_a_loop_allocates)
{
    {
        auto reg = Registry{};
        reg.add("vector", cold_vector).iterations(64);

        const auto counting = CountAllocations{};
        ib::assert_eq(run_hot(reg), 1U);
        ib::assert_eq(g_hot_loops.load(), 1U);
        ib::assert_gt(g_system_blocks.load(), 0U);
        ib::assert_eq(g_new_blocks.load(), 0U);
    }
    {
        auto reg = Registry{};
        reg.add("box", cold_box).iterations(64);

        const auto counting = CountAllocations{};
        ib::assert_eq(run_hot(reg), 1U);
        ib::assert_eq(g_system_blocks.load(), 0U);
        ib::assert_eq(g_new_blocks.load(), g_counts_new ? 64U : 0U);
    }
    {
        auto reg = Registry{};
        reg.add("counter", cold_counter).iterations(64);

        // the first iteration adds the counter, the other 63 find it there
        const auto counting = CountAllocations{};
        ib::assert_eq(run_hot(reg), 1U);
        const auto first = g_system_blocks.load() + g_new_blocks.load();
        ib::assert_gt(first, 0U);

        auto again = Registry{};
        again.add("counter", cold_counter).iterations(4096);
        ib::assert_eq(run_hot(again), 1U);
        ib::assert_eq(g_system_blocks.load() + g_new_blocks.load(), 2 * first);
    }
}

IB_TEST(hot_path_count_is_of_the_measured_loop_only)
{
    const auto counting = CountAllocations{};

    // Outside of a loop nothing is counted, whatever is allocated. The box goes through the barrier: a compiler
    // may leave out a `new` whose object it can see all of, and GCC does.
    {
        auto v = Vec<i64>::with_capacity(16);
        v.push(1);
        const auto b = Box<i64>::new_(i64{2});
        bench::do_not_optimize(b);
        ib::assert_eq(*b + v[0], i64{3});
    }
    ib::assert_eq(g_system_blocks.load(), 0U);
    ib::assert_eq(g_new_blocks.load(), 0U);

    // inside of one it is
    {
        const auto hot = HotLoop{};
        auto v = Vec<i64>::with_capacity(16);
        v.push(1);
        const auto b = Box<i64>::new_(i64{2});
        bench::do_not_optimize(b);
        ib::assert_eq(*b + v[0], i64{3});
    }
    ib::assert_eq(g_system_blocks.load(), 1U);
    ib::assert_eq(g_new_blocks.load(), g_counts_new ? 1U : 0U);
    ib::assert_eq(g_hot_loops.load(), 1U);
}

#if IB_BENCH_TEST_REPLACES_NEW

// called by the replaced `operator new`
static void count_new_block()
{
    if (in_hot_loop())
    {
        g_new_blocks.fetch_add(1);
    }
}

#endif

}  // namespace ib::bench::test

// MARK: the allocation function of the language

// These replace the ones of the C++ runtime for the whole test program, which the language allows a program to
// do. They are what the runtime's own are, a call of malloc and of free, with a count in front. The forms for
// arrays and the forms that do not throw are the runtime's, and end up here. The forms for types that are
// aligned more strictly than any basic type are the runtime's too, and are not counted.

#if IB_BENCH_TEST_REPLACES_NEW

// NOLINTBEGIN(misc-new-delete-overloads, cppcoreguidelines-no-malloc, cppcoreguidelines-owning-memory)

void* operator new(usize size)
{
    ib::bench::test::count_new_block();

    // the language wants a pointer of its own for an object of no size
    void* const ptr = ::malloc(size != 0 ? size : 1);
    if (ptr == nullptr)
    {
        ::abort();
    }
    return ptr;
}

void operator delete(void* ptr) noexcept
{
    ::free(ptr);
}

void operator delete(void* ptr, usize /*size*/) noexcept
{
    ::free(ptr);
}

// NOLINTEND(misc-new-delete-overloads, cppcoreguidelines-no-malloc, cppcoreguidelines-owning-memory)

#endif
