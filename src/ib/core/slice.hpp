// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/io.hpp"
#include "ib/core/iter.hpp"
#include "ib/core/mem.hpp"
#include "ib/core/ops.hpp"
#include "ib/core/option.hpp"
#include "ib/core/ptr.hpp"
#include "ib/core/range.hpp"
#include "ib/core/result.hpp"
#include "ib/core/tuple.hpp"

namespace ib::slice
{

using Range = range::Range<usize>;

template <typename T>
struct IB_GSL_POINTER Iter : iter::DoubleEndedIterator<T&>
{
    T* m_ptr = nullptr;
    T* m_end = nullptr;

public:
    Iter(T* ptr IB_LIFETIMEBOUND, usize len) : m_ptr{ptr}, m_end{ptr + len} {}

public:
    auto len() const -> usize { return usize(m_end - m_ptr); }

    auto next() -> Option<T&>
    {
        if (m_ptr >= m_end)
        {
            return {};
        }
        return *m_ptr++;
    }

    auto next_back() -> Option<T&>
    {
        if (m_ptr >= m_end)
        {
            return {};
        }
        return *--m_end;
    }
};

template <typename T>
struct IB_GSL_POINTER Slice;

template <typename T>
struct IB_GSL_POINTER Chunks;

template <typename T>
struct IB_GSL_POINTER Windows;

template <typename T>
struct IB_GSL_POINTER Slice<const T>
{
    const T* m_ptr = nullptr;
    usize m_len = 0;

public:
    constexpr Slice() = default;

    constexpr Slice(const T* ptr IB_LIFETIMEBOUND, usize len) : m_ptr{ptr}, m_len{len} {}

    template <usize N>
    constexpr Slice(const T (&v IB_LIFETIMEBOUND)[N]) : m_ptr{v}, m_len{N}
    {
    }

    constexpr Slice(Slice<T> v) : m_ptr{v.m_ptr}, m_len{v.m_len} {}

public:
    constexpr auto ptr() const -> const T* { return m_ptr; }

    constexpr auto len() const -> usize { return m_len; }

    constexpr auto as_ptr() const -> const T* { return m_ptr; }

    constexpr auto is_empty() const -> bool { return m_len == 0; }

public:
    auto operator[](usize idx) const -> const T&
    {
        ib::assert_(idx < m_len, "Slice::[]: idx(={}) out of range(={})", idx, m_len);
        return m_ptr[idx];
    }

    auto operator[](Range ids) const -> Slice<const T>
    {
        ids = ids.wrap(m_len);
        return Slice<const T>{m_ptr + ids.m_start, ids.len()};
    }

    auto first() const -> Option<const T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_ptr[0];
    }

    auto last() const -> Option<const T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_ptr[m_len - 1];
    }

    auto split_at(usize mid) const -> Tuple<Slice<const T>, Slice<const T>>
    {
        const auto x = mid < m_len ? mid : m_len;
        return Tuple{Slice<const T>{m_ptr, x}, Slice<const T>{m_ptr + x, m_len - x}};
    }

public:
    auto contains(const T& x) const -> bool
    {
        for (auto i = 0UL; i < m_len; ++i)
        {
            if (m_ptr[i] == x)
            {
                return true;
            }
        }
        return false;
    }

    auto starts_with(Slice<const T> needle) const -> bool
    {
        if (m_len < needle.m_len)
        {
            return false;
        }
        return needle == Slice{m_ptr, needle.m_len};
    }

    auto ends_with(Slice<const T> needle) const -> bool
    {
        if (m_len < needle.m_len)
        {
            return false;
        }
        return needle == Slice{m_ptr + m_len - needle.m_len, needle.m_len};
    }

public:
    auto iter() const -> Iter<const T> { return {m_ptr, m_len}; }

    auto windows(usize n) const -> Windows<const T> { return {*this, n}; }

    auto chunks(usize n) const -> Chunks<const T> { return {*this, n}; }

public:
    // trait: fmt::Display
    void fmt(auto& f) const { f.debug_list().entries(this->iter()).finish(); }

    // trait: io::Read
    auto read(Slice<T> buf) -> io::Result<usize>
    {
        if (buf.m_len == 0 || m_len == 0)
        {
            return usize{0};
        }
        const auto amt = m_len < buf.m_len ? m_len : buf.m_len;
        ptr::copy_nonoverlapping(m_ptr, buf.m_ptr, amt);
        m_ptr += amt;
        m_len -= amt;
        return usize{amt};
    }

    // trait: serde::Serialize
    void serialize(auto& ser) const
    {
        auto imp = ser.serialize_seq();
        for (const auto& t : *this)
        {
            imp.serialize_element(t);
        }
    }

