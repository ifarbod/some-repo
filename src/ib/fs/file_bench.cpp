// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"
#include "ib/env.hpp"
#include "ib/fs.hpp"
#include "ib/thread.hpp"
#include "ib/time.hpp"

// Files in the temporary directory of the system: written, read, and asked about. The argument is the size of
// the file in bytes.
//
// These go through the file system of the machine, its cache and whatever watches its files, and their times
// move with all of that: they say what order of magnitude a call is, not what a change to the library did.

namespace ib::bench::suites
{

// A file in the temporary directory that is removed again when this goes away. Its name has the thread and the
// time in it, so that two runs at once, or two threads of one, do not share a file.
class ScratchFile
{
    fs::PathBuf m_path;

public:
    explicit ScratchFile(Str tag)
    {
        const auto now = time::SystemTime::now();
        const auto name =
            string::format("ib-bench-{}-{}-{}-{}.tmp", tag, thread::current_id(), now.as_secs(), now.subsec_nanos());
        m_path = env::temp_dir().as_path().join(name.as_str());
    }

    ~ScratchFile() { static_cast<void>(fs::remove_file(m_path.as_path())); }

    ScratchFile(const ScratchFile&) = IB_DECL_DELETE("the file is removed once");
    ScratchFile& operator=(const ScratchFile&) = IB_DECL_DELETE("the file is removed once");

public:
    auto path() const -> fs::Path { return m_path.as_path(); }
};

static auto file_bytes(usize n) -> Vec<u8>
{
    auto bytes = Vec<u8>::with_capacity(n);
    for (auto i = usize{0}; i < n; ++i)
    {
        bytes.push(u8(i * 131));
    }
    return bytes;
}

// Writes a file of N bytes in one call: created or cut to nothing, written, closed.
static void file_write(State& state)
{
    const auto scratch = ScratchFile{"write"};
    const auto bytes = file_bytes(usize(state.range(0)));
    if (fs::write(scratch.path(), bytes.as_slice()).is_err())
    {
        state.skip_with_error("the temporary directory cannot be written to");
        return;
    }

    for (auto _ : state)
    {
        auto res = fs::write(scratch.path(), bytes.as_slice());
        bench::do_not_optimize(res);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(file_write).name("fs/file/write").arg(4096).arg(65536).arg(1048576).unit(TimeUnit::Microsecond);

// Reads a file of N bytes in one call: opened, read to its end into a vector, closed.
static void file_read(State& state)
{
    const auto scratch = ScratchFile{"read"};
    const auto bytes = file_bytes(usize(state.range(0)));
    if (fs::write(scratch.path(), bytes.as_slice()).is_err())
    {
        state.skip_with_error("the temporary directory cannot be written to");
        return;
    }

    for (auto _ : state)
    {
        auto read = fs::read(scratch.path());
        bench::do_not_optimize(read);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(file_read).name("fs/file/read").arg(4096).arg(65536).arg(1048576).unit(TimeUnit::Microsecond);

// Reads a file of N bytes in pieces of 4 KB through a file that stays open, from the start every time.
static void file_read_chunks(State& state)
{
    const auto scratch = ScratchFile{"chunks"};
    const auto bytes = file_bytes(usize(state.range(0)));
    if (fs::write(scratch.path(), bytes.as_slice()).is_err())
    {
        state.skip_with_error("the temporary directory cannot be written to");
        return;
    }
    auto opened = fs::File::open(scratch.path());
    if (opened.is_err())
    {
        state.skip_with_error("the file cannot be opened");
        return;
    }
    auto file = mem::move(opened).unwrap();

    u8 chunk[4096];
    for (auto _ : state)
    {
        static_cast<void>(file.seek(io::SeekFrom::Start(0)));
        auto total = usize{0};
        while (true)
        {
            const auto got = file.read(Slice<u8>{chunk});
            if (got.is_err() || *got.as_ok() == 0)
            {
                break;
            }
            total += *got.as_ok();
        }
        bench::do_not_optimize(total);
    }
    state.set_bytes_processed(state.iterations() * state.range(0));
}
BENCHMARK(file_read_chunks).name("fs/file/read_chunks").arg(4096).arg(65536).arg(1048576).unit(TimeUnit::Microsecond);

// Asks the file system about a file that is there, and about one that is not.
static void file_metadata(State& state)
{
    const auto scratch = ScratchFile{"metadata"};
    const auto bytes = file_bytes(64);
    if (fs::write(scratch.path(), bytes.as_slice()).is_err())
    {
        state.skip_with_error("the temporary directory cannot be written to");
        return;
    }
    const auto missing = ScratchFile{"missing"};

    for (auto _ : state)
    {
        auto there = fs::metadata(scratch.path());
        bench::do_not_optimize(there);

        auto not_there = missing.path().exists();
        bench::do_not_optimize(not_there);
    }
    state.set_items_processed(state.iterations() * 2);
}
BENCHMARK(file_metadata).name("fs/file/metadata").unit(TimeUnit::Microsecond);

// Makes a file and removes it again.
static void file_create_remove(State& state)
{
    const auto scratch = ScratchFile{"create"};
    for (auto _ : state)
    {
        {
            auto file = fs::File::create(scratch.path());
            bench::do_not_optimize(file);
        }
        auto res = fs::remove_file(scratch.path());
        bench::do_not_optimize(res);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(file_create_remove).name("fs/file/create_remove").unit(TimeUnit::Microsecond);

}  // namespace ib::bench::suites
