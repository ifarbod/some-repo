// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// clang-format off
#include <Windows.h>
#include <DbgHelp.h>
// clang-format on

#include "ib/macros.hpp"
// MinGW GCC ignores `#pragma comment`: the build links DbgHelp instead (xmake.lua)
#if !COMPILER(GCC) || COMPILER(CLANG)
#pragma comment(lib, "DbgHelp.lib")
#endif

#include "ib/sys/windows/backtrace.hpp"

namespace ib::sys::windows
{

auto StackFrame::from_addr(const void* IB_NULLABLE ptr) -> StackFrame
{
    const auto proc = ::GetCurrentProcess();
    const auto addr = reinterpret_cast<ULONG_PTR>(ptr);

    auto res = StackFrame{
        nullptr,
        "unknown",
    };

    // file + line
    auto fl = ::IMAGEHLP_LINE64{};
    fl.SizeOfStruct = sizeof(::IMAGEHLP_LINE64);

    if (auto fl_disp = 0UL; ::SymGetLineFromAddr64(proc, addr, &fl_disp, &fl))
    {
        res.file = fl.FileName;
    }

    // function name
    struct SymbolInfo : SYMBOL_INFO
    {
        char _NameBuf[sizeof(StackFrame::func)] = {};
    };
    auto sym = SymbolInfo{};
    sym.SizeOfStruct = sizeof(SYMBOL_INFO);
    sym.MaxNameLen = sizeof(sym._NameBuf);

    auto sym_disp = 0ULL;
    if (const auto sym_stat = ::SymFromAddr(proc, addr, &sym_disp, &sym); sym_stat)
    {
        const auto ret = ::UnDecorateSymbolName(sym.Name, res.func, sizeof(res.func), UNDNAME_COMPLETE);
        if (ret == 0 || ret > sizeof(res.func))
        {
            ptr::copy_nonoverlapping(res.func, sym.Name, sizeof(res.func) - 1);
            res.func[sizeof(res.func) - 1] = '\0';
        }
    }

    return res;
}

auto Backtrace::capture() -> Backtrace
{
    static auto init = ::SymInitialize(::GetCurrentProcess(), nullptr, TRUE);
    static_cast<void>(init);

    auto res = Backtrace{};
    if (const auto ret = usize(::RtlCaptureStackBackTrace(0, MAX_FRAME, res.m_frames, nullptr)); ret <= MAX_FRAME)
    {
        res.m_len = ret;
    }
    return res;
}

auto Backtrace::len() const -> usize
{
    return m_len;
}

auto Backtrace::frame(usize idx) const -> StackFrame
{
    if (idx >= m_len)
    {
        return {};
    }

    const auto addr = m_frames[idx];
    return StackFrame::from_addr(addr);
}

}  // namespace ib::sys::windows
