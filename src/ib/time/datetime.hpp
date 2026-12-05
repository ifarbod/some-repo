// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/time/systime.hpp"

namespace ib::time
{

struct DateTime
{
    u16 year = 0;
    u16 month = 0;
    u16 day = 0;
    u16 hour = 0;
    u16 minute = 0;
    u16 second = 0;
    u32 micros = 0;

public:
    static auto from_utc(SystemTime utc_time) -> DateTime;
    static auto from_local(SystemTime local_time) -> DateTime;

    void fmt(fmt::Formatter& f) const;
};

}  // namespace ib::time
