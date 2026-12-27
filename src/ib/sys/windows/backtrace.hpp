// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::sys::windows
{

struct StackFrame
{
    const char* IB_NULLABLE file = nullptr;
    char func[256] = {};

public:
    static auto from_addr(const void* IB_NULLABLE addr) -> StackFrame;
};

struct Backtrace
{
    static constexpr auto MAX_FRAME = 64U;
    void* IB_NULLABLE m_frames[MAX_FRAME];
    usize m_len = 0;

public:
    static auto capture() -> Backtrace;

    auto len() const -> usize;
    auto frame(usize idx) const -> StackFrame;
};

}  // namespace ib::sys::windows
