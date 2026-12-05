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
    void* allocate(Layout layout);
    void* allocate_zeroed(Layout layout);
    void deallocate(void* ptr, Layout layout);

    void* grow(void* ptr, Layout old_layout, Layout new_layout);
    void* shrink(void* ptr, Layout old_layout, Layout new_layout);
};

using Global = System;

}  // namespace ib::alloc
