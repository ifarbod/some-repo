// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::sys::windows
{

struct StackFrame
{
    const char* file = nullptr;
    char func[256] = {};

public:
    static auto from_addr(const void* addr) -> StackFrame;
};

struct Backtrace
{
    static constexpr auto MAX_FRAME = 64U;
    void* m_frames[MAX_FRAME];
    usize m_len = 0;

public:
    static auto capture() -> Backtrace;

    auto len() const -> usize;
    auto frame(usize idx) const -> StackFrame;
};

}  // namespace ib::sys::windows
