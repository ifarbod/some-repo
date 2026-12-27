// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sys/posix/alloc.hpp"

#include <stddef.h>
#include <stdlib.h>

#include "ib/macros.hpp"

namespace ib::sys::posix
{

// bionic only has `aligned_alloc` from API 28
namespace
{

auto aligned_alloc_imp(usize align, usize size) -> void*
{
#if OS(ANDROID)
    auto ptr = static_cast<void*>(nullptr);
    if (::posix_memalign(&ptr, cmp::max(align, sizeof(void*)), size) != 0)
    {
        return nullptr;
    }
    return ptr;
#else
    return ::aligned_alloc(align, size);
#endif
}

}  // namespace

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
    return aligned_alloc_imp(layout.align, aligned_size);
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
    auto ptr = aligned_alloc_imp(layout.align, aligned_size);
    if (ptr)
    {
        __builtin_memset(ptr, 0, aligned_size);
    }
    return ptr;
}

void dealloc(void* IB_NULLABLE ptr, [[maybe_unused]] mem::Layout layout)
{
    if (ptr == nullptr)
    {
        return;
    }

    ::free(ptr);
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

    const auto copy_size = cmp::min(layout.size, new_size);
    const auto aligned_size = num::align_up(new_size, layout.align);
    const auto new_ptr = aligned_alloc_imp(layout.align, aligned_size);
    if (new_ptr && ptr && copy_size != 0)
    {
        __builtin_memcpy(new_ptr, ptr, copy_size);
    }
    ::free(ptr);

    return new_ptr;
}

}  // namespace ib::sys::posix
