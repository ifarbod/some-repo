// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"

// `Vec`, at the sizes of the plan: 16, 256, 4096 and 65536 elements of eight bytes.

namespace ib::bench::suites
{

// a vector of `n` elements that count up from zero, with room for `extra` more
static auto counting_vec(usize n, usize extra) -> Vec<i64>
{
    auto v = Vec<i64>::with_capacity(n + extra);
    for (auto i = usize{0}; i < n; ++i)
    {
        v.push(i64(i));
    }
    return v;
}

// MARK: push

// Fills a vector that starts empty. The buffer grows on the way, so this is the cost of an element with the
// reallocations spread over all of them, and with the buffer given back at the end.
static void vec_push(State& state)
{
    const auto n = usize(state.range(0));
    for (auto _ : state)
    {
        auto v = Vec<i64>{};
        for (auto i = usize{0}; i < n; ++i)
        {
            v.push(i64(i));
        }
        bench::do_not_optimize(v);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(vec_push).name("alloc/vec/push").arg(16).arg(256).arg(4096).arg(65536).unit(TimeUnit::Nanosecond);

// Fills a vector that has the room: the cost of the element alone.
static void vec_push_reserved(State& state)
{
    const auto n = usize(state.range(0));
    auto v = Vec<i64>::with_capacity(n);
    for (auto _ : state)
    {
        v.clear();
        for (auto i = usize{0}; i < n; ++i)
        {
            v.push(i64(i));
        }
        bench::do_not_optimize(v);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(vec_push_reserved)
    .name("alloc/vec/push_reserved")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// MARK: insert and remove

// One insert at the front of a vector of N elements, which moves all of them, and a pop that takes the vector
// back to its size.
static void vec_insert_front(State& state)
{
    auto v = counting_vec(usize(state.range(0)), 1);
    for (auto _ : state)
    {
        v.insert(0, -1);
        bench::do_not_optimize(v);
        static_cast<void>(v.pop());
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(vec_insert_front)
    .name("alloc/vec/insert_front")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// The same in the middle, which moves half of them.
static void vec_insert_middle(State& state)
{
    const auto n = usize(state.range(0));
    auto v = counting_vec(n, 1);
    for (auto _ : state)
    {
        v.insert(n / 2, -1);
        bench::do_not_optimize(v);
        static_cast<void>(v.pop());
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(vec_insert_middle)
    .name("alloc/vec/insert_middle")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// One remove at the front of a vector of N elements, which moves all the others, and a push that takes the
// vector back to its size.
static void vec_remove_front(State& state)
{
    auto v = counting_vec(usize(state.range(0)), 0);
    for (auto _ : state)
    {
        auto x = v.remove(0);
        bench::do_not_optimize(x);
        v.push(x);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(vec_remove_front)
    .name("alloc/vec/remove_front")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// The same in the middle.
static void vec_remove_middle(State& state)
{
    const auto n = usize(state.range(0));
    auto v = counting_vec(n, 0);
    for (auto _ : state)
    {
        auto x = v.remove(n / 2);
        bench::do_not_optimize(x);
        v.push(x);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(vec_remove_middle)
    .name("alloc/vec/remove_middle")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// The remove that does not keep the order: the last element takes the place of the one that goes.
static void vec_swap_remove(State& state)
{
    auto v = counting_vec(usize(state.range(0)), 0);
    for (auto _ : state)
    {
        auto x = v.swap_remove(0);
        bench::do_not_optimize(x);
        v.push(x);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(vec_swap_remove)
    .name("alloc/vec/swap_remove")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// MARK: iterate

// Adds up the elements.
static void vec_sum(State& state)
{
    auto v = counting_vec(usize(state.range(0)), 0);

    // the elements are somewhere the compiler cannot see into, so it adds them up every time
    bench::do_not_optimize(v);
    for (auto _ : state)
    {
        auto sum = i64{0};
        for (const auto x : v.as_slice())
        {
            sum += x;
        }
        bench::do_not_optimize(sum);
    }
    state.set_items_processed(state.iterations() * state.range(0));
    state.set_bytes_processed(state.iterations() * state.range(0) * i64(sizeof(i64)));
}
BENCHMARK(vec_sum).name("alloc/vec/sum").arg(16).arg(256).arg(4096).arg(65536).unit(TimeUnit::Nanosecond);

// Copies the vector: a buffer of its own and the elements into it.
static void vec_clone(State& state)
{
    const auto v = counting_vec(usize(state.range(0)), 0);
    for (auto _ : state)
    {
        auto copy = v.clone();
        bench::do_not_optimize(copy);
    }
    state.set_items_processed(state.iterations() * state.range(0));
    state.set_bytes_processed(state.iterations() * state.range(0) * i64(sizeof(i64)));
}
BENCHMARK(vec_clone).name("alloc/vec/clone").arg(16).arg(256).arg(4096).arg(65536).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
