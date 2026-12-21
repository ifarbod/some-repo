// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/io/mod.hpp"

namespace ib::io
{

class IB_GSL_OWNER ReadBuf
{
    Vec<u8> m_buf{};
    usize m_pos = 0;

public:
    static auto with_capacity(usize capacity) -> ReadBuf;

public:
    auto len() const -> usize;
    auto capacity() const -> usize;
    auto has_data_left() const -> bool;
    auto buffer() const -> Slice<const u8>;

    void backshift();
    void discard_buffer();

    void consume(usize amount);

    auto fill_buf(Dyn<Read> read) -> Result<Slice<const u8>>;
    auto skip_until(Dyn<Read> read, u8 byte) -> Result<usize>;
    auto read(Dyn<Read> read, Slice<u8> buf) -> Result<usize>;
    auto read_until(Dyn<Read> read, u8 byte, Vec<u8>& buf) -> Result<usize>;
    auto read_line(Dyn<Read> read, String& buf) -> Result<usize>;
};

class IB_GSL_OWNER WriteBuf
{
    Vec<u8> m_buf{};

public:
    static auto with_capacity(usize capacity) -> WriteBuf;

public:
    auto len() const -> usize;
    auto capacity() const -> usize;
    auto spare_capacity() const -> usize;
    auto buffer() const -> Slice<const u8>;

    auto write(Dyn<Write> write, Slice<const u8> buf) -> Result<usize>;
    auto flush(Dyn<Write> write) -> Result<>;
};

template <typename R>
class IB_GSL_OWNER BufReader : public Read
{
    static constexpr usize DEFAULT_BUFF_SIZE = 256U;

    R m_inn;
    ReadBuf m_buf;

public:
    explicit BufReader(R inn, ReadBuf buf) : m_inn{mem::move(inn)}, m_buf{mem::move(buf)} {}

    ~BufReader() {}

    static auto new_(R inn) -> BufReader
    {
        return BufReader{mem::move(inn), ReadBuf::with_capacity(DEFAULT_BUFF_SIZE)};
    }

    static auto with_capacity(usize capacity, R inn) -> BufReader
    {
        return BufReader{mem::move(inn), ReadBuf::with_capacity(capacity)};
    }

public:
    auto buffer() const IB_LIFETIMEBOUND -> Slice<const u8> { return m_buf.buffer(); }

    auto capacity() const -> usize { return m_buf.capacity(); }

    void consume(usize amount) { return m_buf.consume(amount); }

    auto fill_buf() IB_LIFETIMEBOUND -> Result<Slice<const u8>> { return m_buf.fill_buf(m_inn); }

public:
    auto read(Slice<u8> buf) -> Result<usize> { return m_buf.read(m_inn, buf); }

    auto read_until(u8 byte, Vec<u8>& buf) -> Result<usize> { return m_buf.read_until(m_inn, byte, buf); }

    auto skip_until(u8 byte) -> Result<usize> { return m_buf.skip_until(m_inn, byte); }

    auto read_line(String& buf) -> Result<usize> { return m_buf.read_line(m_inn, buf); }
};

template <typename W>
class IB_GSL_OWNER BufWriter : public Write
{
    static constexpr usize DEFAULT_BUF_SIZE = 256;
    W m_inn;
    WriteBuf m_buf = WriteBuf::with_capacity(DEFAULT_BUF_SIZE);

public:
    explicit BufWriter(W inn, WriteBuf buf) : m_inn{mem::move(inn)}, m_buf{mem::move(buf)} {}

    ~BufWriter() { static_cast<void>(this->flush()); }

    static auto new_(W inn) -> BufWriter
    {
        return BufWriter{mem::move(inn), WriteBuf::with_capacity(DEFAULT_BUF_SIZE)};
    }

    static auto with_capacity(usize capacity, W inn) -> BufWriter
    {
        return BufWriter{mem::move(inn), WriteBuf::with_capacity(capacity)};
    }

public:
    auto inner() IB_LIFETIMEBOUND -> W& { return m_inn; }

    auto buffer() const IB_LIFETIMEBOUND -> Slice<const u8> { return m_buf.buffer(); }

    auto capacity() const -> usize { return m_buf.capacity(); }

    auto spare_capacity() const -> usize { return m_buf.spare_capacity(); }

public:
    auto write(Slice<const u8> buf) -> Result<usize> { return m_buf.write(m_inn, buf); }

    auto flush() -> Result<> { return m_buf.flush(m_inn); }
};

}  // namespace ib::io
