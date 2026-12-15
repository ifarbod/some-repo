// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"

// The default hasher, which is what the hash tables hash their keys with. The sizes are the ones of the plan
// for `core`: 8, 64, 1024 and 65536 bytes, or values.

namespace ib::bench::suites
{

// Hashes a text of N bytes.
static void hash_str(State& state)
{
    const auto n = usize(state.range(0));
    auto text = String::with_capacity(n);
    for (auto i = usize{0}; i < n; ++i)
    {
        text.push(char32_t('a' + (i % 26)));
    }
    bench::do_not_optimize(text);

    for (auto _ : state)
    {
        auto hasher = DefaultHasher{};
        hasher.write_any(text);
        auto hash = hasher.finish();
        bench::do_not_optimize(hash);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(hash_str).name("core/hash/str").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Hashes N bytes that are not a text: what a hasher is given by a type that writes its bytes.
static void hash_bytes(State& state)
{
    const auto n = usize(state.range(0));
    auto bytes = Vec<u8>::with_capacity(n);
    for (auto i = usize{0}; i < n; ++i)
    {
        bytes.push(u8(i * 31));
    }
    bench::do_not_optimize(bytes);

    for (auto _ : state)
    {
        auto hasher = DefaultHasher{};
        hasher.write(bytes.as_slice());
        auto hash = hasher.finish();
        bench::do_not_optimize(hash);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(hash_bytes).name("core/hash/bytes").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Hashes N integers, each with a hasher of its own: the keys of a table of integers.
static void hash_u64(State& state)
{
    const auto n = usize(state.range(0));
    for (auto _ : state)
    {
        auto all = u64{0};
        for (auto i = usize{0}; i < n; ++i)
        {
            auto hasher = DefaultHasher{};
            hasher.write_any(u64(i) * 0x9E3779B97F4A7C15ULL);
            all ^= hasher.finish();
        }
        bench::do_not_optimize(all);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(hash_u64).name("core/hash/u64").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// The same for integers of four bytes.
static void hash_u32(State& state)
{
    const auto n = usize(state.range(0));
    for (auto _ : state)
    {
        auto all = u64{0};
        for (auto i = usize{0}; i < n; ++i)
        {
            auto hasher = DefaultHasher{};
            hasher.write_any(u32(i) * 0x9E3779B9U);
            all ^= hasher.finish();
        }
        bench::do_not_optimize(all);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(hash_u32).name("core/hash/u32").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
