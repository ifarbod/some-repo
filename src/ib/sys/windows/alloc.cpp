// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sys/windows/alloc.hpp"

#include <malloc.h>

namespace ib::sys::windows
{

using max_align_t = double;  // see <cstddef>

auto alloc(mem::Layout layout) -> void* IB_NULLABLE
{
    if (layout.size == 0)
    {
        return nullptr;
    }

    if (layout.align <= alignof(max_align_t))
    {
        return ::malloc(layout.size);
    }

    const auto aligned_size = num::align_up(layout.size, layout.align);
    return ::_aligned_malloc(aligned_size, layout.align);
}

auto alloc_zeroed(mem::Layout layout) -> void* IB_NULLABLE
{
    if (layout.size == 0)
    {
        return nullptr;
    }

    if (layout.align <= alignof(max_align_t))
    {
        return ::calloc(1, layout.size);
    }

    const auto aligned_size = num::align_up(layout.size, layout.align);
    auto ptr = ::_aligned_malloc(aligned_size, layout.align);
    if (ptr)
    {
        __builtin_memset(ptr, 0, aligned_size);
    }
    return ptr;
}

void dealloc(void* IB_NULLABLE ptr, mem::Layout layout)
{
    if (ptr == nullptr)
    {
        return;
    }

    if (layout.align <= alignof(max_align_t))
    {
        ::free(ptr);
        return;
    }

    ::_aligned_free(ptr);
}

auto realloc(void* IB_NULLABLE ptr, mem::Layout layout, usize new_size) -> void* IB_NULLABLE
{
    if (layout.size == new_size)
    {
        return ptr;
    }

    if (layout.align <= alignof(max_align_t))
    {
        return ::realloc(ptr, new_size);
    }

    const auto aligned_size = num::align_up(new_size, layout.align);
    return ::_aligned_realloc(ptr, aligned_size, layout.align);
}

}  // namespace ib::sys::windows
