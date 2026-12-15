// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"
#include "ib/sync/atomic.hpp"
#include "ib/thread.hpp"

// Threads: what it costs to start them and to wait for them, and the small calls a thread makes about itself.

namespace ib::bench::suites
{

// Starts N threads that do next to nothing and waits for all of them. The time is the time of the thread that
// starts them, on the wall clock: the CPU time of that thread would leave out the waiting.
static void thread_spawn_join(State& state)
{
    const auto n = usize(state.range(0));
    auto ran = sync::Atomic<u64>{};
    auto handles = Vec<thread::JoinHandle>::with_capacity(n);
    for (auto _ : state)
    {
        for (auto i = usize{0}; i < n; ++i)
        {
            handles.push(thread::spawn([&ran] { ran.fetch_add(1, sync::Ordering::Relaxed); }));
        }
        for (auto& handle : handles.as_mut_slice())
        {
            handle.join();
        }
        handles.clear();
    }
    bench::do_not_optimize(ran);
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(thread_spawn_join)
    .name("thread/spawn_join")
    .arg(1)
    .arg(2)
    .arg(4)
    .arg(8)
    .use_real_time()
    .unit(TimeUnit::Microsecond);

// The same with a scope, which joins its threads when it ends.
static void thread_scope(State& state)
{
    const auto n = usize(state.range(0));
    auto ran = sync::Atomic<u64>{};
    for (auto _ : state)
    {
        auto scope = thread::Scope{};
        for (auto i = usize{0}; i < n; ++i)
        {
            scope.spawn([&ran] { ran.fetch_add(1, sync::Ordering::Relaxed); });
        }
    }
    bench::do_not_optimize(ran);
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(thread_scope).name("thread/scope").arg(1).arg(2).arg(4).arg(8).use_real_time().unit(TimeUnit::Microsecond);

// Asks for the id of the thread that is running.
static void thread_current_id(State& state)
{
    for (auto _ : state)
    {
        auto id = thread::current_id();
        bench::do_not_optimize(id);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(thread_current_id).name("thread/current_id").unit(TimeUnit::Nanosecond);

// Gives up the rest of the time slice, with nobody waiting for it.
static void thread_yield_now(State& state)
{
    for (auto _ : state)
    {
        thread::yield_now();
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(thread_yield_now).name("thread/yield_now").unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
