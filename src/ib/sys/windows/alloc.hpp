// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::sys::windows
{

auto alloc(mem::Layout layout) -> void*;
auto alloc_zeroed(mem::Layout layout) -> void*;

void dealloc(void* ptr, mem::Layout layout);
auto realloc(void* ptr, mem::Layout layout, usize new_size) -> void*;

}  // namespace ib::sys::windows
