// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/runner.hpp"
#include "ib/bench/state.hpp"
#include "ib/bench/testing.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

using testing::FakeClock;

// What the runner sets up around a State: a timer on a clock the test controls, and the manager the threads of a
// run share. The timer reads the fake clock through a pointer, so a harness stays where it was made.
struct StateHarness
{
    FakeClock fake;
    ThreadTimer timer;
    ThreadManager manager;

public:
    StateHarness() : timer{fake.clock(), false}, manager{1} {}

    StateHarness(const StateHarness&) = IB_DECL_DELETE("the timer points at the fake clock of this harness");
    StateHarness& operator=(const StateHarness&) = IB_DECL_DELETE("the timer points at the fake clock of this harness");

    auto state(IterationCount max_iters, Slice<const i64> ranges IB_LIFETIMEBOUND = {}) IB_LIFETIMEBOUND -> State
    {
        return State{"harness", max_iters, ranges, 0, 1, &timer, &manager};
    }
};

// MARK: the measured loop

IB_TEST(state_keep_running_runs_the_iterations_asked_for)
{
    auto h = StateHarness{};
    auto state = h.state(7);
    ib::assert_eq(state.iterations(), 0);
    ib::assert_(!state.in_timed_section(), "the loop has not started");

    auto count = i64{0};
    while (state.keep_running())
    {
        count += 1;
        ib::assert_eq(state.iterations(), count);
        ib::assert_(state.in_timed_section(), "the loop is running");
        ib::assert_(h.timer.running(), "the timer runs while the loop does");
    }

    ib::assert_eq(count, 7);
    ib::assert_eq(state.iterations(), 7);
    ib::assert_(!state.in_timed_section(), "the loop is over");
    ib::assert_(!h.timer.running(), "the timer stops with the loop");
}

IB_TEST(state_range_for_runs_the_iterations_asked_for)
{
    auto h = StateHarness{};
    auto state = h.state(7);

    auto count = i64{0};
    for (auto _ : state)
    {
        count += 1;
        ib::assert_(h.timer.running(), "the timer runs while the loop does");
    }

    ib::assert_eq(count, 7);
    ib::assert_eq(state.iterations(), 7);
    ib::assert_(!h.timer.running(), "the timer stops with the loop");
}

IB_TEST(state_runs_a_single_iteration)
{
    auto h = StateHarness{};
    auto state = h.state(1);

    auto count = i64{0};
    for (auto _ : state)
    {
        count += 1;
    }
    ib::assert_eq(count, 1);
    ib::assert_eq(state.iterations(), 1);
}

IB_TEST(state_keep_running_batch_counts_whole_batches)
{
    auto h = StateHarness{};
    auto state = h.state(10);

    auto batches = i64{0};
    while (state.keep_running_batch(4))
    {
        batches += 1;
    }

    // the third batch runs past the 10 iterations that were asked for, and is counted in full
    ib::assert_eq(batches, 3);
    ib::assert_eq(state.iterations(), 12);
    ib::assert_eq(state.max_iterations(), 10);
}

IB_TEST(state_keep_running_batch_of_the_exact_size)
{
    auto h = StateHarness{};
    auto state = h.state(8);

    auto batches = i64{0};
    while (state.keep_running_batch(4))
    {
        batches += 1;
    }

    ib::assert_eq(batches, 2);
    ib::assert_eq(state.iterations(), 8);
}

// MARK: timing

IB_TEST(state_times_only_the_loop)
{
    auto h = StateHarness{};
    auto state = h.state(4);

    // set-up before the loop
    h.fake.advance(5.0);

    for (auto _ : state)
    {
        h.fake.advance(0.25, 0.125);
    }

    // tear-down after the loop
    h.fake.advance(3.0);

    ib::assert_flt_eq(h.timer.real_time_used(), 1.0);
    ib::assert_flt_eq(h.timer.cpu_time_used(), 0.5);
}

IB_TEST(state_pause_and_resume_leave_time_out)
{
    auto h = StateHarness{};
    auto state = h.state(2);

    while (state.keep_running())
    {
        h.fake.advance(0.5);

        state.pause_timing();
        ib::assert_(!h.timer.running(), "a paused state has stopped its timer");
        h.fake.advance(8.0);
        state.resume_timing();
    }

    ib::assert_flt_eq(h.timer.real_time_used(), 1.0);
    ib::assert_flt_eq(h.timer.cpu_time_used(), 1.0);
}

