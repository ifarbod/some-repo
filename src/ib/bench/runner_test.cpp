// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/runner.hpp"
#include "ib/bench/testing.hpp"
#include "ib/test/test.hpp"

#if COMPILER(MSVC) && !COMPILER(CLANG)
// _AddressOfReturnAddress
#include <intrin.h>
#endif

// AddressSanitizer puts red zones around a block that is taken off the stack at run time, so the block is larger
// than what was asked for, and by how much depends on its size.
// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#if defined(__SANITIZE_ADDRESS__)
#define IB_BENCH_TEST_PADS_THE_STACK 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define IB_BENCH_TEST_PADS_THE_STACK 1
#endif
#endif
#ifndef IB_BENCH_TEST_PADS_THE_STACK
#define IB_BENCH_TEST_PADS_THE_STACK 0
#endif
// NOLINTEND(cppcoreguidelines-macro-usage)

// The runner is tested on a clock that only moves when a benchmark body moves it. One iteration takes exactly
// TICK seconds, a power of two, so every sum below is exact and the iteration counts the runner settles on are
// the same on every machine.

namespace ib::bench::test
{

using testing::FakeClock;

// one iteration of the bodies below
static constexpr f64 TICK = 1.0 / 1024.0;

// what the bodies report to the test that runs them
struct Probe
{
    FakeClock* clock = nullptr;

    // the iteration count of every attempt the runner made
    Vec<IterationCount> attempts;

    i32 setups = 0;
    i32 teardowns = 0;
    i64 setup_range = 0;

    // where the frame of `body_frame` was
    usize frame = 0;
};

static auto probe() -> Probe&
{
    static auto instance = Probe{};
    return instance;
}

// A registry with one clock, the options that use it, and the probe reset. Stays where it was made: the
// options point at the fake clock.
struct RunnerHarness
{
    FakeClock fake;
    Registry reg;
    RunOptions opts;

public:
    RunnerHarness()
    {
        opts.clock = fake.clock();

        auto& p = probe();
        p.clock = &fake;
        p.attempts.clear();
        p.setups = 0;
        p.teardowns = 0;
        p.setup_range = 0;
        p.frame = 0;
    }

    RunnerHarness(const RunnerHarness&) = IB_DECL_DELETE("the options point at the fake clock of this harness");
    RunnerHarness& operator=(const RunnerHarness&) = IB_DECL_DELETE(
        "the options point at the fake clock of this harness");

