// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/sync/mutex.hpp"

namespace ib::bench::suites
{

// the mutex all threads of a run go through, and what it guards
struct GuardedCounter
{
    sync::Mutex mutex{};
    IB_GUARDED_BY(mutex) u64 value = 0;
};

static auto guarded() -> GuardedCounter&
{
    static auto instance = GuardedCounter{};
    return instance;
}

// Locks, adds one and unlocks. On one thread this is what an uncontended lock costs; on four, the threads take
// the lock from each other, and the time is what a thread waits for its turn on top of that.
static void mutex_lock(State& state)
{
    auto& shared = guarded();
    for (auto _ : state)
    {
        const auto guard = shared.mutex.lock();
        shared.value += 1;
        bench::do_not_optimize(shared.value);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(mutex_lock).name("sync/mutex/lock").threads(1).threads(4).unit(TimeUnit::Nanosecond);

// The same with `try_lock`, which gives up where `lock` waits. A thread that does not get the lock has done an
// iteration all the same, so on four threads this is the cost of trying, and the counter says how often the
// lock was got.
static void mutex_try_lock(State& state)
{
    auto& shared = guarded();
    auto& acquired = state.counter("acquired");
    acquired.flags = Counter::AVG_ITERATIONS;

    for (auto _ : state)
    {
        if (const auto guard = shared.mutex.try_lock())
        {
            shared.value += 1;
            bench::do_not_optimize(shared.value);
            acquired.value += 1.0;
        }
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(mutex_try_lock).name("sync/mutex/try_lock").threads(1).threads(4).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
