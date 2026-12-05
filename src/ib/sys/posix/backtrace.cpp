// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/macros.hpp"

#include <cxxabi.h>
#include <dlfcn.h>
#include <stdlib.h>

#if OS(ANDROID)
#include <unwind.h>
#elif !OS(EMSCRIPTEN)
#include <execinfo.h>
#endif

#include "ib/sys/posix/backtrace.hpp"

namespace ib::sys::posix
{

static auto demangle(Slice<char> buf, const char* raw_name) -> bool
{
    if (buf.m_ptr == nullptr || raw_name == nullptr)
    {
        return false;
    }

    auto status = i32{0};
    auto out_len = buf.m_len;
    auto cxx_ptr = __cxxabiv1::__cxa_demangle(raw_name, buf.m_ptr, &out_len, &status);
    if (status == 0 && out_len < buf.m_len)
    {
        return true;
    }

    // cxx_ptr is allocate by __cxa_demangle and should be freed if not used
    if (cxx_ptr != buf.m_ptr)
    {
        ::free(cxx_ptr);
    }

    // fallback
    const auto managed_len = __builtin_strlen(raw_name);
    if (managed_len < buf.m_len)
    {
        __builtin_memcpy(buf.m_ptr, raw_name, managed_len);
        buf.m_ptr[managed_len] = '\0';
    }

    return false;
}

auto StackFrame::from_addr(const void* addr) -> StackFrame
{
    auto dli = ::Dl_info{};
    if (!::dladdr(addr, &dli))
    {
        return {};
    }

    auto res = StackFrame{};
    res.file = dli.dli_fname;
    static_cast<void>(demangle(res.func, dli.dli_sname));

    return res;
}

#if OS(ANDROID)
// bionic has no `backtrace()`: unwind through the frames instead
namespace
{

struct UnwindState
{
    void** m_frames;
    usize m_len;
    usize m_cap;
};

auto unwind_cb(::_Unwind_Context* ctx, void* arg) -> ::_Unwind_Reason_Code
{
    auto* state = static_cast<UnwindState*>(arg);
    if (state->m_len >= state->m_cap)
    {
        return ::_URC_END_OF_STACK;
    }
    if (const auto ip = ::_Unwind_GetIP(ctx))
    {
        state->m_frames[state->m_len] = reinterpret_cast<void*>(ip);
        state->m_len += 1;
    }
    return ::_URC_NO_REASON;
}

}  // namespace
#endif

auto Backtrace::capture() -> Backtrace
{
    auto res = Backtrace{};
#if OS(ANDROID)
    auto state = UnwindState{res.m_frames, 0, MAX_FRAME};
    ::_Unwind_Backtrace(&unwind_cb, &state);
    res.m_len = state.m_len;
#elif OS(EMSCRIPTEN)
    // with exceptions disabled emscripten links no unwinder: no frames to capture
#else
    const auto ret = ::backtrace(res.m_frames, MAX_FRAME);
    // `ret` is `i32` where backtrace() is the glibc one, `size_t` on FreeBSD
    if (ret > 0 && usize(ret) <= MAX_FRAME)
    {
        res.m_len = usize(ret);
    }
#endif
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
    auto frame = StackFrame::from_addr(addr);
    return frame;
}

}  // namespace ib::sys::posix