public:
    // trait: ops::Eq
    auto operator==(Slice other) const -> bool
    {
        if (m_len != other.m_len)
        {
            return false;
        }
        for (auto i = 0UL; i < m_len; ++i)
        {
            if (m_ptr[i] != other.m_ptr[i])
            {
                return false;
            }
        }
        return true;
    }

    // trait: ranged-for
    friend auto begin(Slice self) -> const T* { return self.m_ptr; }

    // trait: ranged-for
    friend auto end(Slice self) -> const T* { return self.m_ptr + self.m_len; }
};

template <typename T>
struct IB_GSL_POINTER Slice
{
    T* m_ptr = nullptr;
    usize m_len = 0;

public:
    constexpr Slice() = default;

    constexpr Slice(T* ptr IB_LIFETIMEBOUND, usize len) : m_ptr{ptr}, m_len{len} {}

    template <usize N>
    constexpr Slice(T (&v IB_LIFETIMEBOUND)[N]) : m_ptr{v}, m_len{N}
    {
    }

public:
    constexpr auto ptr() const -> T* { return m_ptr; }

    constexpr auto len() const -> usize { return m_len; }

    constexpr auto as_ptr() const -> const T* { return m_ptr; }

    constexpr auto as_mut_ptr() -> T* { return m_ptr; }

    constexpr auto is_empty() const -> bool { return m_len == 0; }

public:
    auto operator[](usize idx) const -> const T&
    {
        ib::assert_(idx < m_len, "Slice::[]: idx(={}) out of range(={})", idx, m_len);
        return m_ptr[idx];
    }

    auto operator[](usize idx) -> T&
    {
        ib::assert_(idx < m_len, "Slice::[]: idx(={}) out of range(={})", idx, m_len);
        return m_ptr[idx];
    }

    auto operator[](Range ids) const -> Slice<const T>
    {
        ids = ids.wrap(m_len);
        return Slice<const T>{m_ptr + ids.m_start, ids.len()};
    }

    auto operator[](Range ids) -> Slice<T>
    {
        ids = ids.wrap(m_len);
        return Slice<T>{m_ptr + ids.m_start, ids.len()};
    }

    auto first() const -> Option<const T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_ptr[0];
    }

    auto first_mut() -> Option<T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_ptr[0];
    }

    auto last() const -> Option<const T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_ptr[m_len - 1];
    }

    auto last_mut() -> Option<T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_ptr[m_len - 1];
    }

    auto split_at(usize mid) const -> Tuple<Slice<const T>, Slice<const T>>
    {
        const auto x = mid < m_len ? mid : m_len;
        return Tuple{Slice<const T>{m_ptr, x}, Slice<const T>{m_ptr + x, m_len - x}};
    }

    auto split_at_mut(usize mid) -> Tuple<Slice, Slice>
    {
        const auto x = mid < m_len ? mid : m_len;
        return Tuple{Slice{m_ptr, x}, Slice{m_ptr + x, m_len - x}};
    }

public:
    void swap(usize i, usize j)
    {
        ib::assert_(i < m_len, "Slice::[]: i(={}), out of range(={})", i, m_len);
        ib::assert_(j < m_len, "Slice::[]: j(={}), out of range(={})", j, m_len);

        if (i != j)
        {
            mem::swap(m_ptr[i], m_ptr[j]);
        }
    }

    void fill(T val)
    {
        if constexpr (sizeof(T) == 1)
        {
            ptr::write_bytes(m_ptr, val, m_len);
        }
        else
        {
            for (auto p = m_ptr, e = p + m_len; p != e; ++p)
            {
                *p = val;
            }
        }
    }

    void copy_from_slice(Slice<const T> src)
    {
        static_assert(__is_trivially_copyable(T));
        ib::assert_(m_len == src.m_len, "Slice::copy_from_slice: self.len(={}) != src.len(={})", m_len, src.m_len);
        ptr::copy_nonoverlapping(src.m_ptr, m_ptr, m_len);
    }

public:
    auto contains(const T& x) const -> bool
    {
        for (auto i = 0UL; i < m_len; ++i)
        {
            if (m_ptr[i] == x)
            {
                return true;
            }
        }
        return false;
    }

    auto starts_with(Slice<const T> needle) const -> bool
    {
        if (m_len < needle.m_len)
        {
            return false;
        }
        return needle == Slice{m_ptr, needle.m_len};
    }

    auto ends_with(Slice<const T> needle) const -> bool
    {
        if (m_len < needle.m_len)
        {
            return false;
        }
        return needle == Slice{m_ptr + m_len - needle.m_len, needle.m_len};
    }

