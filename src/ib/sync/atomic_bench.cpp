// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/sync/atomic.hpp"

// `Atomic`, on one thread and on four that share the same word: what the operation costs, and what it costs
// when the cache line it is in keeps moving between cores.

namespace ib::bench::suites
{

// the word all threads of a run work on
static auto shared_word() -> sync::Atomic<u64>&
{
    static auto word = sync::Atomic<u64>{};
    return word;
}

// Adds one to the word.
static void atomic_fetch_add(State& state)
{
    auto& word = shared_word();
    for (auto _ : state)
    {
        auto before = word.fetch_add(1, sync::Ordering::Relaxed);
        bench::do_not_optimize(before);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(atomic_fetch_add).name("sync/atomic/fetch_add").threads(1).threads(4).unit(TimeUnit::Nanosecond);

// Adds one with compare-and-swap: reads the word, and writes it back one higher unless another thread wrote in
// between, in which case it starts over. The counter says how often that happens per iteration.
static void atomic_compare_exchange(State& state)
{
    auto& word = shared_word();
    auto retries = u64{0};
    for (auto _ : state)
    {
        auto current = word.load(sync::Ordering::Relaxed);
        while (!word.compare_exchange(current, current + 1, sync::Ordering::AcqRel, sync::Ordering::Relaxed))
        {
            current = word.load(sync::Ordering::Relaxed);
            retries += 1;
        }
    }
    state.set_items_processed(state.iterations());
    state.set_counter("retries", f64(retries), Counter::AVG_ITERATIONS);
}
BENCHMARK(atomic_compare_exchange)
    .name("sync/atomic/compare_exchange")
    .threads(1)
    .threads(4)
    .unit(TimeUnit::Nanosecond);

// Reads the word, which threads can do at the same time without getting in each other's way.
static void atomic_load(State& state)
{
    auto& word = shared_word();
    for (auto _ : state)
    {
        auto value = word.load(sync::Ordering::Acquire);
        bench::do_not_optimize(value);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(atomic_load).name("sync/atomic/load").threads(1).threads(4).unit(TimeUnit::Nanosecond);

// Writes the word, in the order every other operation on it has to respect.
static void atomic_store(State& state)
{
    auto& word = shared_word();
    auto value = u64{0};
    for (auto _ : state)
    {
        value += 1;
        word.store(value, sync::Ordering::SeqCst);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(atomic_store).name("sync/atomic/store").threads(1).threads(4).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
