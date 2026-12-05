// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc/string.hpp"

namespace ib::sys::posix
{

auto getenv(const char* key) -> String;
auto setenv(const char* key, const char* val) -> bool;
auto unsetenv(const char* key) -> bool;
auto home_dir() -> String;
auto temp_dir() -> String;
auto current_exe() -> String;
auto getcwd() -> String;
auto chdir(const char* path) -> bool;

}  // namespace ib::sys::posix
