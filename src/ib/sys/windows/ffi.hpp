// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::sys::windows
{

auto load_library(const wchar_t* path) -> void*;
void unload_library(void* handle);

auto get_symbol(void* handle, const char* name) -> isize (*)();

}  // namespace ib::sys::windows
