// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"
#include "ib/ffi/os_str.hpp"

namespace ib::fs
{
struct Metadata;
struct OpenOptions;
}  // namespace ib::fs

namespace ib::sys::windows
{

using RawFd = void*;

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
    wchar_t path[260] = {};
    u32 attr = 0;
    u64 size = 0;

    static auto from(auto s) -> DirEntry;
};

struct ReadDir
{
    void* IB_NULLABLE m_handle = nullptr;
    DirEntry m_first_entry = {{}, 0, 0};

public:
    static auto open(const wchar_t* IB_NONNULL path) -> io::Result<ReadDir>;

public:
    auto close() -> io::Result<>;
    auto next() -> Option<DirEntry>;
};

auto open(const wchar_t* IB_NONNULL path, fs::OpenOptions opts) -> io::Result<RawFd>;

auto fstat(void* IB_NONNULL handle) -> io::Result<fs::Metadata>;
auto lstat(const wchar_t* IB_NONNULL path) -> io::Result<fs::Metadata>;

auto unlink(const wchar_t* IB_NONNULL path) -> io::Result<>;
auto rename(const wchar_t* IB_NONNULL old_path, const wchar_t* IB_NONNULL new_path) -> io::Result<>;
auto mkdir(const wchar_t* IB_NONNULL path) -> io::Result<>;
auto rmdir(const wchar_t* IB_NONNULL path) -> io::Result<>;

}  // namespace ib::sys::windows
