// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc/raw_buf.hpp"

namespace ib::vec
{

using slice::Range;

template <typename T, typename A = alloc::Global>
class IB_GSL_OWNER [[nodiscard("if unused, the Vec is dropped immediately")]] Vec
{
    using Buf = RawBuf<T, A>;
    Buf m_buf{};
    usize m_len{0};

public:
    Vec() {}

    ~Vec() { this->clear(); }

    Vec(Vec&& other) : m_buf{mem::move(other.m_buf)}, m_len{mem::take(other.m_len)} {}

    Vec& operator=(Vec&& other)
    {
        if (this != &other)
        {
            mem::swap(m_buf, other.m_buf);
            mem::swap(m_len, other.m_len);
        }
        return *this;
    }

    static auto with_capacity(usize capacity, A alloc = {}) -> Vec
    {
        auto res = Vec{};
        res.m_buf = Buf::with_capacity(capacity, alloc);
        return res;
    }

    static auto from(Slice<const T> s) -> Vec
    {
        auto res = Vec{};
        res.extend_from_slice(s);
        return res;
    }

    auto as_ptr() const -> const T* { return m_buf.ptr(); }

    auto as_mut_ptr() -> T* { return m_buf.ptr(); }

    auto len() const -> usize { return m_len; }

    auto capacity() const -> usize { return m_buf.cap(); }

    auto is_empty() const -> bool { return m_len == 0; }

    auto as_slice() const -> Slice<const T> { return {m_buf.ptr(), m_len}; }

    auto as_mut_slice() -> Slice<T> { return {m_buf.ptr(), m_len}; }

    auto operator*() const IB_LIFETIMEBOUND->Slice<const T> { return {m_buf.ptr(), m_len}; }

    auto operator*() IB_LIFETIMEBOUND->Slice<T> { return {m_buf.ptr(), m_len}; }

public:
    auto first() const IB_LIFETIMEBOUND -> Option<const T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_buf[0];
    }

    auto first_mut() IB_LIFETIMEBOUND -> Option<T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_buf[0];
    }

    auto last() const IB_LIFETIMEBOUND -> Option<const T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_buf[m_len - 1];
    }

    auto last_mut() IB_LIFETIMEBOUND -> Option<T&>
    {
        if (m_len == 0)
        {
            return {};
        }
        return m_buf[m_len - 1];
    }

    auto get_unchecked(usize idx) const IB_LIFETIMEBOUND -> const T& { return m_buf[idx]; }

    auto get_unchecked_mut(usize idx) IB_LIFETIMEBOUND -> T& { return m_buf[idx]; }

    auto operator[](usize idx) const -> const T&
    {
        ib::assert_(idx < m_len, "Vec::[]: idx(={}) out of ids(={})", idx, m_len);
        return m_buf[idx];
    }

    auto operator[](usize idx) -> T&
    {
        ib::assert_(idx < m_len, "Vec::[]: idx(={}) out of ids(={})", idx, m_len);
        return m_buf[idx];
    }

    auto operator[](Range ids) const -> Slice<const T>
    {
        ids = ids.wrap(m_len);
        return {m_buf.ptr() + ids.m_start, ids.len()};
    }

    auto operator[](Range ids) -> Slice<T>
    {
        ids = ids.wrap(m_len);
        return {m_buf.ptr() + ids.m_start, ids.len()};
    }

    auto spare_capacity_mut() -> Slice<T> { return Slice{m_buf.ptr() + m_len, m_buf.cap() - m_len}; }

