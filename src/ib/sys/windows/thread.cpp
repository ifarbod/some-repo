// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include <Windows.h>
#include <process.h>

#include "ib/sys/windows/thread.hpp"

namespace ib::sys::windows
{

struct ThreadData
{
    Box<void()> m_fun;
};

static auto WINAPI thread_start(void* p) -> DWORD
{
    auto data = ptr::cast<ThreadData>(p);
    auto func = mem::move(data->m_fun);
    delete data;
    (func)();
    return 0;
}

auto Thread::new_(usize stack_size, Box<void()> obj) -> Thread
{
    auto data = new ThreadData{mem::move(obj)};

    const auto handle = ::CreateThread(nullptr, stack_size, &thread_start, data, 0, nullptr);
    if (handle == nullptr || handle == INVALID_HANDLE_VALUE)
    {
        delete data;
        return {};
    }

    return Thread{handle};
}

void Thread::join()
{
    if (m_handle == nullptr)
    {
        return;
    }

    const auto ret = ::WaitForSingleObject(m_handle, INFINITE);
    ::CloseHandle(m_handle);
    ib::assert_(ret == WAIT_OBJECT_0, "Thread::join: WaitForSingleObject failed, err={}", ::GetLastError());
}

void Thread::detach()
{
    if (m_handle == nullptr)
    {
        return;
    }
    static_cast<void>(::CloseHandle(m_handle));
}

auto this_thread::id() -> u32
{
    const auto tid = ::GetCurrentThreadId();
    return u32(tid);
}

auto this_thread::set_name(const char* name) -> bool
{
    if (name == nullptr)
    {
        return true;
    }

    wchar_t wbuf[256];
    auto i = usize{0};
    for (; i < sizeof(wbuf) / sizeof(wbuf[0]) - 1 && name[i] != '\0'; ++i)
    {
        wbuf[i] = wchar_t(name[i]);
    }
    wbuf[i] = L'\0';

    const auto thrd = ::GetCurrentThread();
    const auto hres = ::SetThreadDescription(thrd, wbuf);
    return SUCCEEDED(hres);
}

void this_thread::yield()
{
    static_cast<void>(::SwitchToThread());
}

void this_thread::sleep(time::Duration dur)
{
    const auto ms_u64 = dur.as_millis();
    const auto ms_u32 = u32(cmp::min(ms_u64, U32::MAX));

    if (ms_u32 == 0)
    {
        ::SwitchToThread();
        return;
    }

    ::Sleep(ms_u32);
}

}  // namespace ib::sys::windows
