// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/io/mod.hpp"
#include "ib/macros.hpp"

namespace ib::io
{

#if OS(WINDOWS)
using RawFd = void*;
#else
using RawFd = i32;
#endif

class IB_GSL_OWNER [[nodiscard("if unused, the file is closed immediately")]] File : public io::Read,
                                                                                     public io::Write,
                                                                                     public io::Seek
{
    struct Inn
    {
        RawFd m_fd;
        auto* operator->() IB_LIFETIMEBOUND;
    };
    Inn m_inn;

public:
    explicit File(RawFd fd);
    ~File();
    File(File&&);
    File& operator=(File&&);

    static auto from_raw_fd(RawFd fd) -> File;

public:
    auto as_raw_fd() const -> RawFd;

public:
    auto read(Slice<u8> buf) -> io::Result<usize>;
    auto write(Slice<const u8> buf) -> io::Result<usize>;
    auto flush() -> io::Result<>;
    auto seek(SeekFrom pos) -> io::Result<u64>;
};

}  // namespace ib::io
