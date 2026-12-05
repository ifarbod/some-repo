// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::sys::windows
{

struct Thread
{
    void* m_handle{nullptr};

public:
    static auto new_(usize stack_size, Box<void()> f) -> Thread;

public:
    void join();
    void detach();
};

namespace this_thread
{
auto id() -> u32;
auto set_name(const char* name) -> bool;

void yield();
void sleep(time::Duration dur);
};  // namespace this_thread

}  // namespace ib::sys::windows
