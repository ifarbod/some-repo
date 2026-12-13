// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/io/file.hpp"

#include "ib/sys/io.hpp"

namespace ib::io
{

auto* File::Inn::operator->()
{
    static_assert(sizeof(Inn) == sizeof(sys::File));
    static_assert(alignof(Inn) == alignof(sys::File));
    return reinterpret_cast<sys::File*>(this);
}

File::File(RawFd fd) : m_inn{fd} {}

File::~File()
{
    if (m_inn.m_fd == sys::INVALID_FD)
    {
        return;
    }
    m_inn->close();
}

File::File(File&& other) : m_inn{other.m_inn}
{
    other.m_inn.m_fd = sys::INVALID_FD;
}

File& File::operator=(File&& other)
{
    if (this != &other)
    {
        mem::swap(m_inn, other.m_inn);
    }
    return *this;
}

auto File::from_raw_fd(RawFd fd) -> File
{
    return File{fd};
}

auto File::as_raw_fd() const -> RawFd
{
    return m_inn.m_fd;
}

auto File::read(Slice<u8> buf) -> io::Result<usize>
{
    return m_inn->read(buf);
}

auto File::write(Slice<const u8> buf) -> io::Result<usize>
{
    return m_inn->write(buf);
}

auto File::flush() -> io::Result<>
{
    return m_inn->flush();
}

auto File::seek(SeekFrom pos) -> io::Result<u64>
{
    return m_inn->seek(pos);
}

}  // namespace ib::io
