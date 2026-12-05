// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/io/buf.hpp"

namespace ib::io
{

namespace detail
{
inline auto memchr(Slice<const u8> buf, u8 byte) -> Option<usize>
{
    const auto ptr = reinterpret_cast<const u8*>(__builtin_memchr(buf.m_ptr, byte, buf.m_len));
    if (ptr == nullptr)
    {
        return {};
    }
    return usize(ptr - buf.m_ptr);
}
}  // namespace detail

auto ReadBuf::with_capacity(usize capacity) -> ReadBuf
{
    auto res = ReadBuf{};
    res.m_buf.reserve(capacity);
    return res;
}

auto ReadBuf::len() const -> usize
{
    return m_buf.len() - m_pos;
}

auto ReadBuf::capacity() const -> usize
{
    return m_buf.capacity();
}

auto ReadBuf::has_data_left() const -> bool
{
    return m_buf.len() > m_pos;
}

auto ReadBuf::buffer() const -> Slice<const u8>
{
    return m_buf[{m_pos, m_buf.len()}];
}

void ReadBuf::backshift()
{
    if (m_pos == 0)
    {
        return;
    }
    m_buf.drain({0, m_pos});
    m_pos = 0;
}

void ReadBuf::discard_buffer()
{
    m_buf.set_len(0);
    m_pos = 0;
}

void ReadBuf::consume(usize amount)
{
    m_pos = cmp::min(m_pos + amount, m_buf.len());
}

auto ReadBuf::fill_buf(Dyn<Read> read) -> Result<Slice<const u8>>
{
    if (m_pos == m_buf.len())
    {
        this->backshift();

        auto buf = m_buf.spare_capacity_mut();
        auto nread_res = read.read(buf);
        _TRY(nread_res);
        const auto nread = nread_res.unwrap_unchecked();
        m_buf.set_len(m_buf.len() + nread);
    }
    return {this->buffer()};
}

auto ReadBuf::skip_until(Dyn<Read> read, u8 byte) -> Result<usize>
{
    auto nread = usize{0};
    while (true)
    {
        auto available_res = this->fill_buf(read);
        _TRY(available_res);
        const auto available = available_res.unwrap_unchecked();
        const auto position = detail::memchr(available, byte);
        const auto used = position ? *position + 1 : available.len();
        this->consume(used);
        nread += used;

        if (position || used == 0)
        {
            break;
        }
    }
    return {nread};
}

auto ReadBuf::read(Dyn<Read> read, Slice<u8> buf) -> Result<usize>
{
    if (!this->has_data_left() && buf.len() >= m_buf.capacity())
    {
        this->discard_buffer();
        return read.read(buf);
    }

    auto rem_res = this->fill_buf(read);
    _TRY(rem_res);
    auto rem = rem_res.unwrap_unchecked();
    const auto nread = rem.read(buf).unwrap_or(0);
    this->consume(nread);
    return {nread};
}

auto ReadBuf::read_until(Dyn<Read> read, u8 byte, Vec<u8>& buf) -> Result<usize>
{
    auto nread = usize{0};
    while (true)
    {
        auto available_res = this->fill_buf(read);
        _TRY(available_res);
        const auto available = available_res.unwrap_unchecked();
        const auto position = detail::memchr(available, byte);
        const auto used = position ? *position + 1 : available.len();
        buf.extend_from_slice(available[{0, used}]);
        this->consume(used);
        nread += used;

        if (position || used == 0)
        {
            break;
        }
    }
    return {nread};
}

auto ReadBuf::read_line(Dyn<Read> read, String& buf) -> Result<usize>
{
    return this->read_until(read, '\n', buf.as_mut_vec());
}

auto WriteBuf::with_capacity(usize capacity) -> WriteBuf
{
    auto res = WriteBuf{};
    res.m_buf.reserve(capacity);
    return res;
}

auto WriteBuf::len() const -> usize
{
    return m_buf.len();
}

auto WriteBuf::capacity() const -> usize
{
    return m_buf.capacity();
}

auto WriteBuf::spare_capacity() const -> usize
{
    return m_buf.capacity() - m_buf.len();
}

auto WriteBuf::buffer() const -> Slice<const u8>
{
    return m_buf.as_slice();
}

auto WriteBuf::write(Dyn<Write> write, Slice<const u8> buf) -> Result<usize>
{
    const auto buf_len = buf.len();
    if (buf_len > this->spare_capacity())
    {
        _TRY(this->flush(write));
    }

    // m_buf is empty or buf is small enough to fit into m_buf
    // just write cold to m_buf
    if (buf_len <= m_buf.capacity())
    {
        m_buf.extend_from_slice(buf);
    }
    else
    {
        _TRY(write.write(buf));
    }
    return {buf_len};
}

auto WriteBuf::flush(Dyn<Write> write) -> Result<>
{
    while (!m_buf.is_empty())
    {
        auto nwrite_res = write.write(m_buf.as_slice());
        _TRY(nwrite_res);
        const auto nwrite = nwrite_res.unwrap_unchecked();
        if (nwrite == 0)
        {
            break;
        }
        m_buf.drain({0, nwrite});
    }

    if (!m_buf.is_empty())
    {
        return Error::UnexpectedEof;
    }

    return write.flush();
}

}  // namespace ib::io
