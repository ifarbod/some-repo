// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/collections/hash.hpp"

// `HashMap` and `HashSet`, at the sizes of the plan: 16, 256, 4096 and 65536 entries. Keys and values are 64-bit
// integers, so what is measured is the table and not the hashing of something long.

namespace ib::bench::suites
{

// The key at `i`: the integers scattered over all 64 bits, so that neighbours in the order of insertion are
// not neighbours in the table. Multiplying by an odd number loses nothing: every `i` has a key of its own.
static auto key_at(usize i) -> u64
{
    return u64(i) * 0x9E3779B97F4A7C15ULL;
}

// A key that no `i` below 2^32 has.
static auto missing_key_at(usize i) -> u64
{
    return key_at(i) + 1;
}

static auto filled_map(usize n) -> collections::HashMap<u64, u64>
{
    auto map = collections::HashMap<u64, u64>{};
    for (auto i = usize{0}; i < n; ++i)
    {
        map.insert(key_at(i), u64(i));
    }
    return map;
}

// MARK: HashMap

// Fills a map that starts empty. The table grows on the way, so this is the cost of an entry with the rehashing
// spread over all of them, and with the table given back at the end.
static void hash_map_insert(State& state)
{
    const auto n = usize(state.range(0));
    for (auto _ : state)
    {
        auto map = collections::HashMap<u64, u64>{};
        for (auto i = usize{0}; i < n; ++i)
        {
            map.insert(key_at(i), u64(i));
        }
        bench::do_not_optimize(map);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(hash_map_insert)
    .name("collections/hash_map/insert")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// Fills a map that was made with the room: the cost of the entry and of the table, without the rehashing.
static void hash_map_insert_reserved(State& state)
{
    const auto n = usize(state.range(0));
    for (auto _ : state)
    {
        auto map = collections::HashMap<u64, u64>::with_capacity(n);
        for (auto i = usize{0}; i < n; ++i)
        {
            map.insert(key_at(i), u64(i));
        }
        bench::do_not_optimize(map);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(hash_map_insert_reserved)
    .name("collections/hash_map/insert_reserved")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// Looks up every key of a map of N entries.
static void hash_map_find_hit(State& state)
{
    const auto n = usize(state.range(0));
    const auto map = filled_map(n);
    bench::do_not_optimize(map);
    for (auto _ : state)
    {
        auto sum = u64{0};
        for (auto i = usize{0}; i < n; ++i)
        {
            sum += *map.get(key_at(i));
        }
        bench::do_not_optimize(sum);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(hash_map_find_hit)
    .name("collections/hash_map/find_hit")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// Looks up N keys that are not in a map of N entries.
static void hash_map_find_miss(State& state)
{
    const auto n = usize(state.range(0));
    const auto map = filled_map(n);
    bench::do_not_optimize(map);
    for (auto _ : state)
    {
        auto found = usize{0};
        for (auto i = usize{0}; i < n; ++i)
        {
            found += map.contains_key(missing_key_at(i)) ? 1U : 0U;
        }
        bench::do_not_optimize(found);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(hash_map_find_miss)
    .name("collections/hash_map/find_miss")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// Removes every key of a map of N entries.
//
// The map has to be filled again before the next iteration, and that is done with the timer paused. A pause
// leaves about a tenth of a microsecond in the measurement, which is as long as a few removes take. So an
// iteration empties as many maps as it takes to remove 4096 keys or more, and pauses once for all of them.
static void hash_map_erase(State& state)
{
    const auto n = usize(state.range(0));
    const auto map_count = n >= 4096 ? usize{1} : 4096 / n;

    auto maps = Vec<collections::HashMap<u64, u64>>::with_capacity(map_count);
    for (auto m = usize{0}; m < map_count; ++m)
    {
        maps.push(filled_map(n));
    }

    for (auto _ : state)
    {
        auto removed = u64{0};
        for (auto& map : maps.as_mut_slice())
        {
            for (auto i = usize{0}; i < n; ++i)
            {
                removed += map.remove(key_at(i)).is_some() ? 1U : 0U;
            }
        }
        bench::do_not_optimize(removed);

        state.pause_timing();
        for (auto& map : maps.as_mut_slice())
        {
            for (auto i = usize{0}; i < n; ++i)
            {
                map.insert(key_at(i), u64(i));
            }
        }
        state.resume_timing();
    }
    state.set_items_processed(state.iterations() * i64(map_count * n));
}
BENCHMARK(hash_map_erase)
    .name("collections/hash_map/erase")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// Removes a key from a map of N entries and puts it back, for every key: the map as something that changes all
// the time and stays as large as it is.
static void hash_map_remove_insert(State& state)
{
    const auto n = usize(state.range(0));
    auto map = filled_map(n);
    for (auto _ : state)
    {
        for (auto i = usize{0}; i < n; ++i)
        {
            auto val = map.remove(key_at(i));
            map.insert(key_at(i), *val);
        }
        bench::do_not_optimize(map);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(hash_map_remove_insert)
    .name("collections/hash_map/remove_insert")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// Goes over a map of N entries and adds up the values.
static void hash_map_iterate(State& state)
{
    const auto map = filled_map(usize(state.range(0)));
    bench::do_not_optimize(map);
    for (auto _ : state)
    {
        auto sum = u64{0};
        auto it = map.iter();
        while (const auto entry = it.next())
        {
            const auto& [key, val] = *entry;
            sum += val;
        }
        bench::do_not_optimize(sum);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(hash_map_iterate)
    .name("collections/hash_map/iterate")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// MARK: HashSet

// Fills a set that starts empty.
static void hash_set_insert(State& state)
{
    const auto n = usize(state.range(0));
    for (auto _ : state)
    {
        auto set = collections::HashSet<u64>{};
        for (auto i = usize{0}; i < n; ++i)
        {
            set.insert(key_at(i));
        }
        bench::do_not_optimize(set);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(hash_set_insert)
    .name("collections/hash_set/insert")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// Asks a set of N keys for every one of them, and for as many that it does not have.
static void hash_set_find(State& state)
{
    const auto n = usize(state.range(0));
    auto set = collections::HashSet<u64>{};
    for (auto i = usize{0}; i < n; ++i)
    {
        set.insert(key_at(i));
    }
    bench::do_not_optimize(set);

    for (auto _ : state)
    {
        auto found = usize{0};
        for (auto i = usize{0}; i < n; ++i)
        {
            found += set.contains(key_at(i)) ? 1U : 0U;
            found += set.contains(missing_key_at(i)) ? 1U : 0U;
        }
        bench::do_not_optimize(found);
    }
    state.set_items_processed(state.iterations() * state.range(0) * 2);
}
BENCHMARK(hash_set_find)
    .name("collections/hash_set/find")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
