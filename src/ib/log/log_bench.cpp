// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/fs.hpp"
#include "ib/log.hpp"
#include "ib/log/backend.hpp"

// The logger: a record that is filtered out by its level, which has to be next to free, and a record that is
// let through, to a backend that only counts it and to one that writes it out.
//
// Every benchmark has a logger of its own. The one of the process writes to the console, where it would write
// into the report of the run.

namespace ib::bench::suites
{

#if OS(WINDOWS)
static constexpr Str LOG_NULL_DEVICE = "NUL";
#else
static constexpr Str LOG_NULL_DEVICE = "/dev/null";
#endif

// a backend that takes a record and forgets it: what is left is the logger
struct CountingBackend
{
    u64 records = 0;
    u64 bytes = 0;

public:
    void push(const log::Record& record)
    {
        records += 1;
        bytes += record.m_message.len();
    }

    void flush() {}
};

// A record below the level of the logger, with arguments that would have to be formatted: none of that happens.
static void log_filtered_out(State& state)
{
    auto backend = CountingBackend{};
    auto logger = log::Logger{backend};
    logger.set_level(log::Level::Info);

    auto request = u64{0};
    for (auto _ : state)
    {
        request += 1;
        logger.write_fmt(log::Level::Debug, {"request {} from {} took {} ms", request, Str{"client"}, 1.5});
    }
    bench::do_not_optimize(backend);
    state.set_items_processed(state.iterations());
    state.set_counter("records", f64(backend.records));
}
BENCHMARK(log_filtered_out).name("log/filtered_out").unit(TimeUnit::Nanosecond);

// A record that is let through, with a message that is there already: the time is read and the backend is
// called.
static void log_emit_str(State& state)
{
    auto backend = CountingBackend{};
    auto logger = log::Logger{backend};
    logger.set_level(log::Level::Info);

    for (auto _ : state)
    {
        logger.write_str(log::Level::Info, "the cache was rebuilt");
    }
    bench::do_not_optimize(backend);
    state.set_items_processed(state.iterations());
}
BENCHMARK(log_emit_str).name("log/emit/str").unit(TimeUnit::Nanosecond);

// The same with a message that is formatted from three arguments.
static void log_emit_fmt(State& state)
{
    auto backend = CountingBackend{};
    auto logger = log::Logger{backend};
    logger.set_level(log::Level::Info);

    auto request = u64{0};
    for (auto _ : state)
    {
        request += 1;
        logger.write_fmt(log::Level::Info, {"request {} from {} took {} ms", request, Str{"client"}, 1.5});
    }
    bench::do_not_optimize(backend);
    state.set_items_processed(state.iterations());
}
BENCHMARK(log_emit_fmt).name("log/emit/fmt").unit(TimeUnit::Nanosecond);

// The same to the backend that writes a line to a file: the time and the level in front, and a call into the
// system per record. The file is the null device.
static void log_emit_file(State& state)
{
    auto file = fs::File::create(LOG_NULL_DEVICE);
    if (file.is_err())
    {
        state.skip_with_error("the null device cannot be opened");
        return;
    }
    auto backend = log::FileBackend{mem::move(file).unwrap()};
    auto logger = log::Logger{backend};
    logger.set_level(log::Level::Info);

    auto request = u64{0};
    for (auto _ : state)
    {
        request += 1;
        logger.write_fmt(log::Level::Info, {"request {} from {} took {} ms", request, Str{"client"}, 1.5});
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(log_emit_file).name("log/emit/file").unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
