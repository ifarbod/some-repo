// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"

// `String`, at the sizes of the plan: 16, 256, 4096 and 65536 bytes.

namespace ib::bench::suites
{

// a string of `n` bytes that has `tail` at its end and nothing of it before
static auto haystack(usize n, Str tail) -> String
{
    auto s = String::with_capacity(n);
    while (s.len() + tail.len() < n)
    {
        s.push('x');
    }
    s.push_str(tail);
    return s;
}

// MARK: append

// Appends a character at a time to a string that starts empty, until it is N bytes long. The buffer grows on
// the way.
static void string_push(State& state)
{
    const auto n = usize(state.range(0));
    for (auto _ : state)
    {
        auto s = String{};
        for (auto i = usize{0}; i < n; ++i)
        {
            s.push('x');
        }
        bench::do_not_optimize(s);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(string_push).name("alloc/string/push").arg(16).arg(256).arg(4096).arg(65536).unit(TimeUnit::Nanosecond);

// The same, 16 bytes at a time.
static void string_push_str(State& state)
{
    static constexpr Str PIECE = "0123456789abcdef";

    const auto n = usize(state.range(0));
    for (auto _ : state)
    {
        auto s = String{};
        for (auto len = usize{0}; len < n; len += PIECE.len())
        {
            s.push_str(PIECE);
        }
        bench::do_not_optimize(s);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(string_push_str)
    .name("alloc/string/push_str")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// Makes a string of a `Str` of N bytes: a buffer and a copy.
static void string_from(State& state)
{
    const auto source = haystack(usize(state.range(0)), "");
    for (auto _ : state)
    {
        auto s = String::from(source.as_str());
        bench::do_not_optimize(s);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(string_from).name("alloc/string/from").arg(16).arg(256).arg(4096).arg(65536).unit(TimeUnit::Nanosecond);

// MARK: find

// Looks for a word that is at the very end of N bytes, and nowhere before.
static void string_find(State& state)
{
    const auto s = haystack(usize(state.range(0)), "needle");
    bench::do_not_optimize(s);
    for (auto _ : state)
    {
        auto pos = s.find(Str{"needle"});
        bench::do_not_optimize(pos);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(string_find).name("alloc/string/find").arg(16).arg(256).arg(4096).arg(65536).unit(TimeUnit::Nanosecond);

// The same for a single character.
static void string_find_char(State& state)
{
    const auto s = haystack(usize(state.range(0)), "!");
    bench::do_not_optimize(s);
    for (auto _ : state)
    {
        auto pos = s.find('!');
        bench::do_not_optimize(pos);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(string_find_char)
    .name("alloc/string/find_char")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

// MARK: format

// Formats a line with a name of N bytes and a number into a string of its own.
static void string_format(State& state)
{
    const auto name = haystack(usize(state.range(0)), "");
    bench::do_not_optimize(name);
    for (auto _ : state)
    {
        auto s = string::format("{} = {}", name, 12345);
        bench::do_not_optimize(s);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(string_format).name("alloc/string/format").arg(16).arg(256).arg(4096).arg(65536).unit(TimeUnit::Nanosecond);

// Appends N formatted numbers to one string, which grows on the way.
static void string_append_format(State& state)
{
    const auto n = i64(state.range(0));
    for (auto _ : state)
    {
        auto s = String{};
        for (auto i = i64{0}; i < n; ++i)
        {
            fmt::write(s, "{} ", i * 7919);
        }
        bench::do_not_optimize(s);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(string_append_format)
    .name("alloc/string/append_format")
    .arg(16)
    .arg(256)
    .arg(4096)
    .arg(65536)
    .unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
