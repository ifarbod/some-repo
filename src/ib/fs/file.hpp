// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/fs/path.hpp"
#include "ib/io/file.hpp"

namespace ib::fs
{

class File;

struct Metadata
{
    u32 m_attr = {};
    u64 m_size = 0;

public:
    auto file_len() const -> u64;

    auto exists() const -> bool;
    auto is_dir() const -> bool;
    auto is_file() const -> bool;
    auto is_link() const -> bool;
};

struct OpenOptions
{
    bool append = false;
    bool create = false;
    bool create_new = false;
    bool read = false;
    bool write = false;
    bool truncate = false;

public:
    auto open(Path path) const -> io::Result<File>;
};

class IB_GSL_OWNER [[nodiscard("if unused, the file is closed immediately")]] File : public io::File
{
public:
    explicit File(io::File file);
    ~File();

    File(File&&);
    File& operator=(File&&);

    static auto from_raw_fd(io::RawFd fd) -> File;
    static auto open(Path path) -> io::Result<File>;
    static auto create(Path path) -> io::Result<File>;

public:
    auto metadata() -> io::Result<Metadata>;
};

struct DirEntry
{
    PathBuf path = {};
    Metadata meta = {};
};

class IB_GSL_OWNER [[nodiscard("if unused, the directory is closed immediately")]] ReadDir
{
    struct Inn;
    Inn* m_inn;

public:
    explicit ReadDir(Inn& inn IB_LIFETIMEBOUND);
    ~ReadDir();

    ReadDir(ReadDir&&);
    ReadDir& operator=(ReadDir&&);

    static auto open(Path path) -> io::Result<ReadDir>;

public:
    auto next() -> Option<DirEntry>;
};

auto read(Path path) -> io::Result<Vec<u8>>;
auto write(Path path, Slice<const u8> buf) -> io::Result<>;

auto metadata(Path path) -> io::Result<Metadata>;

auto create_dir(Path path) -> io::Result<>;
auto create_dir_all(Path path) -> io::Result<>;
auto remove_dir(Path path) -> io::Result<>;
auto remove_file(Path path) -> io::Result<>;
auto rename(Path old_path, Path new_path) -> io::Result<>;

auto read_dir(Path path) -> io::Result<ReadDir>;

}  // namespace ib::fs