public:
    auto iter() const -> Iter<const T> { return {m_ptr, m_len}; }

    auto iter_mut() -> Iter<T> { return {m_ptr, m_len}; }

    auto windows(usize n) const -> Windows<const T> { return {*this, n}; }

    auto windows_mut(usize n) -> Windows<T> { return {*this, n}; }

    auto chunks(usize n) const -> Chunks<const T> { return {*this, n}; }

    auto chunks_mut(usize n) -> Chunks<T> { return {*this, n}; }

public:
    // trait: fmt::Display
    void fmt(auto& f) const { f.debug_list().entries(this->iter()).finish(); }

    // trait: io::Read
    auto read(Slice buf) -> io::Result<usize>
    {
        if (m_len == 0 || buf.m_len == 0)
        {
            return usize{0};
        }
        const auto amt = m_len < buf.m_len ? m_len : buf.m_len;
        ptr::copy_nonoverlapping<T>(m_ptr, buf.m_ptr, amt);
        m_ptr += amt;
        m_len -= amt;
        return usize{amt};
    }

    // trait: io::Write
    auto write(Slice<const T> buf) -> io::Result<usize>
    {
        if (m_len == 0 || buf.m_len == 0)
        {
            return usize{0};
        }
        const auto amt = m_len < buf.m_len ? m_len : buf.m_len;
        ptr::copy_nonoverlapping<T>(buf.m_ptr, m_ptr, amt);
        m_ptr += amt;
        m_len -= amt;
        return usize{amt};
    }

    // trait: io::Write
    auto flush() -> io::Result<> { return result::Ok{}; }

    // trait: serde::Serialize
    void serialize(auto& ser) const
    {
        auto imp = ser.serialize_seq();
        for (const auto& t : *this)
        {
            imp.serialize_element(t);
        }
    }

public:
    // trait: ops::Eq
    auto operator==(Slice other) const -> bool
    {
        if (m_len != other.m_len)
        {
            return false;
        }
        for (auto i = 0UL; i < m_len; ++i)
        {
            if (m_ptr[i] != other.m_ptr[i])
            {
                return false;
            }
        }
        return true;
    }

    // trait: ranged-for
    friend auto begin(Slice self) -> T* { return self.m_ptr; }

    // trait: ranged-for
    friend auto end(Slice self) -> T* { return self.m_ptr + self.m_len; }
};

template <typename T, usize N>
Slice(T (&)[N]) -> Slice<T>;

template <typename T>
Slice(T*, usize) -> Slice<T>;

template <typename T>
struct IB_GSL_POINTER Windows : iter::Iterator<Slice<T>>
{
    using Item = Slice<T>;
    Slice<T> m_v;
    usize m_size;

public:
    Windows(Slice<T> v IB_LIFETIMEBOUND, usize size) : m_v{v}, m_size{size} {}

    auto next() -> Option<Item>
    {
        if (m_v.m_len < m_size || m_size == 0)
        {
            return {};
        }
        const auto res = Slice{m_v.m_ptr, m_size};
        m_v = Slice{m_v.m_ptr + 1, m_v.m_len - 1};
        return res;
    }

    auto next_back() -> Option<Item>
    {
        if (m_v.m_len < m_size || m_size == 0)
        {
            return {};
        }
        const auto res = Slice{m_v.m_ptr + m_v.m_len - m_size, m_size};
        m_v = Slice{m_v.m_ptr, m_v.m_len - 1};
        return res;
    }
};

template <typename T>
struct IB_GSL_POINTER Chunks : iter::Iterator<Slice<T>>
{
    using Item = Slice<T>;
    Slice<T> m_v;
    usize m_chunk_size;

public:
    Chunks(Slice<T> v IB_LIFETIMEBOUND, usize size) : m_v{v}, m_chunk_size{size} {}

    auto next() -> Option<Item>
    {
        if (m_v.m_len == 0 || m_chunk_size == 0)
        {
            return {};
        }

        const auto chunksz = m_v.m_len < m_chunk_size ? m_v.m_len : m_chunk_size;
        const auto fst_snd = m_v.split_at(chunksz);
        const auto fst = fst_snd.template get<0>();
        const auto snd = fst_snd.template get<1>();
        m_v = snd;
        return fst;
    }

    auto next_back() -> Option<Item>
    {
        if (m_v.m_len == 0 || m_chunk_size == 0)
        {
            return {};
        }

        const auto chunksz = m_v.m_len < m_chunk_size ? m_v.m_len : m_chunk_size;
        const auto [fst, snd] = m_v.split_at(m_v.m_len - chunksz);
        m_v = fst;
        return snd;
    }
};

}  // namespace ib::slice

namespace ib
{
using slice::Slice;
}  // namespace ib
