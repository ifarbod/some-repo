// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/macros.hpp"

#if !OS(WINDOWS)
#include <pthread.h>  // pthread_t
#endif

#include "ib/alloc.hpp"

namespace ib::thread
{

#if OS(WINDOWS)
using RawThread = void*;
#else
using RawThread = pthread_t;
#endif

class IB_GSL_OWNER JoinHandle
{
    friend struct Builder;
    struct Inn
    {
        RawThread m_native;
        auto* operator->() IB_LIFETIMEBOUND;
    };
    Inn m_inn;

public:
    explicit JoinHandle(Inn inn);
    ~JoinHandle();

    JoinHandle(JoinHandle&& other);
    JoinHandle& operator=(JoinHandle&& other);

public:
    void join();
};

struct Builder
{
    usize stack_size = 0;

public:
    auto spawn(auto f) -> JoinHandle
    {
        auto box_fn = Box<void()>::new_(mem::move(f));
        return this->spawn_unchecked(mem::move(box_fn));
    }

    auto spawn_unchecked(Box<void()>) -> JoinHandle;
};

class IB_GSL_OWNER Scope
{
    Vec<JoinHandle> m_handles;

public:
    Scope();
    ~Scope();
    Scope(const Scope&) = IB_DECL_DELETE("a Scope owns joined threads");
    Scope& operator=(const Scope&) = IB_DECL_DELETE("a Scope owns joined threads");

public:
    void spawn(auto f) { m_handles.push(Builder{}.spawn(mem::move(f))); }
};

auto spawn(auto f) -> JoinHandle
{
    return Builder{}.spawn(mem::move(f));
}

}  // namespace ib::thread
