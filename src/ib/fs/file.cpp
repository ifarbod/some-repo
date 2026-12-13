// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/fs/file.hpp"

#include "ib/ffi/os_str.hpp"
#include "ib/sys/fs.hpp"
#include "ib/sys/io.hpp"

namespace ib::fs
{

using ffi::OsString;

auto Metadata::file_len() const -> u64
{
    return m_size;
}

auto Metadata::exists() const -> bool
{
    return sys::FileAttr{m_attr}.exists();
}

auto Metadata::is_dir() const -> bool
{
    return sys::FileAttr{m_attr}.is_dir();
}

auto Metadata::is_file() const -> bool
{
    return sys::FileAttr{m_attr}.is_file();
}

auto Metadata::is_link() const -> bool
{
    return sys::FileAttr{m_attr}.is_link();
}

auto OpenOptions::open(Path path) const -> io::Result<File>
{
    const auto os_path = OsString::from_str(path.as_str());
    auto fd_res = sys::open(os_path.as_ptr(), *this);
    _TRY(fd_res);
    const auto fd = fd_res.unwrap_unchecked();
    return {File::from_raw_fd(fd)};
}

File::File(io::File file) : io::File{mem::move(file)} {}

File::~File() = default;

File::File(File&&) = default;

auto File::operator=(File&&) -> File& = default;

auto File::from_raw_fd(io::RawFd fd) -> File
{
    auto res = File{io::File::from_raw_fd(fd)};
    return res;
}

auto File::open(Path path) -> io::Result<File>
{
    const auto opts = OpenOptions{.read = true, .write = false};
    return opts.open(path);
}

auto File::create(Path path) -> io::Result<File>
{
    const auto opts = OpenOptions{.create = true, .write = true, .truncate = true};
    return opts.open(path);
}

auto File::metadata() -> io::Result<fs::Metadata>
{
    const auto fd = this->as_raw_fd();
    return sys::fstat(fd);
}

struct ReadDir::Inn : sys::ReadDir
{
};

ReadDir::ReadDir(Inn& inn) : m_inn{&inn} {}

ReadDir::~ReadDir()
{
    if (m_inn == nullptr)
    {
        return;
    }
    static_cast<void>(m_inn->close());
    delete m_inn;
}

ReadDir::ReadDir(ReadDir&& other) : m_inn{mem::take(other.m_inn)} {}

ReadDir& ReadDir::operator=(ReadDir&& other)
{
    if (this != &other)
    {
        mem::swap(m_inn, other.m_inn);
    }
    return *this;
}

auto ReadDir::next() -> Option<DirEntry>
{
    if (m_inn == nullptr)
    {
        return {};
    }

    const auto sys_entry = m_inn->next();
    if (!sys_entry)
    {
        return {};
    }

    const auto os_path = ffi::OsStr{sys_entry->path};
    const auto fs_meta = fs::Metadata{
        .m_attr = u32(sys_entry->attr),
        .m_size = u64(sys_entry->size),
    };

    auto dir_entry = DirEntry{
        .path = PathBuf::from(os_path.to_string()),
        .meta = mem::move(fs_meta),
    };
    return dir_entry;
}

auto ReadDir::open(Path path) -> io::Result<ReadDir>
{
    const auto os_path = OsString::from_str(path.as_str());

    auto sys_res = sys::ReadDir::open(os_path.as_ptr());
    _TRY(sys_res);
    auto sys = sys_res.unwrap_unchecked();
    auto inn = new Inn{sys};
    return ReadDir{*inn};
}

auto read(Path path) -> io::Result<Vec<u8>>
{
    auto file_res = File::open(path);
    _TRY(file_res);
    auto file = file_res.unwrap_unchecked();

    auto buf = Vec<u8>{};
    _TRY(file.read_to_end(buf));
    return mem::move(buf);
}

auto write(Path path, Slice<const u8> buf) -> io::Result<>
{
    auto file_res = File::create(path);
    _TRY(file_res);
    auto file = file_res.unwrap_unchecked();

    _TRY(file.write_all(buf));
    return Ok{};
}

auto create_dir(Path path) -> io::Result<>
{
    if (path.m_inn.is_empty() || path.is_root())
    {
        return {io::Error::InvalidInput};
    }

    const auto os_path = OsString::from_str(path.as_str());
    return sys::mkdir(os_path.as_ptr());
}

auto create_dir_all(Path path) -> io::Result<>
{
    if (path.as_str() == "" || path.is_root())
    {
        return Ok{};
    }

    const auto err = fs::create_dir(path).err();
    if (!err || *err == io::Error::AlreadyExists)
    {
        return Ok{};
    }

    const auto parent = path.parent();
    _TRY(fs::create_dir_all(parent));

    return fs::create_dir(path);
}

auto remove_dir(Path path) -> io::Result<>
{
    const auto os_path = OsString::from_str(path.as_str());
    return sys::rmdir(os_path.as_ptr());
}

auto remove_file(Path path) -> io::Result<>
{
    const auto os_path = OsString::from_str(path.as_str());
    return sys::unlink(os_path.as_ptr());
}

auto rename(Path old_path, Path new_path) -> io::Result<>
{
    const auto os_old = OsString::from_str(old_path.as_str());
    const auto os_new = OsString::from_str(new_path.as_str());
    return sys::rename(os_old.as_ptr(), os_new.as_ptr());
}

auto metadata(Path path) -> io::Result<Metadata>
{
    const auto os_path = OsString::from_str(path.as_str());
    auto meta_res = sys::lstat(os_path.as_ptr());
    _TRY(meta_res);
    const auto meta = meta_res.unwrap_unchecked();
    return {meta};
}

auto read_dir(Path path) -> io::Result<ReadDir>
{
    return ReadDir::open(path);
}

}  // namespace ib::fs
