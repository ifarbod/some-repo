// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/core/panic.hpp"

#include <stdlib.h>

#include "ib/core/fmt.hpp"
#include "ib/sys/backtrace.hpp"
#include "ib/sys/io.hpp"

namespace ib::panic
{

void SourceLoc::fmt(fmt::Formatter& f) const
{
    f.write_fmt("{}:{}", Str::from_cstr(file), line);
}

void panic_imp(PanicInfo info)
{
    char raw_buf[4096];
    auto fmt_buf = fmt::Buf{raw_buf};

    auto fmter = fmt::Formatter{fmt_buf};
    fmter.write_fmt("thread panicked at {}\n{}\n", info.m_loc, info.m_args);

    auto bt = sys::Backtrace::capture();
    for (auto idx : Range{bt.len()})
    {
        auto frame = bt.frame(idx);
        fmter.write_fmt(" {2}: {}\n", idx, frame.func);
    }

    auto sys_out = sys::StdIo::Error();
    static_cast<void>(sys_out.write(fmt_buf.as_str().as_bytes()));

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    throw info;
#else
    // exceptions are off: the message and backtrace above are all a panic can do
    abort();
#endif
}

}  // namespace ib::panic