    // runs the first instance of the registry through all its repetitions
    auto run(PerFamilyRunReports* family = nullptr) -> RunResults
    {
        auto instances = Vec<Instance>{};
        auto err = String{};
        ib::assert_(reg.find(instances, err), "the registry expands");
        ib::assert_(!instances.is_empty(), "the registry holds an instance");

        auto runner = Runner{instances[0], opts, family};
        while (runner.has_repeats_remaining())
        {
            runner.do_one_repetition();
        }
        return runner.take_results();
    }
};

template <usize N>
static void assert_attempts(const IterationCount (&expected)[N], ib::test::Loc loc = ib::test::Loc::current())
{
    ib::assert_eq(probe().attempts.as_slice(), Slice<const IterationCount>{expected}, loc);
}

// MARK: benchmark bodies

// one TICK of wall time and of CPU time per iteration
static void body_tick(State& state)
{
    probe().attempts.push(state.max_iterations());
    for (auto _ : state)
    {
        probe().clock->advance(TICK);
    }
}

// one TICK of wall time per iteration, a quarter of that in CPU time
static void body_mostly_idle(State& state)
{
    probe().attempts.push(state.max_iterations());
    for (auto _ : state)
    {
        probe().clock->advance(TICK, TICK / 4.0);
    }
}

// a whole second of wall time per iteration and no CPU time: a benchmark that sleeps
static void body_sleeps(State& state)
{
    probe().attempts.push(state.max_iterations());
    for (auto _ : state)
    {
        probe().clock->advance(1.0, 0.0);
    }
}

// takes no time at all, and gets through any iteration count in one step
static void body_instant(State& state)
{
    probe().attempts.push(state.max_iterations());
    while (state.keep_running_batch(state.max_iterations()))
    {
    }
}

// reports its own time and leaves the clocks alone
static void body_manual(State& state)
{
    probe().attempts.push(state.max_iterations());
    for (auto _ : state)
    {
        state.set_iteration_time(TICK);
    }
}

static void body_batches_of_eight(State& state)
{
    probe().attempts.push(state.max_iterations());
    while (state.keep_running_batch(8))
    {
        probe().clock->advance(8.0 * TICK);
    }
}

static void body_skips(State& state)
{
    probe().attempts.push(state.max_iterations());
    state.skip("nothing to measure");
    for (auto _ : state)
    {
        probe().clock->advance(TICK);
    }
}

static void body_never_loops(State& state)
{
    probe().attempts.push(state.max_iterations());
}

static void body_reports(State& state)
{
    probe().attempts.push(state.max_iterations());
    for (auto _ : state)
    {
        probe().clock->advance(TICK);
    }
    state.set_complexity_n(state.range(0));
    state.set_label("warm");
    state.set_items_processed(state.iterations());
    state.set_bytes_processed(state.iterations() * state.range(0));
}

static void on_setup(const State& state)
{
    probe().setups += 1;
    probe().setup_range = state.range(0);
}

static void on_teardown(const State&)
{
    probe().teardowns += 1;
}

// MARK: the iteration search

IB_TEST(runner_grows_the_iteration_count_until_the_run_is_long_enough)
{
    auto h = RunnerHarness{};
    h.reg.add("tick", body_tick);

    const auto results = h.run();

    // 1 and 10 iterations take under a tenth of the 0.5 s: tenfold each time. 100 iterations take 100/1024 s,
    // which is significant, so the next count is 100 * 1.4 * 0.5 / (100/1024) = 716.8, rounded.
    const IterationCount expected[] = {1, 10, 100, 717};
    assert_attempts(expected);

    ib::assert_eq(results.non_aggregates.len(), 1U);
    ib::assert_eq(results.aggregates_only.len(), 0U);

    const auto& report = results.non_aggregates[0];
    ib::assert_eq(report.benchmark_name(), Str{"tick"});
    ib::assert_eq(report.iterations, 717);
    ib::assert_flt_eq(report.real_accumulated_time, 717.0 * TICK);
    ib::assert_flt_eq(report.cpu_accumulated_time, 717.0 * TICK);
    ib::assert_(report.run_type == Run::RunType::Iteration, "a repetition is not an aggregate");
    ib::assert_(report.skipped == Skipped::No, "the run was not skipped");
    ib::assert_eq(report.repetition_index, 0);
    ib::assert_eq(report.repetitions, 1);
    ib::assert_eq(report.threads, 1);
    ib::assert_eq(report.family_index, 0);
    ib::assert_eq(report.per_family_instance_index, 0);
}

IB_TEST(runner_reports_the_time_of_one_iteration_in_the_unit)
{
    auto h = RunnerHarness{};
    h.reg.add("tick", body_tick).unit(TimeUnit::Microsecond);

    const auto results = h.run();
    const auto& report = results.non_aggregates[0];

    // 1/1024 s is 976.5625 us
    ib::assert_(report.time_unit == TimeUnit::Microsecond, "the report carries the unit of the benchmark");
    ib::assert_flt_eq(report.get_adjusted_real_time(), 976.5625);
    ib::assert_flt_eq(report.get_adjusted_cpu_time(), 976.5625);
}

IB_TEST(runner_min_time_of_the_benchmark_wins_over_the_flag)
{
    auto h = RunnerHarness{};
    h.reg.add("tick", body_tick).min_time(0.125);

    const auto results = h.run();

    // 100 iterations are significant for 0.125 s: 100 * 1.4 * 0.125 / (100/1024) = 179.2
    const IterationCount expected[] = {1, 10, 100, 179};
    assert_attempts(expected);
    ib::assert_eq(results.non_aggregates[0].iterations, 179);
    ib::assert_eq(results.non_aggregates[0].benchmark_name(), Str{"tick/min_time:0.125"});
}

IB_TEST(runner_min_time_from_the_flag)
{
    auto h = RunnerHarness{};
    h.opts.min_time = BenchTime::of_time(0.125);
    h.reg.add("tick", body_tick);

    h.run();

    const IterationCount expected[] = {1, 10, 100, 179};
    assert_attempts(expected);
}

IB_TEST(runner_decides_on_cpu_time_by_default)
{
    auto h = RunnerHarness{};
    h.reg.add("idle", body_mostly_idle);

    const auto results = h.run();

    // the CPU clock moves a quarter as fast, so it takes one more tenfold step to become significant:
    // 1000 * 1.4 * 0.5 / (1000/4096) = 2867.2
    const IterationCount expected[] = {1, 10, 100, 1000, 2867};
    assert_attempts(expected);

    const auto& report = results.non_aggregates[0];
    ib::assert_flt_eq(report.real_accumulated_time, 2867.0 * TICK);
    ib::assert_flt_eq(report.cpu_accumulated_time, 2867.0 * TICK / 4.0);
}

IB_TEST(runner_decides_on_real_time_when_asked)
{
    auto h = RunnerHarness{};
    h.reg.add("idle", body_mostly_idle).use_real_time();

    const auto results = h.run();

    const IterationCount expected[] = {1, 10, 100, 717};
    assert_attempts(expected);
    ib::assert_eq(results.non_aggregates[0].benchmark_name(), Str{"idle/real_time"});
}

IB_TEST(runner_accepts_a_run_whose_wall_clock_ran_far_ahead)
{
    auto h = RunnerHarness{};
    h.reg.add("sleeps", body_sleeps);

    const auto results = h.run();

    // no CPU time ever accumulates. The second attempt takes 10 s of wall time, more than five times the 0.5 s,
    // and is reported instead of being grown further.
    const IterationCount expected[] = {1, 10};
    assert_attempts(expected);
    ib::assert_eq(results.non_aggregates[0].iterations, 10);
    ib::assert_flt_eq(results.non_aggregates[0].cpu_accumulated_time, 0.0);
    ib::assert_flt_eq(results.non_aggregates[0].real_accumulated_time, 10.0);
}

IB_TEST(runner_stops_at_the_largest_iteration_count)
{
    auto h = RunnerHarness{};
    h.reg.add("instant", body_instant);

    const auto results = h.run();

    // tenfold from 1 up to 10^12, where the search gives up and reports
    ib::assert_eq(probe().attempts.len(), 13U);
    ib::assert_eq(probe().attempts[12], 1000000000000);
    ib::assert_eq(results.non_aggregates[0].iterations, 1000000000000);
    ib::assert_flt_eq(results.non_aggregates[0].real_accumulated_time, 0.0);
}

IB_TEST(runner_manual_time_drives_the_search)
{
    auto h = RunnerHarness{};
    h.reg.add("manual", body_manual).use_manual_time();

    const auto results = h.run();

    const IterationCount expected[] = {1, 10, 100, 717};
    assert_attempts(expected);

    // the reported "real" time is the time the benchmark reported itself, the clocks did not move
    const auto& report = results.non_aggregates[0];
    ib::assert_flt_eq(report.real_accumulated_time, 717.0 * TICK);
    ib::assert_flt_eq(report.cpu_accumulated_time, 0.0);
    ib::assert_(report.use_real_time_for_initial_big_o, "manual times are fitted as real time");
    ib::assert_eq(report.benchmark_name(), Str{"manual/manual_time"});
}

// MARK: fixed iteration counts

IB_TEST(runner_fixed_iterations_run_exactly_once)
{
    auto h = RunnerHarness{};
    h.reg.add("tick", body_tick).iterations(42);

    const auto results = h.run();

    const IterationCount expected[] = {42};
    assert_attempts(expected);
    ib::assert_eq(results.non_aggregates[0].iterations, 42);
    ib::assert_flt_eq(results.non_aggregates[0].real_accumulated_time, 42.0 * TICK);
}

IB_TEST(runner_iterations_from_the_flag)
{
    auto h = RunnerHarness{};
    h.opts.min_time = BenchTime::of_iters(7);
    h.reg.add("tick", body_tick);

    const auto results = h.run();

    const IterationCount expected[] = {7};
    assert_attempts(expected);
    ib::assert_eq(results.non_aggregates[0].iterations, 7);
}

IB_TEST(runner_iterations_of_the_benchmark_win_over_the_flag)
{
    auto h = RunnerHarness{};
    h.opts.min_time = BenchTime::of_iters(7);
    h.reg.add("tick", body_tick).iterations(3);

    h.run();

    const IterationCount expected[] = {3};
    assert_attempts(expected);
}

IB_TEST(runner_a_batch_reports_the_iterations_it_ran)
{
    auto h = RunnerHarness{};
    h.reg.add("batch", body_batches_of_eight).iterations(10);

    const auto results = h.run();

    // two batches of eight cover the ten iterations that were asked for
    ib::assert_eq(results.non_aggregates[0].iterations, 16);
    ib::assert_flt_eq(results.non_aggregates[0].real_accumulated_time, 16.0 * TICK);
}

// MARK: repetitions

IB_TEST(runner_repetitions_reuse_the_iteration_count)
{
    auto h = RunnerHarness{};
    h.opts.repetitions = 3;
    h.reg.add("tick", body_tick);

    const auto results = h.run();

    const IterationCount expected[] = {1, 10, 100, 717, 717, 717};
    assert_attempts(expected);

    ib::assert_eq(results.non_aggregates.len(), 3U);
    for (auto i = usize{0}; i < 3; ++i)
    {
        const auto& report = results.non_aggregates[i];
        ib::assert_eq(report.iterations, 717);
        ib::assert_eq(report.repetition_index, i64(i));
        ib::assert_eq(report.repetitions, 3);
        ib::assert_flt_eq(report.real_accumulated_time, 717.0 * TICK);
    }
}

IB_TEST(runner_repetitions_of_the_benchmark_win_over_the_flag)
{
    auto h = RunnerHarness{};
    h.opts.repetitions = 5;
    h.reg.add("tick", body_tick).repeats(2).iterations(4);

    const auto results = h.run();

    const IterationCount expected[] = {4, 4};
    assert_attempts(expected);
    ib::assert_eq(results.non_aggregates.len(), 2U);
    ib::assert_eq(results.non_aggregates[1].repetitions, 2);
}

IB_TEST(runner_repetitions_produce_the_aggregates)
{
    auto h = RunnerHarness{};
    h.opts.repetitions = 3;
    h.reg.add("tick", body_tick).iterations(8);

    const auto results = h.run();

    // upstream's four, then the minimum and the maximum
    const Str names[] = {
        "tick/iterations:8_mean",
        "tick/iterations:8_median",
        "tick/iterations:8_stddev",
        "tick/iterations:8_cv",
        "tick/iterations:8_min",
        "tick/iterations:8_max",
    };
    ib::assert_eq(results.aggregates_only.len(), 6U);
    for (auto i = usize{0}; i < 6; ++i)
    {
        ib::assert_eq(results.aggregates_only[i].benchmark_name(), names[i]);
        ib::assert_eq(results.aggregates_only[i].iterations, 3);
    }

    // every repetition took the same 8 ticks: 976562.5 ns per iteration, and no spread
    ib::assert_flt_eq(results.aggregates_only[0].get_adjusted_real_time(), 976562.5);
    ib::assert_flt_eq(results.aggregates_only[1].get_adjusted_real_time(), 976562.5);
    ib::assert_flt_eq(results.aggregates_only[2].real_accumulated_time, 0.0);
    ib::assert_flt_eq(results.aggregates_only[3].real_accumulated_time, 0.0);
    ib::assert_flt_eq(results.aggregates_only[4].get_adjusted_real_time(), 976562.5);
    ib::assert_flt_eq(results.aggregates_only[5].get_adjusted_real_time(), 976562.5);
}

IB_TEST(runner_a_single_repetition_has_no_aggregates)
{
    auto h = RunnerHarness{};
    h.reg.add("tick", body_tick).iterations(8);

    const auto results = h.run();
    ib::assert_eq(results.non_aggregates.len(), 1U);
    ib::assert_eq(results.aggregates_only.len(), 0U);
}

// MARK: warm-up

IB_TEST(runner_warm_up_runs_first_and_is_not_reported)
{
    auto h = RunnerHarness{};
    h.opts.min_warmup_time = 0.125;
    h.reg.add("tick", body_tick);

    const auto results = h.run();

    // the warm-up searches for 0.125 s, then the measurement starts over from one iteration
    const IterationCount expected[] = {1, 10, 100, 179, 1, 10, 100, 717};
    assert_attempts(expected);
    ib::assert_eq(results.non_aggregates.len(), 1U);
    ib::assert_eq(results.non_aggregates[0].iterations, 717);
}

IB_TEST(runner_warm_up_of_the_benchmark)
{
    auto h = RunnerHarness{};
    h.reg.add("tick", body_tick).min_time(0.5).min_warmup_time(0.125);

    h.run();

    const IterationCount expected[] = {1, 10, 100, 179, 1, 10, 100, 717};
    assert_attempts(expected);
}

IB_TEST(runner_warm_up_happens_once_for_all_repetitions)
{
    auto h = RunnerHarness{};
    h.opts.min_warmup_time = 0.125;
    h.opts.repetitions = 2;
    h.reg.add("tick", body_tick);

    h.run();

    const IterationCount expected[] = {1, 10, 100, 179, 1, 10, 100, 717, 717};
    assert_attempts(expected);
}

// MARK: skips and errors

IB_TEST(runner_reports_a_skip_at_once)
{
    auto h = RunnerHarness{};
    h.reg.add("skips", body_skips);

    const auto results = h.run();

    const IterationCount expected[] = {1};
    assert_attempts(expected);

    const auto& report = results.non_aggregates[0];
    ib::assert_(report.skipped == Skipped::WithMessage, "the run is reported as skipped");
    ib::assert_eq(report.skip_message, Str{"nothing to measure"});
    ib::assert_flt_eq(report.real_accumulated_time, 0.0);
    ib::assert_flt_eq(report.cpu_accumulated_time, 0.0);
}

IB_TEST(runner_reports_an_error_when_the_loop_never_ran)
{
    auto h = RunnerHarness{};
    h.reg.add("broken", body_never_loops);

    const auto results = h.run();

    const auto& report = results.non_aggregates[0];
    ib::assert_(report.skipped == Skipped::WithError, "a benchmark without a loop is an error");
    ib::assert_(report.skip_message.starts_with("The benchmark didn't run"), "the error says what happened");
}

// MARK: what a run carries besides time

IB_TEST(runner_passes_the_arguments_and_collects_the_report)
{
    auto h = RunnerHarness{};
    h.reg.add("reports", body_reports).arg(64).iterations(8);

    const auto results = h.run();
    const auto& report = results.non_aggregates[0];

    ib::assert_eq(report.benchmark_name(), Str{"reports/64/iterations:8"});
    ib::assert_eq(report.complexity_n, 64);
    ib::assert_eq(report.report_label, Str{"warm"});

    // 8 items and 8 * 64 bytes in 8 ticks: 1024 items and 65536 bytes per second
    ib::assert_flt_eq(report.counters.find("items_per_second")->value, 1024.0);
    ib::assert_flt_eq(report.counters.find("bytes_per_second")->value, 65536.0);
}

IB_TEST(runner_calls_setup_and_teardown_around_every_attempt)
{
    auto h = RunnerHarness{};
    h.reg.add("tick", body_tick).arg(5).setup(on_setup).teardown(on_teardown);

    h.run();

    ib::assert_eq(probe().attempts.len(), 4U);
    ib::assert_eq(probe().setups, 4);
    ib::assert_eq(probe().teardowns, 4);
    ib::assert_eq(probe().setup_range, 5);
}

IB_TEST(runner_collects_the_runs_of_a_family)
{
    auto h = RunnerHarness{};
    h.opts.repetitions = 2;
    h.reg.add("tick", body_tick).iterations(4);

    auto family = PerFamilyRunReports{};
    const auto results = h.run(&family);

    ib::assert_eq(family.num_runs_done, 2);
    ib::assert_eq(family.runs.len(), 2U);
    ib::assert_eq(family.runs[1].repetition_index, 1);
    ib::assert_eq(family.runs[1].iterations, results.non_aggregates[1].iterations);
}

IB_TEST(runner_leaves_skipped_runs_out_of_the_family)
{
    auto h = RunnerHarness{};
    h.reg.add("skips", body_skips);

    auto family = PerFamilyRunReports{};
    h.run(&family);

    ib::assert_eq(family.num_runs_done, 1);
    ib::assert_eq(family.runs.len(), 0U);
}

// MARK: the position of the stack

// says where its frame is
static void body_frame(State& state)
{
#if COMPILER(GCC) || COMPILER(CLANG)
    probe().frame = reinterpret_cast<usize>(__builtin_frame_address(0));
#else
    probe().frame = reinterpret_cast<usize>(_AddressOfReturnAddress());
#endif
    for (auto _ : state)
    {
        probe().clock->advance(TICK);
    }
}

// where the frame of a benchmark function is when the stack offset is `offset`
static auto frame_at(usize offset) -> usize
{
    auto h = RunnerHarness{};
    h.opts.stack_offset = offset;
    h.reg.add("frame", body_frame).iterations(1);
    static_cast<void>(h.run());
    ib::assert_(probe().frame != 0, "the benchmark ran");
    return probe().frame;
}

// Fil-C implements `__builtin_alloca` as a heap allocation, so the offset does not move the stack there
#if !defined(__FILC__)
IB_TEST(runner_moves_the_frame_of_a_benchmark_down_the_stack)
{
    const auto base = frame_at(0);

    // the same call again is at the same place
    ib::assert_eq(frame_at(0), base);

    const usize offsets[] = {64, 128, 1024, MAX_STACK_OFFSET};
    for (const auto offset : offsets)
    {
        const auto frame = frame_at(offset);
        ib::assert_(frame < base, "an offset of {} moves the frame down: {} against {}", offset, frame, base);

        // By the offset, and by what a sanitizer puts around a block on the stack: not by more than that.
        const auto moved = base - frame;
        ib::assert_(moved >= offset && moved < offset + 256, "an offset of {} moved the frame by {}", offset, moved);
    }
}

#if !IB_BENCH_TEST_PADS_THE_STACK
IB_TEST(runner_moves_the_frame_by_the_offset_exactly)
{
    // every place a frame can have relative to a cache line, which is what the offset is for
    const auto base = frame_at(0);
    const usize offsets[] = {16, 32, 48, 64, 4080};
    for (const auto offset : offsets)
    {
        ib::assert_eq(base - frame_at(offset), offset);
    }
}
#endif
#endif

// MARK: report modes

IB_TEST(runner_report_modes_come_from_the_flags)
{
    {
        auto h = RunnerHarness{};
        h.reg.add("tick", body_tick).iterations(1);
        const auto results = h.run();
        ib::assert_(!results.display_report_aggregates_only, "by default every repetition is displayed");
        ib::assert_(!results.file_report_aggregates_only, "by default every repetition is written");
    }
    {
        auto h = RunnerHarness{};
        h.opts.report_aggregates_only = true;
        h.reg.add("tick", body_tick).iterations(1);
        const auto results = h.run();
        ib::assert_(results.display_report_aggregates_only, "report_aggregates_only covers the display");
        ib::assert_(results.file_report_aggregates_only, "report_aggregates_only covers the file");
    }
    {
        auto h = RunnerHarness{};
        h.opts.display_aggregates_only = true;
        h.reg.add("tick", body_tick).iterations(1);
        const auto results = h.run();
        ib::assert_(results.display_report_aggregates_only, "display_aggregates_only covers the display");
        ib::assert_(!results.file_report_aggregates_only, "display_aggregates_only leaves the file alone");
    }
}

IB_TEST(runner_report_mode_of_the_benchmark_wins_over_the_flags)
{
    {
        auto h = RunnerHarness{};
        h.opts.report_aggregates_only = true;
        h.reg.add("tick", body_tick).iterations(1).report_aggregates_only(false);
        const auto results = h.run();
        ib::assert_(!results.display_report_aggregates_only, "the benchmark asked for every repetition");
        ib::assert_(!results.file_report_aggregates_only, "the benchmark asked for every repetition");
    }
    {
        auto h = RunnerHarness{};
        h.reg.add("tick", body_tick).iterations(1).display_aggregates_only();
        const auto results = h.run();
        ib::assert_(results.display_report_aggregates_only, "the benchmark asked to display aggregates only");
        ib::assert_(!results.file_report_aggregates_only, "the file still gets every repetition");
    }
}

// MARK: Run

IB_TEST(run_benchmark_name_appends_the_aggregate)
{
    auto run = Run{};
    run.run_name.function_name = String::from("f");
    run.run_name.args = String::from("8");
    ib::assert_eq(run.benchmark_name(), Str{"f/8"});

    run.run_type = Run::RunType::Aggregate;
    run.aggregate_name = String::from("median");
    ib::assert_eq(run.benchmark_name(), Str{"f/8_median"});
}

IB_TEST(run_adjusted_times_divide_by_the_iterations)
{
    auto run = Run{};
    run.iterations = 4;
    run.real_accumulated_time = 2.0;
    run.cpu_accumulated_time = 1.0;

    run.time_unit = TimeUnit::Second;
    ib::assert_flt_eq(run.get_adjusted_real_time(), 0.5);
    ib::assert_flt_eq(run.get_adjusted_cpu_time(), 0.25);

    run.time_unit = TimeUnit::Millisecond;
    ib::assert_flt_eq(run.get_adjusted_real_time(), 500.0);

    // an aggregate like the coefficient of variation has no iterations to divide by
    run.iterations = 0;
    run.time_unit = TimeUnit::Second;
    ib::assert_flt_eq(run.get_adjusted_real_time(), 2.0);
}

IB_TEST(run_clone_copies_everything)
{
    auto run = Run{};
    run.run_name.function_name = String::from("f");
    run.report_label = String::from("label");
    run.skip_message = String::from("message");
    run.aggregate_name = String::from("mean");
    run.iterations = 9;
    run.repetition_index = 2;
    run.real_accumulated_time = 1.5;
    run.complexity = BigO::NSquared;
    run.complexity_n = 77;
    run.counters.set("c", Counter{3.0});

    const auto copy = run.clone();
    ib::assert_eq(copy.run_name.str(), Str{"f"});
    ib::assert_eq(copy.report_label, Str{"label"});
    ib::assert_eq(copy.skip_message, Str{"message"});
    ib::assert_eq(copy.aggregate_name, Str{"mean"});
    ib::assert_eq(copy.iterations, 9);
    ib::assert_eq(copy.repetition_index, 2);
    ib::assert_flt_eq(copy.real_accumulated_time, 1.5);
    ib::assert_(copy.complexity == BigO::NSquared, "the complexity is copied");
    ib::assert_eq(copy.complexity_n, 77);
    ib::assert_flt_eq(copy.counters.find("c")->value, 3.0);
}

// MARK: --benchmark_min_time

IB_TEST(parse_bench_min_time_seconds)
{
    const auto with_suffix = bench::parse_bench_min_time("2.5s");
    ib::assert_(with_suffix.is_some(), "`2.5s` is a time");
    ib::assert_(with_suffix->tag == BenchTime::Tag::Time, "`2.5s` is a time");
    ib::assert_flt_eq(with_suffix->time, 2.5);

    const auto bare = bench::parse_bench_min_time("0.25");
    ib::assert_(bare.is_some(), "a number without a suffix is still taken as seconds");
    ib::assert_(bare->tag == BenchTime::Tag::Time, "a number without a suffix is a time");
    ib::assert_flt_eq(bare->time, 0.25);

    const auto whole = bench::parse_bench_min_time("3s");
    ib::assert_flt_eq(whole->time, 3.0);

    const auto empty = bench::parse_bench_min_time("");
    ib::assert_(empty.is_some(), "an empty value is a time of zero");
    ib::assert_(empty->tag == BenchTime::Tag::Time, "an empty value is a time");
    ib::assert_flt_eq(empty->time, 0.0);
}

IB_TEST(parse_bench_min_time_iterations)
{
    const auto iters = bench::parse_bench_min_time("10x");
    ib::assert_(iters.is_some(), "`10x` is an iteration count");
    ib::assert_(iters->tag == BenchTime::Tag::Iters, "`10x` is an iteration count");
    ib::assert_eq(iters->iters, 10);

    // decimal, whatever the leading digits look like
    ib::assert_eq(bench::parse_bench_min_time("010x")->iters, 10);
    ib::assert_eq(bench::parse_bench_min_time("1x")->iters, 1);
}

IB_TEST(parse_bench_min_time_rejects_what_is_neither)
{
    ib::assert_(bench::parse_bench_min_time("x").is_none(), "an iteration count needs digits");
    ib::assert_(bench::parse_bench_min_time("0x").is_none(), "zero iterations cannot be run");
    ib::assert_(bench::parse_bench_min_time("1.5x").is_none(), "an iteration count is a whole number");
    ib::assert_(bench::parse_bench_min_time("-3x").is_none(), "an iteration count is not negative");
    ib::assert_(bench::parse_bench_min_time("s").is_none(), "a time needs a number");
    ib::assert_(bench::parse_bench_min_time("abc").is_none(), "`abc` is not a time");
    ib::assert_(bench::parse_bench_min_time("-1s").is_none(), "a time is not negative");
    ib::assert_(bench::parse_bench_min_time("1.0ms").is_none(), "seconds are the only unit");

    // the inputs of upstream's min_time_parse_gtest.cc, which dies of them where this returns nothing
    ib::assert_(bench::parse_bench_min_time("123ms").is_none(), "seconds are the only unit");
    ib::assert_(bench::parse_bench_min_time("1z").is_none(), "`z` is no unit");
    ib::assert_(bench::parse_bench_min_time("1hs").is_none(), "`hs` is no unit");
}

}  // namespace ib::bench::test
