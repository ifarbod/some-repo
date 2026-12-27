// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc/alloc.hpp"

#include "ib/core/cmp.hpp"
#include "ib/sync/atomic.hpp"
#include "ib/sys/alloc.hpp"

namespace ib::alloc
{

// 1TB on 64-bit; on 32-bit `usize` the largest value is the limit
constexpr auto MAX_ALLOC_SIZE = usize(cmp::min(u64{1024} << 30, u64{~usize{0}}));

// The hook of the process, as the address of a `Hook`. It is zero before any code runs: allocations that happen
// while the statics of a program are made find no hook.
static constinit auto g_hook = sync::Atomic<const Hook*>{};

static auto current_hook() -> const Hook*
{
    return g_hook.load(sync::Ordering::Acquire);
}

auto set_hook(const Hook* IB_NULLABLE hook) -> const Hook* IB_NULLABLE
{
    return g_hook.exchange(hook, sync::Ordering::AcqRel);
}

// A block was handed out, unless `ptr` is null: then the request failed.
static void notify_allocate(const void* ptr, Layout layout)
{
    const auto* const hook = current_hook();
    if (hook != nullptr && ptr != nullptr && hook->on_allocate != nullptr) [[unlikely]]
    {
        hook->on_allocate(hook->ctx, layout);
    }
}

static void notify_deallocate(Layout layout)
{
    const auto* const hook = current_hook();
    if (hook != nullptr && hook->on_deallocate != nullptr) [[unlikely]]
    {
        hook->on_deallocate(hook->ctx, layout);
    }
}

void* IB_NULLABLE System::allocate(Layout layout)
{
    if (layout.size == 0 || layout.size >= MAX_ALLOC_SIZE)
    {
        return nullptr;
    }

    auto* const res = sys::alloc(layout);
    notify_allocate(res, layout);
    return res;
}

void* IB_NULLABLE System::allocate_zeroed(Layout layout)
{
    if (layout.size == 0 || layout.size >= MAX_ALLOC_SIZE)
    {
        return nullptr;
    }

    auto* const res = sys::alloc_zeroed(layout);
    notify_allocate(res, layout);
    return res;
}

// Gives a block another size, which is neither zero nor the one it has. When that fails the block is still
// there, and nothing happened as far as a hook is concerned.
static auto resize(void* ptr, Layout old_layout, Layout new_layout) -> void*
{
    auto* const res = sys::realloc(ptr, old_layout, new_layout.size);
    if (res != nullptr)
    {
        notify_deallocate(old_layout);
        notify_allocate(res, new_layout);
    }
    return res;
}

void System::deallocate(void* IB_NULLABLE ptr, Layout layout)
{
    if (ptr == nullptr)
    {
        return;
    }

    sys::dealloc(ptr, layout);
    notify_deallocate(layout);
}

void* IB_NULLABLE System::grow(void* IB_NULLABLE ptr, Layout old_layout, Layout new_layout)
{
    if (old_layout.size >= new_layout.size)
    {
        return ptr;
    }

    if (old_layout.size == 0)
    {
        return this->allocate(new_layout);
    }

    return resize(ptr, old_layout, new_layout);
}

void* IB_NULLABLE System::shrink(void* IB_NULLABLE ptr, Layout old_layout, Layout new_layout)
{
    if (old_layout.size <= new_layout.size)
    {
        return ptr;
    }

    if (new_layout.size == 0)
    {
        this->deallocate(ptr, old_layout);
        return nullptr;
    }

    return resize(ptr, old_layout, new_layout);
}

}  // namespace ib::alloc
