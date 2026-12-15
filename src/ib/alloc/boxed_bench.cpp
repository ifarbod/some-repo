// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"

// `Box` and the system allocator under it, for objects of 16, 256, 4096 and 65536 bytes.

namespace ib::bench::suites
{

// An object of N bytes. Its constructor writes to both ends and leaves the rest alone: what is measured is the
// block, not the filling of it.
template <usize N>
struct Blob
{
    u8 bytes[N];

public:
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
    Blob()
    {
        bytes[0] = 1;
        bytes[N - 1] = 2;
    }
};

// Makes an object on the heap and drops it again.
template <usize N>
static void box_new_drop(State& state)
{
    for (auto _ : state)
    {
        auto b = Box<Blob<N>>::new_();
        bench::do_not_optimize(b);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK_TEMPLATE(box_new_drop, 16).name("alloc/box/new_drop/16").unit(TimeUnit::Nanosecond);
BENCHMARK_TEMPLATE(box_new_drop, 256).name("alloc/box/new_drop/256").unit(TimeUnit::Nanosecond);
BENCHMARK_TEMPLATE(box_new_drop, 4096).name("alloc/box/new_drop/4096").unit(TimeUnit::Nanosecond);
BENCHMARK_TEMPLATE(box_new_drop, 65536).name("alloc/box/new_drop/65536").unit(TimeUnit::Nanosecond);

// Moves a box, which hands the object on without touching it: the size does not matter.
template <usize N>
static void box_move(State& state)
{
    auto a = Box<Blob<N>>::new_();
    auto b = Box<Blob<N>>{};
    for (auto _ : state)
    {
        b = mem::move(a);
        bench::do_not_optimize(b);
        a = mem::move(b);
        bench::do_not_optimize(a);
    }
    state.set_items_processed(state.iterations() * 2);
}
BENCHMARK_TEMPLATE(box_move, 16).name("alloc/box/move/16").unit(TimeUnit::Nanosecond);
BENCHMARK_TEMPLATE(box_move, 256).name("alloc/box/move/256").unit(TimeUnit::Nanosecond);
BENCHMARK_TEMPLATE(box_move, 4096).name("alloc/box/move/4096").unit(TimeUnit::Nanosecond);
BENCHMARK_TEMPLATE(box_move, 65536).name("alloc/box/move/65536").unit(TimeUnit::Nanosecond);

// The system allocator without a box around it: a block of N bytes and back.
static void system_allocate(State& state)
{
    const auto layout = mem::Layout{.size = usize(state.range(0)), .align = 16};
    auto a = alloc::Global{};
    for (auto _ : state)
    {
        auto* ptr = a.allocate(layout);
        bench::do_not_optimize(ptr);
        a.deallocate(ptr, layout);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(system_allocate)
    .name("alloc/system/allocate")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// The same for a block that grows to twice its size on the way, as the buffer of a vector does.
static void system_grow(State& state)
{
    const auto small = mem::Layout{.size = usize(state.range(0)), .align = 16};
    const auto large = mem::Layout{.size = usize(state.range(0)) * 2, .align = 16};
    auto a = alloc::Global{};
    for (auto _ : state)
    {
        auto* ptr = a.allocate(small);
        bench::do_not_optimize(ptr);
        ptr = a.grow(ptr, small, large);
        bench::do_not_optimize(ptr);
        a.deallocate(ptr, large);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(system_grow).name("alloc/system/grow").arg(16).arg(256).arg(4096).arg(65536).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