IB_TEST(state_scoped_pause_resumes_at_the_end_of_the_scope)
{
    auto h = StateHarness{};
    auto state = h.state(2);

    for (auto _ : state)
    {
        h.fake.advance(0.5);
        {
            const auto pause = ScopedPauseTiming{state};
            h.fake.advance(8.0);
        }
        ib::assert_(h.timer.running(), "the timer runs again after the scope");
    }

    ib::assert_flt_eq(h.timer.real_time_used(), 1.0);
}

IB_TEST(state_manual_time_goes_to_the_timer)
{
    auto h = StateHarness{};
    auto state = h.state(2);

    for (auto _ : state)
    {
        state.set_iteration_time(0.5);
    }

    ib::assert_flt_eq(h.timer.manual_time_used(), 1.0);
}

// MARK: skipping

IB_TEST(state_skip_before_the_loop_runs_nothing)
{
    auto h = StateHarness{};
    auto state = h.state(5);
    state.skip("no input file");

    auto count = i64{0};
    for (auto _ : state)
    {
        count += 1;
    }

    ib::assert_eq(count, 0);
    ib::assert_(state.skipped(), "the state is skipped");
    ib::assert_(!state.error_occurred(), "a skip with a message is not an error");
    {
        const auto guard = h.manager.benchmark_mutex().lock();
        ib::assert_(h.manager.results.skipped == Skipped::WithMessage, "the manager knows about the skip");
        ib::assert_eq(h.manager.results.skip_message, Str{"no input file"});
    }
    ib::assert_flt_eq(h.timer.real_time_used(), 0.0);
}

IB_TEST(state_skip_before_keep_running_runs_nothing)
{
    auto h = StateHarness{};
    auto state = h.state(5);
    state.skip_with_error("cannot open");

    auto count = i64{0};
    while (state.keep_running())
    {
        count += 1;
    }

    ib::assert_eq(count, 0);
    ib::assert_(state.error_occurred(), "a skip with an error is an error");
    {
        const auto guard = h.manager.benchmark_mutex().lock();
        ib::assert_(h.manager.results.skipped == Skipped::WithError, "the manager knows about the error");
        ib::assert_eq(h.manager.results.skip_message, Str{"cannot open"});
    }
}

IB_TEST(state_skip_inside_the_loop_ends_it)
{
    auto h = StateHarness{};
    auto state = h.state(10);

    auto count = i64{0};
    while (state.keep_running())
    {
        count += 1;
        h.fake.advance(0.5);
        if (count == 3)
        {
            state.skip_with_error("went wrong");
        }
    }

    ib::assert_eq(count, 3);
    ib::assert_(state.skipped(), "the state is skipped");
    ib::assert_(!h.timer.running(), "skipping stops the timer");
    ib::assert_flt_eq(h.timer.real_time_used(), 1.5);
}

IB_TEST(state_first_skip_is_the_one_reported)
{
    auto h = StateHarness{};
    auto state = h.state(5);
    state.skip("first");
    state.skip_with_error("second");

    {
        const auto guard = h.manager.benchmark_mutex().lock();
        ib::assert_(
            h.manager.results.skipped == Skipped::WithMessage, "the first skip decides how the run is reported");
        ib::assert_eq(h.manager.results.skip_message, Str{"first"});
    }
}

// MARK: what a benchmark reads and reports

IB_TEST(state_ranges)
{
    auto h = StateHarness{};
    const i64 ranges[] = {8, 512};
    const auto state = h.state(1, ranges);

    ib::assert_eq(state.range_size(), 2U);
    ib::assert_eq(state.range(), 8);
    ib::assert_eq(state.range(0), 8);
    ib::assert_eq(state.range(1), 512);
}

IB_TEST(state_identity)
{
    auto h = StateHarness{};
    const auto state = h.state(3);

    ib::assert_eq(state.name(), Str{"harness"});
    ib::assert_eq(state.thread_index(), 0U);
    ib::assert_eq(state.threads(), 1U);
    ib::assert_eq(state.max_iterations(), 3);
    ib::assert_eq(state.range_size(), 0U);
}

IB_TEST(state_label_goes_to_the_manager)
{
    auto h = StateHarness{};
    auto state = h.state(1);
    state.set_label("warm cache");

    const auto guard = h.manager.benchmark_mutex().lock();
    ib::assert_eq(h.manager.results.report_label, Str{"warm cache"});
}

IB_TEST(state_complexity_n)
{
    auto h = StateHarness{};
    auto state = h.state(1);
    ib::assert_eq(state.complexity_length_n(), 0);

    state.set_complexity_n(4096);
    ib::assert_eq(state.complexity_length_n(), 4096);
}

