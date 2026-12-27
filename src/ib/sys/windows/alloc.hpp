// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::sys::windows
{

auto alloc(mem::Layout layout) -> void* IB_NULLABLE;
auto alloc_zeroed(mem::Layout layout) -> void* IB_NULLABLE;

void dealloc(void* IB_NULLABLE ptr, mem::Layout layout);
auto realloc(void* IB_NULLABLE ptr, mem::Layout layout, usize new_size) -> void* IB_NULLABLE;

}  // namespace ib::sys::windows
