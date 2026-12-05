// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/mem.hpp"

namespace ib::ptr
{

template <typename T>
struct Unique
{
    T* m_ptr = nullptr;

public:
    Unique(T* ptr = nullptr) : m_ptr{ptr} {}

    Unique(Unique&& other) : m_ptr{other.m_ptr} { other.m_ptr = nullptr; }

    Unique& operator=(Unique&& other)
    {
        if (this != &other)
        {
            m_ptr = other.m_ptr;
            other.m_ptr = nullptr;
        }
        return *this;
    }

    auto ptr() const -> T* { return m_ptr; }

    auto operator->() const -> const T* { return m_ptr; }

    auto operator->() -> T* { return m_ptr; }

    auto operator*() const -> const T& { return *m_ptr; }

    auto operator*() -> T& { return *m_ptr; }

public:
    // trait: ops::Eq
    auto operator==(const Unique& other) const -> bool { return m_ptr == other.m_ptr; }
};

template <typename T = void>
inline auto null() -> T*
{
    return nullptr;
}

template <typename T, typename F>
inline auto cast(F* ptr) -> T*
{
    if constexpr (__is_constructible(T*, F*))
    {
        return static_cast<T*>(ptr);
    }
    else
    {
        return reinterpret_cast<T*>(ptr);
    }
}

template <typename T>
inline auto cast_mut(const T* ptr) -> T*
{
    return const_cast<T*>(ptr);
}

template <typename T>
inline auto read(T* src) -> T
{
    if constexpr (__is_trivially_copyable(T))
    {
        return *src;
    }
    else
    {
        auto ret = mem::move(*src);
        src->~T();
        return ret;
    }
}

template <typename T>
inline void write(T* dst, T val)
{
    if constexpr (__is_trivially_copyable(T))
    {
        *dst = val;
    }
    else
    {
        new (dst) T(mem::move(val));
    }
}

template <typename T>
inline void drop_in_place(T* ptr, usize cnt = 1)
{
    for (auto i = 0UL; i < cnt; ++i)
    {
        ptr[i].~T();
    }
}

template <typename T>
inline void write_bytes(T* dst, u8 val, usize cnt)
{
    if (cnt == 0)
    {
        return;
    }
    __builtin_memset(static_cast<void*>(dst), val, cnt * sizeof(T));
}

/// all ib type is memoveable, so we can just copy the bytes
template <typename T>
inline void copy(const T* src, T* dst, usize cnt)
{
    if (cnt == 0 || src == dst)
    {
        return;
    }
    __builtin_memmove(static_cast<void*>(dst), static_cast<const void*>(src), cnt * sizeof(T));
}

/// all ib type is memoveable, so we can just copy the bytes
template <typename T>
inline void copy_nonoverlapping(const T* src, T* dst, usize cnt)
{
    if (cnt == 0)
    {
        return;
    }
    __builtin_memcpy(static_cast<void*>(dst), static_cast<const void*>(src), cnt * sizeof(T));
}

template <typename T>
inline void shift_elements_left(T* ptr, usize len, usize offset)
{
    if (len == 0 || offset == 0)
    {
        return;
    }
    __builtin_memmove(static_cast<void*>(ptr - offset), static_cast<const void*>(ptr), len * sizeof(T));
}

template <typename T>
inline void shift_elements_right(T* ptr, usize len, usize offset)
{
    if (len == 0 || offset == 0)
    {
        return;
    }
    __builtin_memmove(static_cast<void*>(ptr + offset), static_cast<const void*>(ptr), len * sizeof(T));
}

}  // namespace ib::ptr
