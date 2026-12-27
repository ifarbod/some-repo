// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::sys::windows
{

auto load_library(const wchar_t* IB_NULLABLE path) -> void* IB_NULLABLE;
void unload_library(void* IB_NULLABLE handle);

auto get_symbol(void* IB_NULLABLE handle, const char* IB_NULLABLE name) -> isize (* IB_NULLABLE)();

}  // namespace ib::sys::windows