public:
    void set_len(usize new_len)
    {
        const auto cap = m_buf.cap();
        ib::assert_(new_len <= cap, "Vec::set_len: new_len(={}) out of capacity(={})", new_len, cap);
        m_len = new_len;
    }

    auto push(T val) -> T&
    {
        if (m_len == m_buf.cap())
        {
            this->reserve(1);
        }
        const auto end = m_buf.ptr() + m_len;
        ptr::write(end, mem::move(val));
        m_len += 1;
        return *end;
    }

    auto pop() -> Option<T>
    {
        if (m_len == 0)
        {
            return {};
        }
        m_len -= 1;
        return ptr::read(&m_buf[m_len]);
    }

    auto pop_if(auto&& f) -> Option<T>
    {
        if (m_len == 0 || !f(m_buf[m_len - 1]))
        {
            return {};
        }
        return this->pop();
    }

    auto swap_remove(usize idx) -> T
    {
        ib::assert_(idx < m_len, "Vec::swap_remove: idx({}) out of ids([0,{}))", idx, m_len);

        const auto base_ptr = m_buf.ptr();
        auto value = ptr::read(&base_ptr[idx]);
        ptr::copy(&base_ptr[m_len - 1], &base_ptr[idx], 1);
        m_len -= 1;
        return value;
    }

    void truncate(usize len)
    {
        if (len >= m_len)
        {
            return;
        }

        const auto remaining_len = m_len - len;
        this->m_len = len;
        ptr::drop_in_place(&m_buf[len], remaining_len);
    }

    void reserve(usize additional) { m_buf.reserve(m_len, additional); }

    void reserve_exact(usize additional) { m_buf.reserve_exact(m_len, additional); }

    void shrink_to(usize min_cap) { m_buf.shrink_to_fit(min_cap); }

    void shrink_to_fit() { m_buf.shrink_to_fit(m_len); }

    void clear()
    {
        auto elems = Slice{m_buf.ptr(), m_len};
        m_len = 0;
        ptr::drop_in_place(elems.m_ptr, elems.m_len);
    }

    auto insert(usize idx, T val) -> T&
    {
        ib::assert_(idx <= m_len, "Vec::insert: idx(={}) out of ids([0,{}))", idx, m_len);
        this->reserve(1);

        const auto p = m_buf.ptr() + idx;
        if (idx < m_len)
        {
            ptr::copy(p, p + 1, m_len - idx);
        }
        ptr::write(p, mem::move(val));
        this->set_len(m_len + 1);
        return *p;
    }

    auto remove(usize idx) -> T
    {
        ib::assert_(idx < m_len, "Vec::remove: idx(={}) out of ids([0,{}))", idx, m_len);

        const auto p = m_buf.ptr() + idx;
        auto ret = ptr::read(p);
        ptr::copy(p + 1, p, m_len - idx - 1);
        this->set_len(m_len - 1);
        return ret;
    }

    void resize(usize new_len, T value)
    {
        if (new_len <= m_len)
        {
            return this->truncate(new_len);
        }
        this->extend_with(new_len - m_len, value);
    }

    void append(Vec& other)
    {
        if (this == &other || other.m_len == 0)
        {
            return;
        }
        this->reserve(other.m_len);
        ptr::copy_nonoverlapping(other.m_buf.ptr(), m_buf.ptr() + m_len, other.m_len);
        this->set_len(m_len + other.m_len);
        other.set_len(0);
    }

    void extend(auto&& iter)
    {
        if constexpr (requires { iter.len(); })
        {
            this->reserve(iter.len());
        }
        static_cast<decltype(iter)&&>(iter).for_each([&](T val) { this->push(mem::move(val)); });
    }

    void extend_with(usize cnt, const T& value)
    {
        this->reserve(cnt);
        for (auto idx = 0UL; idx < cnt; ++idx)
        {
            this->push(value);
        }
    }

    /// clones and appends all elements in a slice to the Vec
    /// @note: user must ensure that the slice does not overlap with the Vec's buffer.
    // MSVC LTCG reports C4702 here when reserve is inlined next to a noreturn path
    IB_WARNING_DISABLE_MSVC_PUSH(4702)
    void extend_from_slice(Slice<const T> other)
    {
        this->reserve(other.m_len);
        if constexpr (requires(const T& x) { T(x.clone()); })
        {
            for (auto i = usize{0}; i < other.m_len; ++i)
            {
                this->push(other.m_ptr[i].clone());
            }
        }
        else
        {
            ptr::copy_nonoverlapping(other.m_ptr, m_buf.ptr() + m_len, other.m_len);
            this->set_len(m_len + other.m_len);
        }
    }
    IB_WARNING_DISABLE_MSVC_POP

    void retain(auto&& f)
    {
        const auto p = m_buf.ptr();
        auto read = usize{0};
        auto write = usize{0};
        while (read < m_len)
        {
            if (f(p[read]))
            {
                if (write != read)
                {
                    ptr::copy_nonoverlapping(p + read, p + write, 1);
                }
                write += 1;
            }
            else
            {
                ptr::drop_in_place(p + read, 1);
            }
            read += 1;
        }
        this->set_len(write);
    }

    class IB_GSL_POINTER Drain;
    auto drain(Range ids) -> Drain;

