// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include <pthread.h>

#include "ib/alloc.hpp"

namespace ib::sys::posix
{

struct Thread
{
    pthread_t m_handle{};

public:
    static auto new_(usize stack_size, Box<void()> f) -> Thread;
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

}  // namespace ib::sys::posix
