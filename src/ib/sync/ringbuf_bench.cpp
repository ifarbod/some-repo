// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/sync/ringbuf.hpp"

// `RingBuf`, the bounded queue without a lock that the channels are built on, on one thread and on four.

namespace ib::bench::suites
{

static constexpr usize RING_CAPACITY = 1024;

// The ring all threads of a run share. Every benchmark here takes out what it put in, so it is empty between
// runs.
static auto shared_ring() -> sync::RingBuf<u64>&
{
    static auto ring = sync::RingBuf<u64>::with_capacity(RING_CAPACITY);
    return ring;
}

// One value in and one out. On one thread this is what the two operations cost. On four, every thread still
// puts in before it takes out, so the ring never holds more than four values, but the threads go for the same
// two indices.
//
// Either operation can fail there, and is tried again until it does not. A take finds nothing while the value
// that is next in line is still being put in by another thread. And a put can be turned away although the ring
// is all but empty: a thread that is descheduled halfway through a take keeps its cell, and the others, a
// thousand puts later, are back at that cell and find it occupied. The two counters say how often each
// happens per iteration.
static void ringbuf_push_pop(State& state)
{
    auto& ring = shared_ring();
    auto refused = u64{0};
    auto empty = u64{0};
    auto next = u64{0};
    for (auto _ : state)
    {
        next += 1;
        while (ring.push(next).is_some())
        {
            refused += 1;
        }

        auto value = ring.pop();
        while (value.is_none())
        {
            empty += 1;
            value = ring.pop();
        }
        bench::do_not_optimize(value);
    }
    state.set_items_processed(state.iterations());
    state.set_counter("refused", f64(refused), Counter::AVG_ITERATIONS);
    state.set_counter("empty", f64(empty), Counter::AVG_ITERATIONS);
}
BENCHMARK(ringbuf_push_pop).name("sync/ringbuf/push_pop").threads(1).threads(4).unit(TimeUnit::Nanosecond);

// Fills a ring of its own to the brim and empties it again, on one thread: the ring as a buffer, with every
// cell written and read once per round.
static void ringbuf_fill_drain(State& state)
{
    auto ring = sync::RingBuf<u64>::with_capacity(RING_CAPACITY);
    for (auto _ : state)
    {
        for (auto i = u64{0}; i < RING_CAPACITY; ++i)
        {
            static_cast<void>(ring.push(i));
        }
        auto sum = u64{0};
        while (const auto value = ring.pop())
        {
            sum += *value;
        }
        bench::do_not_optimize(sum);
    }
    state.set_items_processed(state.iterations() * i64(RING_CAPACITY));
}
BENCHMARK(ringbuf_fill_drain).name("sync/ringbuf/fill_drain").unit(TimeUnit::Nanosecond);

// What a full ring and an empty one cost to ask: a put that is turned away, and a take that finds nothing.
static void ringbuf_full_empty(State& state)
{
    auto full = sync::RingBuf<u64>::with_capacity(4);
    for (auto i = u64{0}; i < 4; ++i)
    {
        static_cast<void>(full.push(i));
    }
    auto empty = sync::RingBuf<u64>::with_capacity(4);

    for (auto _ : state)
    {
        auto refused = full.push(u64{9});
        bench::do_not_optimize(refused);

        auto nothing = empty.pop();
        bench::do_not_optimize(nothing);
    }
    state.set_items_processed(state.iterations() * 2);
}
BENCHMARK(ringbuf_full_empty).name("sync/ringbuf/full_empty").unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
