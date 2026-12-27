// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sys/posix/ffi.hpp"

#include <dlfcn.h>

namespace ib::sys::posix
{

auto load_library(const char* path) -> void* IB_NULLABLE
{
    const auto handle = ::dlopen(path, RTLD_LAZY | RTLD_LOCAL);
    return handle;
}

void unload_library(void* IB_NULLABLE handle)
{
    if (handle == nullptr)
    {
        return;
    }
    static_cast<void>(::dlclose(handle));
}

auto get_symbol(void* handle, const char* name) -> void* IB_NULLABLE
{
    if (handle == nullptr || name == nullptr)
    {
        return nullptr;
    }
    const auto sym = ::dlsym(handle, name);
    return sym;
}

}  // namespace ib::sys::posix
