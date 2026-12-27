// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sys/windows/fs.hpp"
#include <Windows.h>

#include "ib/fs/file.hpp"

namespace ib::sys::windows
{

static auto combine_u64(u32 high, u32 low) -> u64
{
    return (u64{high} << 32) | u64{low};
}

auto FileAttr::exists() const -> bool
{
    return m_attr != 0;
}

auto FileAttr::is_dir() const -> bool
{
    return (m_attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

auto FileAttr::is_file() const -> bool
{
    // not dir
    return (m_attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

auto FileAttr::is_link() const -> bool
{
    return (m_attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
}

auto open(const wchar_t* IB_NONNULL path, fs::OpenOptions opts) -> io::Result<RawFd>
{
    const DWORD read_mode = opts.read ? GENERIC_READ : 0U;
    const DWORD write_mode = opts.write ? GENERIC_WRITE : 0U;
    const DWORD append_mode = opts.append ? FILE_APPEND_DATA : 0U;
    const DWORD access_mode = read_mode | write_mode | append_mode;

    DWORD create_mode = OPEN_EXISTING;
    if (opts.create_new)
    {
        create_mode = CREATE_NEW;
    }
    else if (opts.create && opts.truncate)
    {
        create_mode = CREATE_ALWAYS;
    }
    else if (opts.create)
    {
        create_mode = OPEN_ALWAYS;
    }
    else if (opts.truncate)
    {
        create_mode = TRUNCATE_EXISTING;
    }

    const DWORD share_mode = FILE_SHARE_READ | FILE_SHARE_WRITE;
    const DWORD flags = FILE_ATTRIBUTE_NORMAL;

    const auto handle = ::CreateFileW(path, access_mode, share_mode, nullptr, create_mode, flags, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
    {
        return io::last_os_error();
    }
    return handle;
}

auto fstat(void* IB_NONNULL fd) -> io::Result<fs::Metadata>
{
    auto attr = BY_HANDLE_FILE_INFORMATION{};
    if (!::GetFileInformationByHandle(fd, &attr))
    {
        return io::last_os_error();
    }

    const auto size = combine_u64(attr.nFileSizeHigh, attr.nFileSizeLow);
    const auto meta = fs::Metadata{attr.dwFileAttributes, size};
    return Ok{meta};
}

auto lstat(const wchar_t* IB_NONNULL path) -> io::Result<fs::Metadata>
{
    auto attr = WIN32_FILE_ATTRIBUTE_DATA{};
    if (!::GetFileAttributesExW(path, GetFileExInfoStandard, &attr))
    {
        return io::last_os_error();
    }

    const auto size = combine_u64(attr.nFileSizeHigh, attr.nFileSizeLow);
    const auto meta = fs::Metadata{attr.dwFileAttributes, size};
    return Ok{meta};
}

auto unlink(const wchar_t* IB_NONNULL path) -> io::Result<>
{
    if (auto ret = ::DeleteFileW(path); !ret)
    {
        return io::last_os_error();
    }
    return Ok{};
}

auto rename(const wchar_t* IB_NONNULL old_path, const wchar_t* IB_NONNULL new_path) -> io::Result<>
{
    if (auto ret = ::MoveFileW(old_path, new_path); !ret)
    {
        return io::last_os_error();
    }
    return Ok{};
}

auto mkdir(const wchar_t* IB_NONNULL path) -> io::Result<>
{
    if (auto ret = ::CreateDirectoryW(path, nullptr); !ret)
    {
        return io::last_os_error();
    }
    return Ok{};
}

auto rmdir(const wchar_t* IB_NONNULL path) -> io::Result<>
{
    if (auto ret = ::RemoveDirectoryW(path); !ret)
    {
        return io::last_os_error();
    }
    return Ok{};
}

auto DirEntry::from(auto s) -> DirEntry
{
    auto res = DirEntry{};
    res.attr = s.dwFileAttributes;
    res.size = combine_u64(s.nFileSizeHigh, s.nFileSizeLow);
    wcscat_s(res.path, s.cFileName);
    return res;
}

auto ReadDir::open(const wchar_t* IB_NONNULL path) -> io::Result<ReadDir>
{
    wchar_t pattern[MAX_PATH + 4] = {};
    wcscat_s(pattern, path);
    wcscat_s(pattern, L"\\*");

    WIN32_FIND_DATAW data{};
    const auto handle = ::FindFirstFileW(pattern, &data);
    if (handle == INVALID_HANDLE_VALUE)
    {
        return io::last_os_error();
    }

    auto res = ReadDir{};
    res.m_handle = handle;
    res.m_first_entry = DirEntry::from(data);
    return res;
}

auto ReadDir::close() -> io::Result<>
{
    if (m_handle != nullptr)
    {
        ::FindClose(m_handle);
    }

    return Ok{};
}

auto ReadDir::next() -> Option<DirEntry>
{
    if (m_handle == nullptr || m_handle == INVALID_HANDLE_VALUE)
    {
        return {};
    }

    // check if the first entry has already been returned
    if (m_first_entry.attr != 0)
    {
        return mem::take(m_first_entry);
    }

    WIN32_FIND_DATAW data{};
    if (!::FindNextFileW(m_handle, &data))
    {
        return {};
    }

    return DirEntry::from(data);
}

}  // namespace ib::sys::windows
