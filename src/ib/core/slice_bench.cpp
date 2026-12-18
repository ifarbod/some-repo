// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"

// `Slice`. The sizes are the ones of the plan for `core`: 8, 64, 1024 and 65536 elements of eight bytes.

namespace ib::bench::suites
{

static auto counting(usize n) -> Vec<i64>
{
    auto v = Vec<i64>::with_capacity(n);
    for (auto i = usize{0}; i < n; ++i)
    {
        v.push(i64(i));
    }
    return v;
}

static void processed(State& state)
{
    state.set_items_processed(state.iterations() * state.range(0));
    state.set_bytes_processed(state.iterations() * state.range(0) * i64(sizeof(i64)));
}

// Adds up the elements in a range-for loop.
static void slice_sum(State& state)
{
    const auto v = counting(usize(state.range(0)));
    const auto s = v.as_slice();
    bench::do_not_optimize(v);
    for (auto _ : state)
    {
        auto sum = i64{0};
        for (const auto x : s)
        {
            sum += x;
        }
        bench::do_not_optimize(sum);
    }
    processed(state);
}
BENCHMARK(slice_sum).name("core/slice/sum").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// The same by index, which checks every index against the length.
static void slice_index(State& state)
{
    const auto v = counting(usize(state.range(0)));
    const auto s = v.as_slice();
    bench::do_not_optimize(v);
    for (auto _ : state)
    {
        auto sum = i64{0};
        for (auto i = usize{0}; i < s.len(); ++i)
        {
            sum += s[i];
        }
        bench::do_not_optimize(sum);
    }
    processed(state);
}
BENCHMARK(slice_index).name("core/slice/index").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// The same with the iterator of the slice.
static void slice_iterate(State& state)
{
    const auto v = counting(usize(state.range(0)));
    const auto s = v.as_slice();
    bench::do_not_optimize(v);
    for (auto _ : state)
    {
        auto sum = i64{0};
        auto it = s.iter();
        while (const auto x = it.next())
        {
            sum += *x;
        }
        bench::do_not_optimize(sum);
    }
    processed(state);
}
BENCHMARK(slice_iterate).name("core/slice/iterate").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// The same folded with a function.
static void slice_fold(State& state)
{
    const auto v = counting(usize(state.range(0)));
    const auto s = v.as_slice();
    bench::do_not_optimize(v);
    for (auto _ : state)
    {
        auto sum = s.iter().fold(i64{0}, [](i64 acc, const i64& x) { return acc + x; });
        bench::do_not_optimize(sum);
    }
    processed(state);
}
BENCHMARK(slice_fold).name("core/slice/fold").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Looks for an element that is not there, which looks at all of them.
static void slice_contains(State& state)
{
    const auto v = counting(usize(state.range(0)));
    const auto s = v.as_slice();
    bench::do_not_optimize(v);
    for (auto _ : state)
    {
        auto found = s.contains(i64{-1});
        bench::do_not_optimize(found);
    }
    processed(state);
}
BENCHMARK(slice_contains).name("core/slice/contains").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Sets every element to one value.
static void slice_fill(State& state)
{
    auto v = counting(usize(state.range(0)));
    auto value = i64{0};
    for (auto _ : state)
    {
        value += 1;
        v.as_mut_slice().fill(value);
        bench::do_not_optimize(v);
    }
    processed(state);
}
BENCHMARK(slice_fill).name("core/slice/fill").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Copies one slice over another.
static void slice_copy(State& state)
{
    const auto src = counting(usize(state.range(0)));
    auto dst = counting(usize(state.range(0)));
    bench::do_not_optimize(src);
    for (auto _ : state)
    {
        dst.as_mut_slice().copy_from_slice(src.as_slice());
        bench::do_not_optimize(dst);
    }
    processed(state);
}
BENCHMARK(slice_copy).name("core/slice/copy").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Compares two slices that are the same, in two places.
static void slice_eq(State& state)
{
    const auto a = counting(usize(state.range(0)));
    const auto b = counting(usize(state.range(0)));
    bench::do_not_optimize(a);
    bench::do_not_optimize(b);
    for (auto _ : state)
    {
        auto same = a.as_slice() == b.as_slice();
        bench::do_not_optimize(same);
    }
    processed(state);
}
BENCHMARK(slice_eq).name("core/slice/eq").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