IB_TEST(state_bytes_and_items_processed)
{
    auto h = StateHarness{};
    auto state = h.state(1);
    ib::assert_eq(state.bytes_processed(), 0);
    ib::assert_eq(state.items_processed(), 0);

    state.set_bytes_processed(1 << 20);
    state.set_items_processed(300);
    ib::assert_eq(state.bytes_processed(), 1 << 20);
    ib::assert_eq(state.items_processed(), 300);

    // both are counters that are reported as rates, bytes with binary prefixes
    const auto bytes = state.counters().find("bytes_per_second");
    ib::assert_(bytes.is_some(), "the bytes are a counter");
    ib::assert_eq(bytes->flags, Counter::IS_RATE);
    ib::assert_(bytes->one_k == Counter::OneK::Is1024, "bytes are shortened in powers of 1024");

    const auto items = state.counters().find("items_per_second");
    ib::assert_(items.is_some(), "the items are a counter");
    ib::assert_eq(items->flags, Counter::IS_RATE);
    ib::assert_(items->one_k == Counter::OneK::Is1000, "items are shortened in powers of 1000");
}

IB_TEST(state_is_aligned_to_a_cache_line)
{
    static_assert(
        alignof(State) == usize(IB_HOST_CACHE_LINE_SIZE), "the loop's members are placed relative to a cache line");

    auto h = StateHarness{};
    const auto state = h.state(1);
    ib::assert_eq(__builtin_bit_cast(usize, &state) % usize(IB_HOST_CACHE_LINE_SIZE), 0U);
}

// MARK: UserCounters

IB_TEST(counters_stay_sorted_by_name)
{
    auto counters = UserCounters{};
    counters.set("beta", Counter{2.0});
    counters.set("alpha", Counter{1.0});
    counters.set("gamma", Counter{3.0});
    counters.set("alphabet", Counter{4.0});

    const Str expected[] = {"alpha", "alphabet", "beta", "gamma"};
    ib::assert_eq(counters.len(), 4U);
    for (auto i = usize{0}; i < 4; ++i)
    {
        ib::assert_eq(counters.entries()[i].name, expected[i]);
    }
}

IB_TEST(counters_get_or_insert_starts_at_zero)
{
    auto counters = UserCounters{};
    ib::assert_(counters.is_empty(), "a new set of counters is empty");
    ib::assert_(counters.find("hits").is_none(), "a counter that was never set is not found");

    auto& hits = counters.get_or_insert("hits");
    ib::assert_flt_eq(hits.value, 0.0);
    ib::assert_eq(hits.flags, Counter::DEFAULTS);

    hits.value += 2.0;
    counters.get_or_insert("hits").value += 3.0;
    ib::assert_eq(counters.len(), 1U);
    ib::assert_flt_eq(counters.find("hits")->value, 5.0);
}

IB_TEST(counters_set_replaces_the_counter)
{
    auto counters = UserCounters{};
    counters.set("rate", Counter{1.0});
    counters.set("rate", Counter{9.0, Counter::IS_RATE, Counter::OneK::Is1024});

    ib::assert_eq(counters.len(), 1U);
    ib::assert_flt_eq(counters.find("rate")->value, 9.0);
    ib::assert_eq(counters.find("rate")->flags, Counter::IS_RATE);

    counters.find_mut("rate")->value = 4.0;
    ib::assert_flt_eq(counters.find("rate")->value, 4.0);
}

IB_TEST(counters_clone_is_independent)
{
    auto counters = UserCounters{};
    counters.set("a", Counter{1.0});
    counters.set("b", Counter{2.0});

    auto copy = counters.clone();
    copy.get_or_insert("a").value = 10.0;
    copy.set("c", Counter{3.0});

    ib::assert_eq(counters.len(), 2U);
    ib::assert_flt_eq(counters.find("a")->value, 1.0);
    ib::assert_eq(copy.len(), 3U);
    ib::assert_flt_eq(copy.find("a")->value, 10.0);

    counters.clear();
    ib::assert_(counters.is_empty(), "clear removes every counter");
    ib::assert_eq(copy.len(), 3U);
}

// MARK: Barrier (benchmark_gtest.cc)

IB_TEST(barrier_single_threaded_wait_and_teardown)
{
    for (auto i = 0; i < 100; ++i)
    {
        auto barrier = Barrier{1};
        ib::assert_(barrier.wait(), "the only thread of a run is the last one to arrive");
    }
}

IB_TEST(thread_manager_barrier_passes_a_single_thread)
{
    auto manager = ThreadManager{1};
    ib::assert_(manager.start_stop_barrier(), "the only thread is the last to arrive at the start");
    ib::assert_(manager.start_stop_barrier(), "the only thread is the last to arrive at the stop");
    manager.notify_thread_complete();
}

}  // namespace ib::bench::test
