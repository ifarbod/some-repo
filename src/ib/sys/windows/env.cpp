// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sys/windows/env.hpp"

#include <Windows.h>

namespace ib::sys::windows
{

static constexpr u32 BUF_SIZE = 1024U;

static auto make_string(Slice<const wchar_t> wstr) -> String
{
    return String::from_utf16({reinterpret_cast<const u16*>(wstr.m_ptr), wstr.m_len});
}

auto getenv(const wchar_t* key) -> String
{
    wchar_t buf[BUF_SIZE];
    const auto len = ::GetEnvironmentVariableW(key, buf, BUF_SIZE);
    return make_string({buf, len});
}

auto setenv(const wchar_t* key, const wchar_t* val) -> bool
{
    const auto ret = ::SetEnvironmentVariableW(key, val);
    return bool(ret);
}

auto unsetenv(const wchar_t* key) -> bool
{
    const auto ret = ::SetEnvironmentVariableW(key, nullptr);
    return bool(ret);
}

auto home_dir() -> String
{
    wchar_t buf[BUF_SIZE];
    const auto len = ::GetEnvironmentVariableW(L"USERPROFILE", buf, BUF_SIZE);
    return make_string({buf, len});
}

auto temp_dir() -> String
{
    wchar_t buf[BUF_SIZE];
    const auto len = ::GetTempPathW(BUF_SIZE, buf);
    return make_string({buf, len});
}

auto current_exe() -> String
{
    wchar_t buf[BUF_SIZE];
    const auto len = ::GetModuleFileNameW(nullptr, buf, BUF_SIZE);
    return make_string({buf, len});
}

auto getcwd() -> String
{
    wchar_t buf[BUF_SIZE];
    const auto len = ::GetCurrentDirectoryW(BUF_SIZE, buf);
    return make_string({buf, len});
}

auto chdir(const wchar_t* path) -> bool
{
    const auto ret = ::SetCurrentDirectoryW(path);
    return bool(ret);
}

}  // namespace ib::sys::windows
