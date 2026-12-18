// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/testing.hpp"
#include "ib/bench/timer.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

using testing::FakeClock;

IB_TEST(timer_accumulates_between_start_and_stop)
{
    auto fake = FakeClock{};
    auto timer = ThreadTimer{fake.clock(), false};
    ib::assert_(!timer.running(), "a new timer is stopped");

    timer.start_timer();
    ib::assert_(timer.running(), "a started timer is running");
    fake.advance(2.0, 1.5);
    timer.stop_timer();
    ib::assert_(!timer.running(), "a stopped timer is not running");

    ib::assert_flt_eq(timer.real_time_used(), 2.0);
    ib::assert_flt_eq(timer.cpu_time_used(), 1.5);
    ib::assert_flt_eq(timer.manual_time_used(), 0.0);
}

IB_TEST(timer_leaves_out_the_time_while_stopped)
{
    auto fake = FakeClock{};
    auto timer = ThreadTimer{fake.clock(), false};

    timer.start_timer();
    fake.advance(1.0, 1.0);
    timer.stop_timer();

    // a pause: this must not be counted
    fake.advance(10.0, 10.0);

    timer.start_timer();
    fake.advance(0.5, 0.25);
    timer.stop_timer();

    ib::assert_flt_eq(timer.real_time_used(), 1.5);
    ib::assert_flt_eq(timer.cpu_time_used(), 1.25);
}

IB_TEST(timer_reads_the_cpu_clock_it_was_made_for)
{
    auto fake = FakeClock{};
    auto thread_timer = ThreadTimer{fake.clock(), false};
    auto process_timer = ThreadTimer{fake.clock(), true};

    thread_timer.start_timer();
    process_timer.start_timer();
    fake.real += 1.0;
    fake.thread_cpu += 0.25;
    fake.process_cpu += 0.75;
    thread_timer.stop_timer();
    process_timer.stop_timer();

    ib::assert_flt_eq(thread_timer.cpu_time_used(), 0.25);
    ib::assert_flt_eq(process_timer.cpu_time_used(), 0.75);
    ib::assert_flt_eq(thread_timer.real_time_used(), 1.0);
    ib::assert_flt_eq(process_timer.real_time_used(), 1.0);
}

IB_TEST(timer_never_reports_negative_cpu_time)
{
    auto fake = FakeClock{};
    auto timer = ThreadTimer{fake.clock(), false};

    // a CPU clock that reads lower at the end than at the start, as rounding can make it
    timer.start_timer();
    fake.real += 1.0;
    fake.thread_cpu -= 0.125;
    timer.stop_timer();

    ib::assert_flt_eq(timer.cpu_time_used(), 0.0);
    ib::assert_flt_eq(timer.real_time_used(), 1.0);
}

IB_TEST(timer_manual_time_adds_up_on_its_own)
{
    auto fake = FakeClock{};
    auto timer = ThreadTimer{fake.clock(), false};

    timer.set_iteration_time(0.25);
    timer.set_iteration_time(0.5);

    ib::assert_flt_eq(timer.manual_time_used(), 0.75);
    ib::assert_flt_eq(timer.real_time_used(), 0.0);
    ib::assert_flt_eq(timer.cpu_time_used(), 0.0);
}

IB_TEST(fake_clock_moves_only_when_advanced)
{
    auto fake = FakeClock{};
    const auto clock = fake.clock();

    const auto real = clock.real_now();
    const auto thread_cpu = clock.thread_cpu_now();
    const auto process_cpu = clock.process_cpu_now();
    ib::assert_flt_eq(clock.real_now(), real);

    fake.advance(4.0);
    ib::assert_flt_eq(clock.real_now(), real + 4.0);
    ib::assert_flt_eq(clock.thread_cpu_now(), thread_cpu + 4.0);
    ib::assert_flt_eq(clock.process_cpu_now(), process_cpu + 4.0);

    fake.advance(2.0, 1.0);
    ib::assert_flt_eq(clock.real_now(), real + 6.0);
    ib::assert_flt_eq(clock.thread_cpu_now(), thread_cpu + 5.0);
}

IB_TEST(system_clocks_do_not_run_backwards)
{
    const auto real_a = bench::real_time_now();
    const auto real_b = bench::real_time_now();
    ib::assert_ge(real_b, real_a);

    const auto thread_a = bench::thread_cpu_usage();
    const auto thread_b = bench::thread_cpu_usage();
    ib::assert_ge(thread_a, 0.0);
    ib::assert_ge(thread_b, thread_a);

    const auto process_a = bench::process_cpu_usage();
    const auto process_b = bench::process_cpu_usage();
    ib::assert_ge(process_a, 0.0);
    ib::assert_ge(process_b, process_a);
}

IB_TEST(system_clock_reads_the_real_clocks)
{
    const auto clock = Clock::system();

    const auto before = bench::real_time_now();
    const auto now = clock.real_now();
    const auto after = bench::real_time_now();
    ib::assert_ge(now, before);
    ib::assert_le(now, after);

    ib::assert_ge(clock.thread_cpu_now(), 0.0);
    ib::assert_ge(clock.process_cpu_now(), 0.0);
}

}  // namespace ib::bench::test
