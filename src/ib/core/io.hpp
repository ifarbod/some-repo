// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/mod.hpp"

namespace ib::io
{

enum class Error
{
    Success,
    NotFound,
    PermissionDenied,
    ConnectionRefused,
    ConnectionReset,
    ConnectionAborted,
    NotConnected,
    AddrInUse,
    AddrNotAvailable,
    NetworkUnreachable,
    HostUnreachable,
    NetworkDown,
    BrokenPipe,
    AlreadyExists,
    WouldBlock,
    InvalidInput,
    InvalidData,
    InvalidOperation,
    Interrupted,
    Unsupported,
    UnexpectedEof,
    WriteZero,
    TimedOut,
    IsADirectory,
    NotADirectory,
    DirectoryNotEmpty,
    NotSeekable,
    FileTooLarge,
    ResourceBusy,
    Deadlock,
    StorageFull,
    OutOfMemory,
    InProgress,
    Other,
};

auto to_str(Error) -> str::Str;
auto last_os_error() -> Error;

template <typename T = Unit>
using Result = result::Result<T, Error>;

}  // namespace ib::io
