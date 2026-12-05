// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::sys::posix
{

auto load_library(const char* path) -> void*;
void unload_library(void* handle);
auto get_symbol(void* handle, const char* name) -> void*;

}  // namespace ib::sys::posix
