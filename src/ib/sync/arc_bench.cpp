// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/sync/arc.hpp"

// `Arc`, on one thread and on four that share the same object.

namespace ib::bench::suites
{

// the object all threads of a run hold on to
static auto shared_object() -> const sync::Arc<u64>&
{
    static const auto object = sync::Arc<u64>::new_(u64{42});
    return object;
}

// Takes another reference to the object and gives it back: the count goes up by one and down by one. On four
// threads they all count in the same word.
static void arc_clone_drop(State& state)
{
    const auto& object = shared_object();
    for (auto _ : state)
    {
        auto copy = object.clone();
        bench::do_not_optimize(copy);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(arc_clone_drop).name("sync/arc/clone_drop").threads(1).threads(4).unit(TimeUnit::Nanosecond);

// Makes an object with a count of its own and drops it: an allocation and back.
static void arc_new_drop(State& state)
{
    auto value = u64{0};
    for (auto _ : state)
    {
        value += 1;
        auto object = sync::Arc<u64>::new_(value);
        bench::do_not_optimize(object);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(arc_new_drop).name("sync/arc/new_drop").threads(1).threads(4).unit(TimeUnit::Nanosecond);

// Reads the object through its reference, which costs nothing that a pointer would not cost.
static void arc_deref(State& state)
{
    const auto& object = shared_object();
    bench::do_not_optimize(object);
    for (auto _ : state)
    {
        auto value = *object;
        bench::do_not_optimize(value);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(arc_deref).name("sync/arc/deref").threads(1).threads(4).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
