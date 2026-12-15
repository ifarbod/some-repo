// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"

// `fmt`, into a buffer that is there already: formatting without a string to allocate. The sizes are the ones
// of the plan for `core`: 8, 64, 1024 and 65536 values, or bytes of text.

namespace ib::bench::suites
{

// The integer at `i`: the bits of a counter scattered over a word, and shifted so that the numbers come out at
// every length from one digit to nineteen. Every other one is negative.
static auto int_at(usize i) -> i64
{
    const auto bits = (u64(i) + 1) * 0x9E3779B97F4A7C15ULL;
    const auto magnitude = i64((bits >> 1U) >> (i % 61));
    return (i % 2) == 0 ? magnitude : -magnitude;
}

// Formats N integers, one after the other.
static void fmt_int(State& state)
{
    const auto n = usize(state.range(0));
    char raw[32];
    auto buf = fmt::Buf{raw};
    for (auto _ : state)
    {
        for (auto i = usize{0}; i < n; ++i)
        {
            buf.truncate(0);
            fmt::write(buf, "{}", int_at(i));
            bench::do_not_optimize(buf);
        }
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(fmt_int).name("core/fmt/int").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Formats N integers as hexadecimal numbers.
static void fmt_hex(State& state)
{
    const auto n = usize(state.range(0));
    char raw[32];
    auto buf = fmt::Buf{raw};
    for (auto _ : state)
    {
        for (auto i = usize{0}; i < n; ++i)
        {
            buf.truncate(0);
            fmt::write(buf, "{:x}", u64(int_at(i)));
            bench::do_not_optimize(buf);
        }
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(fmt_hex).name("core/fmt/hex").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Formats N floating-point numbers of all magnitudes.
static void fmt_float(State& state)
{
    const auto n = usize(state.range(0));
    char raw[64];
    auto buf = fmt::Buf{raw};
    for (auto _ : state)
    {
        for (auto i = usize{0}; i < n; ++i)
        {
            buf.truncate(0);
            fmt::write(buf, "{}", f64(int_at(i)) / 1024.0);
            bench::do_not_optimize(buf);
        }
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(fmt_float).name("core/fmt/float").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Formats a text of N bytes, which is a copy with the machinery of a format around it.
static void fmt_str(State& state)
{
    const auto n = usize(state.range(0));
    auto text = String::with_capacity(n);
    for (auto i = usize{0}; i < n; ++i)
    {
        text.push('x');
    }
    auto raw = Vec<char>{};
    raw.resize(n, '\0');
    auto buf = fmt::Buf{raw.as_mut_slice()};

    bench::do_not_optimize(text);
    for (auto _ : state)
    {
        buf.truncate(0);
        fmt::write(buf, "{}", text);
        bench::do_not_optimize(buf);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(fmt_str).name("core/fmt/str").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

// Formats N lines of a log: a text, two integers and a floating-point number each.
static void fmt_line(State& state)
{
    const auto n = usize(state.range(0));
    char raw[128];
    auto buf = fmt::Buf{raw};
    for (auto _ : state)
    {
        for (auto i = usize{0}; i < n; ++i)
        {
            buf.truncate(0);
            fmt::write(buf, "[{}] {}: {} items in {} ms", i, Str{"worker"}, int_at(i) % 1000, f64(i % 97) * 0.25);
            bench::do_not_optimize(buf);
        }
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(fmt_line).name("core/fmt/line").arg(8).arg(64).arg(1024).arg(65536).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
