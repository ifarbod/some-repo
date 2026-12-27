// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include <dirent.h>

#include "ib/core.hpp"
#include "ib/ffi/os_str.hpp"

namespace ib::fs
{
struct Metadata;
struct OpenOptions;
}  // namespace ib::fs

namespace ib::sys::posix
{

using RawFd = i32;

struct FileAttr
{
    u32 m_attr;

public:
    auto exists() const -> bool;
    auto is_dir() const -> bool;
    auto is_file() const -> bool;
    auto is_link() const -> bool;
};

struct DirEntry
{
    char path[1024] = {};
    u32 attr = 0;
    u64 size = 0;
};

struct ReadDir
{
    DIR* IB_NULLABLE m_dir = nullptr;

public:
    static auto open(const char* IB_NONNULL path) -> io::Result<ReadDir>;

public:
    auto close() -> io::Result<>;
    auto next() -> Option<DirEntry>;
};

auto open(const char* IB_NONNULL path, fs::OpenOptions opts) -> io::Result<RawFd>;

auto fstat(i32 fd) -> io::Result<fs::Metadata>;
auto lstat(const char* IB_NONNULL path) -> io::Result<fs::Metadata>;

auto unlink(const char* IB_NONNULL path) -> io::Result<>;
auto rename(const char* IB_NONNULL old_path, const char* IB_NONNULL new_path) -> io::Result<>;
auto mkdir(const char* IB_NONNULL path) -> io::Result<>;
auto rmdir(const char* IB_NONNULL path) -> io::Result<>;

}  // namespace ib::sys::posix