public:
    using Iter = slice::Iter<const T>;
    auto iter() const -> Iter { return Iter{m_buf.ptr(), m_len}; }

    using IterMut = slice::Iter<T>;
    auto iter_mut() -> IterMut { return IterMut{m_buf.ptr(), m_len}; }

public:
    // trait: Clone
    auto clone() const -> Vec
    {
        auto res = Vec{};
        res.extend_from_slice({m_buf.ptr(), m_len});
        return res;
    }

    // trait: fmt::Display
    void fmt(auto& f) const { return Slice{m_buf.ptr(), m_len}.fmt(f); }

    // trait: io::Write
    auto write(Slice<const u8> buf) -> io::Result<usize>
        requires(trait::same_<T, u8>)
    {
        this->extend_from_slice(buf);
        return {buf.len()};
    }

    // trait: io::Write
    auto flush() -> io::Result<>
        requires(trait::same_<T, u8>)
    {
        return Ok{};
    }

    // trait: serde::Serialize
    auto serialize(auto& ser) const
    {
        const auto v = Slice{m_buf.ptr(), m_len};
        return v.serialize(ser);
    }

    // trait:: serde::Deserialize
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Vec>
    {
        auto res = Vec{};

        auto imp_res = des.deserialize_seq();
        _TRY(imp_res);
        auto imp = imp_res.unwrap_unchecked();
        _TRY(imp.template for_each<T>([&](T val) { res.push(mem::move(val)); }));
        return res;
    }

public:
    // trait: ranged-for
    friend auto begin(const Vec& self) -> const T* { return self.as_ptr(); }

    // trait: ranged-for
    friend auto end(const Vec& self) -> const T* { return self.as_ptr() + self.len(); }

    // trait: ranged-for
    friend auto begin(Vec& self) -> T* { return self.as_mut_ptr(); }

    // trait: ranged-for
    friend auto end(Vec& self) -> T* { return self.as_mut_ptr() + self.len(); }
};

template <typename T, typename A>
class IB_GSL_POINTER Vec<T, A>::Drain
{
    Vec& m_vec;
    Slice<T> m_hole;

public:
    Drain(Vec& vec IB_LIFETIMEBOUND, Range range) : m_vec{vec}, m_hole{vec[range]} {}

    ~Drain()
    {
        ptr::drop_in_place(m_hole.m_ptr, m_hole.m_len);

        const auto tail_ptr = m_hole.m_ptr + m_hole.m_len;
        const auto tail_pos = num::cast_unsigned(tail_ptr - m_vec.as_ptr());
        const auto tail_len = m_vec.m_len - tail_pos;
        ptr::shift_elements_left(tail_ptr, tail_len, m_hole.m_len);
        m_vec.m_len -= m_hole.m_len;
    }

    Drain(const Drain&) = IB_DECL_DELETE("a Drain mutates the vector while alive");
    Drain& operator=(const Drain&) = IB_DECL_DELETE("a Drain mutates the vector while alive");

public:
    void for_each(auto&& f)
    {
        for (auto& x : m_hole)
        {
            f(x);
        }
    }
};

template <typename T, typename A>
auto Vec<T, A>::drain(Range ids) -> Drain
{
    return Drain{*this, ids};
}

}  // namespace ib::vec

namespace ib
{
using vec::Vec;
}  // namespace ib
