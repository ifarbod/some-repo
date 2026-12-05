// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc/vec.hpp"
#include "ib/alloc/string.hpp"

namespace ib::io
{

struct SeekFrom
{
    enum class Kind
    {
        Start = 0,
        Current = 1,
        End = 2
    };
    Kind m_tag{};
    i64 offset;

public:
    static auto Start(u64 offset) -> SeekFrom { return SeekFrom{Kind::Start, i64(offset)}; }

    static auto Current(i64 offset) -> SeekFrom { return SeekFrom{Kind::Current, offset}; }

    static auto End(i64 offset) -> SeekFrom { return SeekFrom{Kind::End, offset}; }
};

struct Read
{
    struct Impl;
    struct Vtbl
    {
        Result<usize> (*read)(void*, Slice<u8>);
    };

    template <typename X>
    static constexpr auto VTBL = Vtbl{
        .read = [](void* x, Slice<u8> buf) { return reinterpret_cast<X*>(x)->read(buf); },
    };

public:
    auto read_exact(this auto& self, Slice<u8> buf) -> Result<>
    {
        while (!buf.is_empty())
        {
            auto cnt_res = self.read(buf);
            _TRY(cnt_res);
            const auto cnt = cnt_res.unwrap_unchecked();
            if (cnt == 0)
            {
                return {io::Error::UnexpectedEof};
            }
            buf = buf[{cnt, $}];
        }

        return Ok{};
    }

    auto read_to_end(this auto& self, Vec<u8>& buf) -> Result<usize>
    {
        static constexpr auto PROBE_SIZE = 256U;

        const auto old_len = buf.len();
        while (true)
        {
            buf.reserve(PROBE_SIZE);

            auto read_buf = buf.spare_capacity_mut();
            auto read_cnt_res = self.read(read_buf);
            _TRY(read_cnt_res);
            const auto read_cnt = read_cnt_res.unwrap_unchecked();
            if (read_cnt == 0)
            {
                break;
            }
            buf.set_len(buf.len() + read_cnt);
        }
        return Ok{usize{buf.len() - old_len}};
    }

    auto read_to_string(this auto& self, String& buf) -> Result<usize> { return self.read_to_end(buf.as_mut_vec()); }
};

struct Read::Impl
{
    const Vtbl* m_vtbl;
    void* m_impl;

public:
    auto read(Slice<u8> buf) -> Result<usize> { return (m_vtbl->read)(m_impl, buf); }
};

struct Write
{
    struct Impl;
    struct Vtbl
    {
        Result<usize> (*write)(void*, Slice<const u8>);
        Result<> (*flush)(void*);
    };

    template <typename X>
    static constexpr auto VTBL = Vtbl{
        .write = [](void* x, Slice<const u8> buf) { return reinterpret_cast<X*>(x)->write(buf); },
        .flush = [](void* x) { return reinterpret_cast<X*>(x)->flush(); },
    };

public:
    auto write_all(this auto& self, Slice<const u8> buf) -> Result<>
    {
        while (!buf.is_empty())
        {
            auto cnt_res = self.write(buf);
            _TRY(cnt_res);
            const auto cnt = cnt_res.unwrap_unchecked();
            if (cnt == 0)
            {
                return {io::Error::WriteZero};
            }
            buf = buf[{cnt, $}];
        }

        return Ok{};
    }

    auto write_str(this auto& self, Str buf) -> Result<> { return self.write_all(buf.as_bytes()); }
};

struct Write::Impl
{
    const Vtbl* m_vtbl;
    void* m_impl;

public:
    auto write(Slice<const u8> buf) -> Result<usize> { return (m_vtbl->write)(m_impl, buf); }

    auto flush() -> Result<> { return (m_vtbl->flush)(m_impl); }
};

struct Seek
{
    struct Impl;
    struct Vtbl
    {
        Result<u64> (*seek)(void*, SeekFrom);
    };

    template <typename X>
    static constexpr auto VTBL = Vtbl{
        .seek = [](void* x, auto... u) { return reinterpret_cast<X*>(x)->seek(u...); },
    };

public:
    auto seek_relative(this auto& self, i64 offset) -> Result<u64> { return self.seek({SeekFrom::Current(offset)}); }

    auto stream_position(this auto& self) -> Result<u64> { return self.seek({SeekFrom::Current(0)}); }
};

struct Seek::Impl
{
    const Vtbl* m_vtbl;
    void* m_impl;

public:
    auto seek(SeekFrom pos) -> Result<u64> { return (m_vtbl->seek)(m_impl, pos); }
};

}  // namespace ib::io
