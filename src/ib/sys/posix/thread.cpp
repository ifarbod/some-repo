// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include <pthread.h>
#include <unistd.h>

#include "ib/macros.hpp"

#if OS(LINUX)
#include <sys/syscall.h>
#endif

#if OS(FREEBSD) || OS(OPENBSD)
#include <pthread_np.h>
#endif

#if OS(NETBSD)
#include <lwp.h>
#endif

#include "ib/sys/posix/thread.hpp"

namespace ib::sys::posix
{

struct ThreadData
{
    Box<void()> m_fun;
};

static void* thread_start(void* p)
{
    auto data = ptr::cast<ThreadData>(p);
    auto func = mem::move(data->m_fun);
    delete data;
    (func)();
    return nullptr;
}

void Thread::join()
{
    if (m_handle == 0)
    {
        return;
    }

    // just join, don't change thrd, the caller should handle it
    const auto err = ::pthread_join(m_handle, nullptr);
    ib::assert_(err == 0, "Thread::join: pthread_join failed, err={}", err);
}

void Thread::detach()
{
    if (m_handle == 0)
    {
        return;
    }

    // just detach, don't change thrd, the caller should handle it
    const auto err = ::pthread_detach(m_handle);
    ib::assert_(err == 0, "Thread::detach: pthread_detach failed, err={}", err);
}

auto Thread::new_(usize stack_size, Box<void()> obj) -> Thread
{
    auto attr = pthread_attr_t{};
    ::pthread_attr_init(&attr);
    ::pthread_attr_setstacksize(&attr, stack_size);

    auto data = new ThreadData{mem::move(obj)};

    auto thr = pthread_t{};
    const auto err = ::pthread_create(&thr, &attr, &thread_start, data);
    ::pthread_attr_destroy(&attr);

    if (err != 0)
    {
        delete data;
    }

    return Thread{thr};
}

auto this_thread::id() -> u32
{
#if OS(MACOS) || OS(IOS) || OS(TVOS)
    auto tid = uint64_t{0};
    ::pthread_threadid_np(nullptr, &tid);
    return u32(tid);
#elif OS(FREEBSD)
    return u32(::pthread_getthreadid_np());
#elif OS(NETBSD)
    return u32(::_lwp_self());
#elif OS(OPENBSD)
    return u32(::getthrid());
#elif OS(EMSCRIPTEN)
    // emscripten has no `gettid`; the thread handle doubles as the id
    return u32(::pthread_self());
#else
    return u32(::syscall(SYS_gettid));
#endif
}

auto this_thread::set_name(const char* name) -> bool
{
#if OS(MACOS) || OS(IOS) || OS(TVOS)
    const auto err = ::pthread_setname_np(name);
#elif OS(NETBSD)
    // NetBSD's third argument is currently unused
    const auto err = ::pthread_setname_np(::pthread_self(), name, nullptr);
#elif OS(OPENBSD)
    ::pthread_set_name_np(::pthread_self(), name);
    const auto err = 0;
#elif OS(EMSCRIPTEN)
    // emscripten has no pthread_setname_np
    (void)name;
    const auto err = 0;
#else
    const auto thr = ::pthread_self();
    const auto err = ::pthread_setname_np(thr, name);
#endif
    return err == 0;
}

void this_thread::yield()
{
    ::sched_yield();
}

void this_thread::sleep(time::Duration dur)
{
    if (dur.m_nanos <= time::NANOS_PER_MILLI)
    {
        ::sched_yield();
        return;
    }

    const auto ts = ::timespec{
        .tv_sec = time_t(dur.as_secs()),
        .tv_nsec = long(dur.subsec_nanos()),
    };

    static_cast<void>(::nanosleep(&ts, nullptr));
}

}  // namespace ib::sys::posix
