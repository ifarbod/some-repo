// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/time.hpp"

// The clocks of the library and the calendar on top of them.

namespace ib::bench::suites
{

// Reads the clock that only goes forward.
static void instant_now(State& state)
{
    for (auto _ : state)
    {
        auto now = time::Instant::now();
        bench::do_not_optimize(now);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(instant_now).name("time/instant/now").unit(TimeUnit::Nanosecond);

// Asks an instant how long ago it was, which reads the clock and subtracts.
static void instant_elapsed(State& state)
{
    const auto start = time::Instant::now();
    for (auto _ : state)
    {
        auto elapsed = start.elapsed();
        bench::do_not_optimize(elapsed);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(instant_elapsed).name("time/instant/elapsed").unit(TimeUnit::Nanosecond);

// Reads the clock of the calendar.
static void systime_now(State& state)
{
    for (auto _ : state)
    {
        auto now = time::SystemTime::now();
        bench::do_not_optimize(now);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(systime_now).name("time/systime/now").unit(TimeUnit::Nanosecond);

// Turns a time into a date and a time of day, in UTC. The times are a second apart, so no two are the same.
static void datetime_from_utc(State& state)
{
    auto time = time::SystemTime::now();
    for (auto _ : state)
    {
        time = time + time::Duration::from_secs(1);
        auto date = time::DateTime::from_utc(time);
        bench::do_not_optimize(date);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(datetime_from_utc).name("time/datetime/from_utc").unit(TimeUnit::Nanosecond);

// The same in the time zone of the machine, which has to be looked up.
static void datetime_from_local(State& state)
{
    auto time = time::SystemTime::now();
    for (auto _ : state)
    {
        time = time + time::Duration::from_secs(1);
        auto date = time::DateTime::from_local(time);
        bench::do_not_optimize(date);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(datetime_from_local).name("time/datetime/from_local").unit(TimeUnit::Nanosecond);

// Writes a date and a time of day out as text.
static void datetime_format(State& state)
{
    const auto date = time::DateTime::from_utc(time::SystemTime::now());
    bench::do_not_optimize(date);

    char raw[64];
    auto buf = fmt::Buf{raw};
    for (auto _ : state)
    {
        buf.truncate(0);
        fmt::write(buf, "{}", date);
        bench::do_not_optimize(buf);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(datetime_format).name("time/datetime/format").unit(TimeUnit::Nanosecond);

// Writes a duration out as text.
static void duration_format(State& state)
{
    auto nanos = u64{0};
    char raw[64];
    auto buf = fmt::Buf{raw};
    for (auto _ : state)
    {
        nanos += 1234567;
        buf.truncate(0);
        fmt::write(buf, "{}", time::Duration::from_nanos(nanos));
        bench::do_not_optimize(buf);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(duration_format).name("time/duration/format").unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
