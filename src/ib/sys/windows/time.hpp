// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::sys::windows
{

struct Instant
{
    u64 sec;
    u64 nsec;

public:
    static auto now() -> Instant;
};

struct SystemTime
{
    u64 micros;

public:
    static auto now() -> SystemTime;
};

struct DateTime
{
    u16 year = 0;
    u16 month = 0;
    u16 day = 0;
    u16 hour = 0;
    u16 minute = 0;
    u16 second = 0;

public:
    static auto from_utc(const SystemTime& sys_time) -> DateTime;
    static auto from_local(const SystemTime& sys_time) -> DateTime;
};

}  // namespace ib::sys::windows
