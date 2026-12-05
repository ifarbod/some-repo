// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/time.hpp"

namespace ib::thread
{

struct Thread
{
    u32 id;
};

auto current() -> Thread;
auto current_id() -> u32;

void yield_now();

void sleep(time::Duration dur);
void sleep_ms(u32 ms);
void sleep_until(time::Instant deadline);

}  // namespace ib::thread
