// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/io/mod.hpp"

namespace ib::sys::posix
{

using RawFd = i32;
static constexpr RawFd INVALID_FD = -1;

struct File
{
    RawFd m_fd = INVALID_FD;

public:
    void close();

    auto read(Slice<u8> buf) -> io::Result<usize>;
    auto write(Slice<const u8> buf) -> io::Result<usize>;
    auto flush() -> io::Result<>;
    auto seek(io::SeekFrom pos) -> io::Result<u64>;
};

struct StdIo
{
    File m_file;

public:
    static auto Input() -> StdIo;
    static auto Output() -> StdIo;
    static auto Error() -> StdIo;

public:
    auto is_console() -> bool;

    auto read(Slice<u8> buf) -> io::Result<usize>;
    auto write(Slice<const u8> buf) -> io::Result<usize>;
    auto flush() -> io::Result<>;
};

auto os_error() -> i32;
auto io_error(i32 code) -> io::Error;

}  // namespace ib::sys::posix
