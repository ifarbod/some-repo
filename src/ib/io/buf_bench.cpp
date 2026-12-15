// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"
#include "ib/fs.hpp"
#include "ib/io.hpp"
#include "ib/io/buf.hpp"

// Buffered reading and writing in small pieces, and formatted output.
//
// The plan asks for formatted output on the standard streams. A benchmark that prints there would print into
// the report of the run it is part of, so the output goes to the null device of the system instead: the same
// calls into the system, and nothing on the screen.

namespace ib::bench::suites
{

// what a benchmark moves in one iteration
static constexpr usize IO_TOTAL = 256 * 1024;

#if OS(WINDOWS)
static constexpr Str NULL_DEVICE = "NUL";
#else
static constexpr Str NULL_DEVICE = "/dev/null";
#endif

static auto io_bytes(usize n) -> Vec<u8>
{
    auto bytes = Vec<u8>::with_capacity(n);
    for (auto i = usize{0}; i < n; ++i)
    {
        bytes.push(u8('a' + (i % 26)));
    }
    return bytes;
}

// MARK: writing

// Writes 256 KB into a vector, in pieces of the size of the argument, through a writer that collects them in a
// buffer of 8 KB first.
static void buf_writer_write(State& state)
{
    const auto chunk_len = usize(state.range(0));
    const auto chunk = io_bytes(chunk_len);
    auto writer = io::BufWriter<Vec<u8>>::with_capacity(8192, Vec<u8>::with_capacity(IO_TOTAL));
    for (auto _ : state)
    {
        writer.inner().clear();
        for (auto written = usize{0}; written < IO_TOTAL; written += chunk_len)
        {
            static_cast<void>(writer.write_all(chunk.as_slice()));
        }
        static_cast<void>(writer.flush());
        bench::do_not_optimize(writer);
    }
    state.set_bytes_processed(state.iterations() * i64(IO_TOTAL));
}
BENCHMARK(buf_writer_write).name("io/buf_writer/write").arg(8).arg(64).arg(512).arg(4096).unit(TimeUnit::Microsecond);

// The same without the buffer in between: every piece goes straight into the vector.
static void vec_write(State& state)
{
    const auto chunk_len = usize(state.range(0));
    const auto chunk = io_bytes(chunk_len);
    auto sink = Vec<u8>::with_capacity(IO_TOTAL);
    for (auto _ : state)
    {
        sink.clear();
        for (auto written = usize{0}; written < IO_TOTAL; written += chunk_len)
        {
            static_cast<void>(sink.write(chunk.as_slice()));
        }
        bench::do_not_optimize(sink);
    }
    state.set_bytes_processed(state.iterations() * i64(IO_TOTAL));
}
BENCHMARK(vec_write).name("io/vec/write").arg(8).arg(64).arg(512).arg(4096).unit(TimeUnit::Microsecond);

// MARK: reading

// Reads 256 KB out of memory, in pieces of the size of the argument, through a reader with a buffer of 8 KB.
static void buf_reader_read(State& state)
{
    const auto chunk_len = usize(state.range(0));
    const auto source = io_bytes(IO_TOTAL);
    auto chunk = Vec<u8>{};
    chunk.resize(chunk_len, 0);
    bench::do_not_optimize(source);

    for (auto _ : state)
    {
        auto reader = io::BufReader<Slice<const u8>>::with_capacity(8192, source.as_slice());
        auto total = usize{0};
        while (true)
        {
            const auto got = reader.read(chunk.as_mut_slice());
            if (got.is_err() || *got.as_ok() == 0)
            {
                break;
            }
            total += *got.as_ok();
        }
        bench::do_not_optimize(total);
    }
    state.set_bytes_processed(state.iterations() * i64(IO_TOTAL));
}
BENCHMARK(buf_reader_read).name("io/buf_reader/read").arg(8).arg(64).arg(512).arg(4096).unit(TimeUnit::Microsecond);

// Reads 256 KB of text line by line. The argument is the length of a line.
static void buf_reader_read_line(State& state)
{
    const auto line_len = usize(state.range(0));
    auto text = Vec<u8>::with_capacity(IO_TOTAL);
    while (text.len() < IO_TOTAL)
    {
        for (auto i = usize{0}; i + 1 < line_len; ++i)
        {
            text.push(u8('a' + (i % 26)));
        }
        text.push(u8('\n'));
    }
    bench::do_not_optimize(text);

    auto line = String{};
    for (auto _ : state)
    {
        auto reader = io::BufReader<Slice<const u8>>::with_capacity(8192, text.as_slice());
        auto lines = usize{0};
        while (true)
        {
            line.clear();
            const auto got = reader.read_line(line);
            if (got.is_err() || *got.as_ok() == 0)
            {
                break;
            }
            lines += 1;
        }
        bench::do_not_optimize(lines);
    }
    state.set_bytes_processed(state.iterations() * i64(text.len()));
}
BENCHMARK(buf_reader_read_line)
    .name("io/buf_reader/read_line")
    .arg(16)
    .arg(64)
    .arg(256)
    .arg(1024)
    .unit(TimeUnit::Microsecond);

// MARK: output

// Writes a line of 64 bytes to the null device, which is a call into the system every time: what a line on an
// unbuffered stream costs.
static void null_write_line(State& state)
{
    auto file = fs::File::create(NULL_DEVICE);
    if (file.is_err())
    {
        state.skip_with_error("the null device cannot be opened");
        return;
    }
    auto out = mem::move(file).unwrap();

    const auto line = io_bytes(64);
    for (auto _ : state)
    {
        auto res = out.write_all(line.as_slice());
        bench::do_not_optimize(res);
    }
    state.set_bytes_processed(state.iterations() * 64);
}
BENCHMARK(null_write_line).name("io/null/write_line").unit(TimeUnit::Nanosecond);

// Formats lines and writes them to the null device through a buffer of 8 KB, which goes to the system once
// every hundred lines or so. The argument is the number of lines. A line is formatted into a buffer of its own
// first: a writer of `io` is not something `fmt` can write into directly.
static void null_print_lines(State& state)
{
    auto file = fs::File::create(NULL_DEVICE);
    if (file.is_err())
    {
        state.skip_with_error("the null device cannot be opened");
        return;
    }
    auto out = io::BufWriter<fs::File>::with_capacity(8192, mem::move(file).unwrap());

    const auto n = usize(state.range(0));
    char raw[128];
    auto line = fmt::Buf{raw};
    for (auto _ : state)
    {
        for (auto i = usize{0}; i < n; ++i)
        {
            line.truncate(0);
            fmt::write(line, "{}: the {} of {} lines, at {} percent\n", Str{"report"}, i, n, f64(i) * 100.0 / f64(n));
            static_cast<void>(out.write_str(line.as_str()));
        }
        static_cast<void>(out.flush());
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(null_print_lines).name("io/null/print_lines").arg(1).arg(16).arg(256).arg(4096).unit(TimeUnit::Microsecond);

}  // namespace ib::bench::suites
