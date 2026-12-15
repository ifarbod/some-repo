// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/timers.cc and src/thread_timer.h to the ib standard library
// (no STL). See docs/THIRD_PARTY.md.

#include "ib/bench/timer.hpp"

#include "ib/macros.hpp"
#include "ib/time.hpp"

#if OS(WINDOWS)
#include <Windows.h>
#else
#include <time.h>
#endif

namespace ib::bench
{

auto real_time_now() -> f64
{
    constexpr auto SECS_PER_NANO = 1e-9;
    return f64(time::Instant::now().m_nanos) * SECS_PER_NANO;
}

// MARK: CPU time

// `ib::sys` has no CPU clock, so the two readings live here, one implementation per platform.

#if OS(WINDOWS)

static auto make_time(const ::FILETIME& kernel_time, const ::FILETIME& user_time) -> f64
{
    // a FILETIME counts intervals of 100 ns
    constexpr auto SECS_PER_TICK = 1e-7;

    const auto kernel = (u64{kernel_time.dwHighDateTime} << 32) | u64{kernel_time.dwLowDateTime};
    const auto user = (u64{user_time.dwHighDateTime} << 32) | u64{user_time.dwLowDateTime};
    return (f64(kernel) + f64(user)) * SECS_PER_TICK;
}

auto process_cpu_usage() -> f64
{
    auto creation_time = ::FILETIME{};
    auto exit_time = ::FILETIME{};
    auto kernel_time = ::FILETIME{};
    auto user_time = ::FILETIME{};
    const auto ok = ::GetProcessTimes(::GetCurrentProcess(), &creation_time, &exit_time, &kernel_time, &user_time);
    ib::assert_(ok != 0, "bench::process_cpu_usage: GetProcessTimes() failed");
    return make_time(kernel_time, user_time);
}

auto thread_cpu_usage() -> f64
{
    auto creation_time = ::FILETIME{};
    auto exit_time = ::FILETIME{};
    auto kernel_time = ::FILETIME{};
    auto user_time = ::FILETIME{};
    const auto ok = ::GetThreadTimes(::GetCurrentThread(), &creation_time, &exit_time, &kernel_time, &user_time);
    ib::assert_(ok != 0, "bench::thread_cpu_usage: GetThreadTimes() failed");
    return make_time(kernel_time, user_time);
}

#elif OS(EMSCRIPTEN)

// The CPU clocks read 0 on Emscripten. Its code has no long blocking system calls, so the wall clock stands in
// for both, as upstream does.

auto process_cpu_usage() -> f64
{
    return bench::real_time_now();
}

auto thread_cpu_usage() -> f64
{
    return bench::real_time_now();
}

#else

static auto read_clock(clockid_t id, Str name) -> f64
{
    constexpr auto SECS_PER_NANO = 1e-9;

    auto ts = ::timespec{};
    const auto ret = ::clock_gettime(id, &ts);
    ib::assert_(ret == 0, "bench: clock_gettime({}) failed", name);
    return f64(ts.tv_sec) + f64(ts.tv_nsec) * SECS_PER_NANO;
}

auto process_cpu_usage() -> f64
{
    return read_clock(CLOCK_PROCESS_CPUTIME_ID, "CLOCK_PROCESS_CPUTIME_ID");
}

auto thread_cpu_usage() -> f64
{
#if defined(CLOCK_THREAD_CPUTIME_ID)
    return read_clock(CLOCK_THREAD_CPUTIME_ID, "CLOCK_THREAD_CPUTIME_ID");
#else
    // no per-thread clock on this system, the process clock is the closest there is
    return bench::process_cpu_usage();
#endif
}

#endif

// MARK: Clock

auto Clock::system() -> Clock
{
    return Clock{
        .real = [](void*) { return bench::real_time_now(); },
        .thread_cpu = [](void*) { return bench::thread_cpu_usage(); },
        .process_cpu = [](void*) { return bench::process_cpu_usage(); },
        .ctx = nullptr,
    };
}

// MARK: ThreadTimer

ThreadTimer::ThreadTimer(const Clock& clock, bool measure_process_cpu_time)
    : m_clock{clock}, m_measure_process_cpu_time{measure_process_cpu_time}
{
}

void ThreadTimer::start_timer()
{
    m_running = true;
    m_start_real_time = m_clock.real_now();
    m_start_cpu_time = this->read_cpu_timer_of_choice();
}

void ThreadTimer::stop_timer()
{
    ib::assert_(m_running, "ThreadTimer::stop_timer: the timer is not running");
    m_running = false;
    m_real_time_used += m_clock.real_now() - m_start_real_time;

    // rounding can make the difference come out negative, which no time ever is
    m_cpu_time_used += cmp::max(this->read_cpu_timer_of_choice() - m_start_cpu_time, 0.0);
}

void ThreadTimer::set_iteration_time(f64 seconds)
{
    m_manual_time_used += seconds;
}

auto ThreadTimer::running() const -> bool
{
    return m_running;
}

auto ThreadTimer::real_time_used() const -> f64
{
    ib::assert_(!m_running, "ThreadTimer::real_time_used: the timer is still running");
    return m_real_time_used;
}

auto ThreadTimer::cpu_time_used() const -> f64
{
    ib::assert_(!m_running, "ThreadTimer::cpu_time_used: the timer is still running");
    return m_cpu_time_used;
}

auto ThreadTimer::manual_time_used() const -> f64
{
    ib::assert_(!m_running, "ThreadTimer::manual_time_used: the timer is still running");
    return m_manual_time_used;
}

auto ThreadTimer::read_cpu_timer_of_choice() const -> f64
{
    if (m_measure_process_cpu_time)
    {
        return m_clock.process_cpu_now();
    }
    return m_clock.thread_cpu_now();
}

}  // namespace ib::bench
