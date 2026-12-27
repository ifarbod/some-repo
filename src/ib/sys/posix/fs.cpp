// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sys/posix/fs.hpp"

#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ib/fs/file.hpp"

namespace ib::sys::posix
{

using stat_t = struct stat;

// bionic has no `DTTOIF`, and the mapping is this on every POSIX platform anyway
static auto dt_to_mode(u8 type) -> mode_t
{
    switch (type)
    {
        case DT_FIFO:
            return S_IFIFO;
        case DT_CHR:
            return S_IFCHR;
        case DT_DIR:
            return S_IFDIR;
        case DT_BLK:
            return S_IFBLK;
        case DT_REG:
            return S_IFREG;
        case DT_LNK:
            return S_IFLNK;
        case DT_SOCK:
            return S_IFSOCK;
        default:
            return 0;
    }
}

auto FileAttr::exists() const -> bool
{
    return m_attr != 0;
}

auto FileAttr::is_dir() const -> bool
{
    return S_ISDIR(m_attr);
}

auto FileAttr::is_file() const -> bool
{
    return S_ISREG(m_attr);
}

auto FileAttr::is_link() const -> bool
{
    return S_ISLNK(m_attr);
}

auto open(const char* IB_NONNULL path, fs::OpenOptions opts) -> io::Result<RawFd>
{
    const auto mode = 0666;

    const auto access_flags = opts.write ? opts.read ? O_RDWR : O_WRONLY : O_RDONLY;
    const auto create_flags = opts.create_new ? O_CREAT | O_EXCL : (opts.create ? O_CREAT : 0);
    const auto append_flags = opts.append ? O_APPEND : 0;
    const auto truncate_flags = opts.truncate ? O_TRUNC : 0;
    const auto flag = access_flags | create_flags | append_flags | truncate_flags;

    const auto fd = ::open(path, flag, mode);
    if (fd == -1)
    {
        return io::last_os_error();
    }
    return Ok{fd};
}

auto fstat(i32 fd) -> io::Result<fs::Metadata>
{
    struct stat st{};
    if (::fstat(fd, &st) == -1)
    {
        return io::last_os_error();
    }

    const auto attr = st.st_mode;
    const auto size = u64(st.st_size);
    const auto meta = fs::Metadata{attr, size};
    return Ok{meta};
}

auto lstat(const char* IB_NONNULL path) -> io::Result<fs::Metadata>
{
    struct stat st{};
    if (::lstat(path, &st) == -1)
    {
        return io::last_os_error();
    }

    const auto attr = st.st_mode;
    const auto size = u64(st.st_size);
    const auto meta = fs::Metadata{attr, size};
    return meta;
}

auto unlink(const char* IB_NONNULL path) -> io::Result<>
{
    if (::unlink(path) == -1)
    {
        return io::last_os_error();
    }
    return Ok{};
}

auto rename(const char* IB_NONNULL old_path, const char* IB_NONNULL new_path) -> io::Result<>
{
    if (::rename(old_path, new_path) == -1)
    {
        return io::last_os_error();
    }
    return Ok{};
}

auto mkdir(const char* IB_NONNULL path) -> io::Result<>
{
    static constexpr auto DIR_MODE = 0755;
    if (::mkdir(path, DIR_MODE) == -1)
    {
        return {io::last_os_error()};
    }
    return Ok{};
}

auto rmdir(const char* IB_NONNULL path) -> io::Result<>
{
    if (::rmdir(path) == -1)
    {
        return io::last_os_error();
    }
    return Ok{};
}

auto ReadDir::open(const char* IB_NONNULL path) -> io::Result<ReadDir>
{
    auto dir = ::opendir(path);
    if (!dir)
    {
        return io::last_os_error();
    }

    return ReadDir{dir};
}

auto ReadDir::close() -> io::Result<>
{
    if (m_dir == nullptr)
    {
        return Ok{};
    }

    const auto ret = ::closedir(m_dir);
    if (ret == -1)
    {
        return io::last_os_error();
    }
    m_dir = nullptr;
    return Ok{};
}

auto ReadDir::next() -> Option<DirEntry>
{
    auto dirent = ::readdir(m_dir);
    if (!dirent)
    {
        return None{};
    }

    auto entry = DirEntry{
        .attr = u32(dt_to_mode(u8(dirent->d_type))),
        .size = 0,
    };
    strncpy(entry.path, dirent->d_name, sizeof(entry.path) - 1);
    return entry;
}

}  // namespace ib::sys::posix
