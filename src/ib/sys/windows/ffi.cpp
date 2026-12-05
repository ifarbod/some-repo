// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include <Windows.h>

#include "ib/sys/windows/ffi.hpp"

namespace ib::sys::windows
{

auto load_library(const wchar_t* path) -> void*
{
    const auto mod = ::LoadLibraryW(path);
    return mod;
}

void unload_library(void* handle)
{
    if (handle == nullptr)
    {
        return;
    }

    const auto mod = HMODULE(handle);
    static_cast<void>(::FreeLibrary(mod));
}

auto get_symbol(void* handle, const char* name) -> isize (*)()
{
    if (handle == nullptr || name == nullptr)
    {
        return nullptr;
    }

    const auto mod = HMODULE(handle);
    const auto sym = ::GetProcAddress(mod, name);
    return reinterpret_cast<isize (*)()>(sym);
}

}  // namespace ib::sys::windows
