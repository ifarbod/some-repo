// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/thread/join_handle.hpp"

#include "ib/core/mem.hpp"
#include "ib/ffi/os_str.hpp"
#include "ib/sys/thread.hpp"

namespace ib::thread
{

// private func: cast from Inn to sys::Thread*
auto* JoinHandle::Inn::operator->()
{
    static_assert(sizeof(Inn) == sizeof(sys::Thread));
    static_assert(alignof(Inn) == alignof(sys::Thread));
    return reinterpret_cast<sys::Thread*>(this);
}

JoinHandle::JoinHandle(Inn inn) : m_inn{inn} {}

JoinHandle::~JoinHandle()
{
    if (m_inn.m_native == RawThread{})
    {
        return;
    }

    m_inn->detach();
}

JoinHandle::JoinHandle(JoinHandle&& other) : m_inn{other.m_inn}
{
    other.m_inn.m_native = RawThread{};
}

JoinHandle& JoinHandle::operator=(JoinHandle&& other)
{
    if (this != &other)
    {
        mem::swap(m_inn, other.m_inn);
    }
    return *this;
}

void JoinHandle::join()
{
    if (m_inn.m_native == RawThread{})
    {
        return;
    }

    m_inn->join();
    m_inn.m_native = {};
}

auto Builder::spawn_unchecked(Box<void()> fun) -> JoinHandle
{
    auto sys_thread = sys::Thread::new_(stack_size, mem::move(fun));
    return JoinHandle{{sys_thread.m_handle}};
}

Scope::Scope() = default;

Scope::~Scope()
{
    for (auto& handle : m_handles)
    {
        handle.join();
    }
}

}  // namespace ib::thread
