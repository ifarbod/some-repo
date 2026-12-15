// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/collections/queue.hpp"

// `Queue`, at the sizes of the plan: 16, 256, 4096 and 65536 elements of eight bytes.

namespace ib::bench::suites
{

// Fills a queue that starts empty. The buffer grows on the way.
static void queue_push(State& state)
{
    const auto n = usize(state.range(0));
    for (auto _ : state)
    {
        auto q = collections::Queue<i64>{};
        for (auto i = usize{0}; i < n; ++i)
        {
            q.push(i64(i));
        }
        bench::do_not_optimize(q);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(queue_push).name("collections/queue/push").arg(16).arg(256).arg(4096).arg(65536).unit(TimeUnit::Nanosecond);

// Fills a queue that has the room, and empties it again.
static void queue_fill_drain(State& state)
{
    const auto n = usize(state.range(0));
    auto q = collections::Queue<i64>::with_capacity(n);
    for (auto _ : state)
    {
        for (auto i = usize{0}; i < n; ++i)
        {
            q.push(i64(i));
        }
        auto sum = i64{0};
        while (const auto x = q.pop())
        {
            sum += *x;
        }
        bench::do_not_optimize(sum);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(queue_fill_drain)
    .name("collections/queue/fill_drain")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// A queue that holds N elements, with one going in at the back and one coming out at the front, N times over:
// the queue as something that is passed through. The elements go round the buffer as they do.
static void queue_push_pop(State& state)
{
    const auto n = usize(state.range(0));
    auto q = collections::Queue<i64>::with_capacity(n + 1);
    for (auto i = usize{0}; i < n; ++i)
    {
        q.push(i64(i));
    }

    for (auto _ : state)
    {
        auto sum = i64{0};
        for (auto i = usize{0}; i < n; ++i)
        {
            q.push(i64(i));
            sum += *q.pop();
        }
        bench::do_not_optimize(sum);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(queue_push_pop)
    .name("collections/queue/push_pop")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// Goes over a queue of N elements and adds them up. The queue was passed through halfway before, so its
// elements are in two pieces of the buffer.
static void queue_iterate(State& state)
{
    const auto n = usize(state.range(0));
    auto q = collections::Queue<i64>::with_capacity(n);
    for (auto i = usize{0}; i < n; ++i)
    {
        q.push(i64(i));
    }
    for (auto i = usize{0}; i < n / 2; ++i)
    {
        const auto x = q.pop();
        q.push(*x);
    }
    bench::do_not_optimize(q);

    for (auto _ : state)
    {
        auto sum = i64{0};
        auto it = q.iter();
        while (const auto x = it.next())
        {
            sum += *x;
        }
        bench::do_not_optimize(sum);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(queue_iterate)
    .name("collections/queue/iterate")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
