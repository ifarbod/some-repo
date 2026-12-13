// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc/alloc.hpp"

#include "ib/core/cmp.hpp"
#include "ib/sys/alloc.hpp"

namespace ib::alloc
{

// 1TB on 64-bit; on 32-bit `usize` the largest value is the limit
constexpr auto MAX_ALLOC_SIZE = usize(cmp::min(u64{1024} << 30, u64{~usize{0}}));

void* System::allocate(Layout layout)
{
    if (layout.size == 0 || layout.size >= MAX_ALLOC_SIZE)
    {
        return nullptr;
    }

    return sys::alloc(layout);
}

void* System::allocate_zeroed(Layout layout)
{
    if (layout.size == 0 || layout.size >= MAX_ALLOC_SIZE)
    {
        return nullptr;
    }

    return sys::alloc_zeroed(layout);
}

void System::deallocate(void* ptr, Layout layout)
{
    if (ptr == nullptr)
    {
        return;
    }

    sys::dealloc(ptr, layout);
}

void* System::grow(void* ptr, Layout old_layout, Layout new_layout)
{
    if (old_layout.size >= new_layout.size)
    {
        return ptr;
    }

    if (old_layout.size == 0)
    {
        return this->allocate(new_layout);
    }

    return sys::realloc(ptr, old_layout, new_layout.size);
}

void* System::shrink(void* ptr, Layout old_layout, Layout new_layout)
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

    return sys::realloc(ptr, old_layout, new_layout.size);
}

}  // namespace ib::alloc
