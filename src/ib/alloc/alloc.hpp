// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::alloc
{

using mem::Layout;

struct Allocator
{
};

struct System
{
    void* IB_NULLABLE allocate(Layout layout);
    void* IB_NULLABLE allocate_zeroed(Layout layout);
    void deallocate(void* IB_NULLABLE ptr, Layout layout);

    void* IB_NULLABLE grow(void* IB_NULLABLE ptr, Layout old_layout, Layout new_layout);
    void* IB_NULLABLE shrink(void* IB_NULLABLE ptr, Layout old_layout, Layout new_layout);
};

using Global = System;

// Watches the system allocator, for tools and tests that have to know what a piece of code allocates.
//
// `on_allocate` is called with the layout of every block the allocator hands out, and `on_deallocate` with the
// layout of every block it takes back, each on the thread that asked and after the allocator is done. A `grow`
// or `shrink` that gives a block another size is both: the old block goes, then the new one comes. A request
// that is refused or fails is neither.
//
// The hook sees the buffers of the containers, which is where most of the memory goes. It does not see what is
// allocated with `new`: the object of a `Box` or of an `Arc` comes from the allocation function of the
// language, not from here.
//
// A hook must not allocate with the system allocator, which would call it again.
struct Hook
{
    void (* IB_NULLABLE on_allocate)(void* IB_NULLABLE ctx, Layout layout) = nullptr;
    void (* IB_NULLABLE on_deallocate)(void* IB_NULLABLE ctx, Layout layout) = nullptr;
    void* IB_NULLABLE ctx = nullptr;
};

// Sets the hook of the process and returns the one that was set before. Null is no hook, which is how a process
// starts. `hook` has to stay alive for as long as it is set, and for as long as a thread may still be in a call
// that began while it was.
auto set_hook(const Hook* IB_NULLABLE hook) -> const Hook* IB_NULLABLE;

}  // namespace ib::alloc
