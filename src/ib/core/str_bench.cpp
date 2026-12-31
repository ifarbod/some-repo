// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"

// `Str`. The sizes are the ones of the plan for `core`: texts of 8, 64, 1024 and 65536 bytes.

namespace ib::bench::suites
{

// a text of `n` bytes: the alphabet over and over
static auto alphabet(usize n) -> String
{
    auto text = String::with_capacity(n);
    for (auto i = usize{0}; i < n; ++i)
    {
        text.push(char32_t('a' + (i % 26)));
    }
    return text;
}

// Compares two texts that are the same, in two places: every byte has to be looked at.
static void str_eq(State& state)
{
    const auto a = alphabet(usize(state.range(0)));
    const auto b = a.clone();
    bench::do_not_optimize(a);
    bench::do_not_optimize(b);
    for (auto _ : state)
    {
        auto same = a.as_str() == b.as_str();
        bench::do_not_optimize(same);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(str_eq).name("core/str/eq").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Orders two texts that are the same.
static void str_cmp(State& state)
{
    const auto a = alphabet(usize(state.range(0)));
    const auto b = a.clone();
    bench::do_not_optimize(a);
    bench::do_not_optimize(b);
    for (auto _ : state)
    {
        auto order = a.as_str().cmp(b.as_str());
        bench::do_not_optimize(order);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(str_cmp).name("core/str/cmp").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Takes a text of fields apart, comma by comma. A field is seven characters long.
static void str_split(State& state)
{
    const auto n = usize(state.range(0));
    auto text = String::with_capacity(n);
    while (text.len() < n)
    {
        text.push_str("abcdefg,");
    }
    bench::do_not_optimize(text);

    for (auto _ : state)
    {
        auto fields = usize{0};
        auto rest = text.as_str();
        while (const auto parts = rest.split_once(','))
        {
            const auto& field_tail = *parts;
            const auto& field = field_tail.get<0>();
            const auto& tail = field_tail.get<1>();
            fields += field.len();
            rest = tail;
        }
        bench::do_not_optimize(fields);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(str_split).name("core/str/split").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Goes over the characters of a text, which decodes them.
static void str_chars(State& state)
{
    const auto text = alphabet(usize(state.range(0)));
    bench::do_not_optimize(text);
    for (auto _ : state)
    {
        auto sum = u32{0};
        auto chars = text.as_str().chars();
        while (const auto c = chars.next())
        {
            sum += u32(*c);
        }
        bench::do_not_optimize(sum);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(str_chars).name("core/str/chars").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Reads N numbers out of their texts.
static void str_parse(State& state)
{
    const auto n = usize(state.range(0));

    // the numbers, each in a field of twelve bytes
    static constexpr usize WIDTH = 12;
    auto text = String::with_capacity(n * WIDTH);
    for (auto i = usize{0}; i < n; ++i)
    {
        const auto start = text.len();
        fmt::write(text, "{}", (u64(i) + 1) * 2654435761ULL % 1000000000ULL);
        while (text.len() < start + WIDTH)
        {
            text.push(' ');
        }
    }
    bench::do_not_optimize(text);

    for (auto _ : state)
    {
        auto sum = u64{0};
        for (auto i = usize{0}; i < n; ++i)
        {
            const auto field = text.as_str()[{i * WIDTH, (i + 1) * WIDTH}].trim_end();
            sum += field.parse<u64>().unwrap_or(0);
        }
        bench::do_not_optimize(sum);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(str_parse).name("core/str/parse").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
