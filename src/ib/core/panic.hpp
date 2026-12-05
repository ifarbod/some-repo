// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/fmts.hpp"

namespace ib::panic
{

struct SourceLoc
{
    const char* func;
    const char* file;
    i32 line;

public:
    static auto current(const char* func = __builtin_FUNCTION(), const char* file = __builtin_FILE(),
        i32 line = __builtin_LINE()) -> SourceLoc
    {
        return {func, file, line};
    }

public:
    void fmt(fmt::Formatter& f) const;
};

struct PanicInfo
{
    fmt::Args m_args;
    SourceLoc m_loc;
};

[[noreturn]]
void panic_imp(PanicInfo info);

[[noreturn]]
void panic_fmt(SourceLoc loc, fmt::Fmts fmts, const auto&... args)
{
    const auto info = PanicInfo{{fmts, args...}, loc};
    panic::panic_imp(info);
}

}  // namespace ib::panic
