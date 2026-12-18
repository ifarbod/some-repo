// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/benchmark.cc (the State members) and src/counter.cc to the ib
// standard library (no STL). See docs/THIRD_PARTY.md.

#include "ib/bench/state.hpp"

#include "ib/bench/runner.hpp"

namespace ib::bench
{

// MARK: UserCounters

auto UserCounters::place_of(Str name) const -> Place
{
    auto lo = usize{0};
    auto hi = m_entries.len();
    while (lo < hi)
    {
        const auto mid = lo + (hi - lo) / 2;
        const auto order = m_entries[mid]->name.as_str().cmp(name);
        if (order == 0)
        {
            return Place{mid, true};
        }
        if (order < 0)
        {
            lo = mid + 1;
        }
        else
        {
            hi = mid;
        }
    }

    // not there: `lo` is the first entry with a greater name, which is where `name` would keep the order
    return Place{lo, false};
}

auto UserCounters::find(Str name) const -> Option<const Counter&>
{
    if (const auto place = this->place_of(name); place.found)
    {
        return m_entries[place.idx]->counter;
    }
    return {};
}

auto UserCounters::find_mut(Str name) -> Option<Counter&>
{
    if (const auto place = this->place_of(name); place.found)
    {
        return m_entries[place.idx]->counter;
    }
    return {};
}

auto UserCounters::get_or_insert(Str name) -> Counter&
{
    const auto place = this->place_of(name);
    if (place.found)
    {
        return m_entries[place.idx]->counter;
    }
    return m_entries.insert(place.idx, Box<Entry>::new_(String::from(name), Counter{}))->counter;
}

void UserCounters::set(Str name, Counter counter)
{
    this->get_or_insert(name) = counter;
}

auto UserCounters::clone() const -> UserCounters
{
    auto res = UserCounters{};
    res.m_entries.reserve(m_entries.len());
    for (const auto& entry : m_entries)
    {
        res.m_entries.push(Box<Entry>::new_(entry->name.clone(), entry->counter));
    }
    return res;
}

void UserCounters::increment(const UserCounters& other)
{
    // the counters that are in both, or only here
    for (auto& entry : m_entries)
    {
        if (const auto counter = other.find(entry->name.as_str()))
        {
            entry->counter.value += counter->value;
        }
    }
    // the counters that are only in `other`
    for (const auto& entry : other.m_entries)
    {
        if (this->find(entry->name.as_str()).is_none())
        {
            this->set(entry->name.as_str(), entry->counter);
        }
    }
}

static auto finish_counter(const Counter& c, IterationCount iterations, f64 cpu_time, f64 num_threads) -> f64
{
    auto v = c.value;
    if ((c.flags & Counter::IS_RATE) != 0)
    {
        v /= cpu_time;
    }
    if ((c.flags & Counter::AVG_THREADS) != 0)
    {
        v /= num_threads;
    }
    if ((c.flags & Counter::IS_ITERATION_INVARIANT) != 0)
    {
        v *= f64(iterations);
    }
    if ((c.flags & Counter::AVG_ITERATIONS) != 0)
    {
        v /= f64(iterations);
    }

    // inverting always comes last
    if ((c.flags & Counter::INVERT) != 0)
    {
        v = 1.0 / v;
    }
    return v;
}

void UserCounters::finish(IterationCount iterations, f64 cpu_time, f64 num_threads)
{
    for (auto& entry : m_entries)
    {
        entry->counter.value = finish_counter(entry->counter, iterations, cpu_time, num_threads);
    }
}

auto UserCounters::same_names(const UserCounters& other) const -> bool
{
    if (this == &other)
    {
        return true;
    }
    if (m_entries.len() != other.m_entries.len())
    {
        return false;
    }
    for (const auto& entry : m_entries)
    {
        if (other.find(entry->name.as_str()).is_none())
        {
            return false;
        }
    }
    return true;
}

// MARK: State

State::State(Str name, IterationCount max_iters, Slice<const i64> ranges, i32 thread_i, i32 n_threads,
    ThreadTimer* timer, ThreadManager* manager)
    : m_max_iterations{max_iters}
    , m_range{ranges}
    , m_name{name}
    , m_thread_index{thread_i}
    , m_threads{n_threads}
    , m_timer{timer}
    , m_manager{manager}
{
    ib::assert_(m_max_iterations != 0, "State: at least one iteration must be run");
    ib::assert_(m_thread_index < m_threads, "State: thread_index(={}) must be less than threads(={})", m_thread_index,
        m_threads);

    // The members the loop touches have to sit on the first cache line. A State is made once per run and thread
    // and never inside the loop, so the check costs nothing that is measured.
    const auto hot_end = reinterpret_cast<const char*>(&m_skipped) + sizeof(m_skipped);
    ib::assert_(usize(hot_end - reinterpret_cast<const char*>(this)) <= usize(IB_HOST_CACHE_LINE_SIZE),
        "State: the members the loop touches do not fit in the first cache line");
}

void State::pause_timing()
{
    ib::assert_(this->in_timed_section(), "State::pause_timing: called outside of the benchmark loop");
    // the time accumulated so far is kept
    m_timer->stop_timer();
}

void State::resume_timing()
{
    ib::assert_(this->in_timed_section(), "State::resume_timing: called outside of the benchmark loop");
    m_timer->start_timer();
}

void State::skip(Str reason)
{
    m_skipped = Skipped::WithMessage;
    {
        const auto guard = m_manager->benchmark_mutex().lock();
        if (m_manager->results.skipped == Skipped::No)
        {
            m_manager->results.skip_message = String::from(reason);
            m_manager->results.skipped = m_skipped;
        }
    }
    m_total_iterations = 0;
    if (m_timer->running())
    {
        m_timer->stop_timer();
    }
}

void State::skip_with_error(Str msg)
{
    m_skipped = Skipped::WithError;
    {
        const auto guard = m_manager->benchmark_mutex().lock();
        if (m_manager->results.skipped == Skipped::No)
        {
            m_manager->results.skip_message = String::from(msg);
            m_manager->results.skipped = m_skipped;
        }
    }
    m_total_iterations = 0;
    if (m_timer->running())
    {
        m_timer->stop_timer();
    }
}

void State::set_iteration_time(f64 seconds)
{
    m_timer->set_iteration_time(seconds);
}

void State::set_label(Str label)
{
    const auto guard = m_manager->benchmark_mutex().lock();
    m_manager->results.report_label = String::from(label);
}

void State::range_out_of_bounds(usize idx) const
{
    panic::panic_fmt(panic::SourceLoc::current(), "State::range: idx(={}) out of range(={})", idx, m_range.len());
}

void State::start_keep_running()
{
    ib::assert_(!m_started && !m_finished, "State: the benchmark loop was started twice");
    m_started = true;
    m_total_iterations = this->skipped() ? 0 : m_max_iterations;
    m_manager->start_stop_barrier();
    if (!this->skipped())
    {
        m_timer->start_timer();
    }
}

void State::finish_keep_running()
{
    ib::assert_(m_started && (!m_finished || this->skipped()), "State: the benchmark loop was finished twice");
    if (!this->skipped())
    {
        m_timer->stop_timer();
    }
    // the counter has wrapped around past 0 by now
    m_total_iterations = 0;
    m_finished = true;
    m_manager->start_stop_barrier();
}

}  // namespace ib::bench
