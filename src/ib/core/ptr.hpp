// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/mem.hpp"

namespace ib::ptr
{

template <typename T>
struct IB_GSL_POINTER Unique
{
    T* IB_NULLABLE m_ptr = nullptr;

public:
    Unique(T* IB_NULLABLE ptr IB_LIFETIMEBOUND = nullptr) : m_ptr{ptr} {}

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

    auto ptr() const -> T* IB_NULLABLE { return m_ptr; }

    auto operator->() const -> const T* IB_NULLABLE { return m_ptr; }

    auto operator->() -> T* IB_NULLABLE { return m_ptr; }

    auto operator*() const -> const T& { return *m_ptr; }

    auto operator*() -> T& { return *m_ptr; }

public:
    // trait: ops::Eq
    auto operator==(const Unique& other) const -> bool { return m_ptr == other.m_ptr; }
};

template <typename T = void>
inline auto null() -> T* IB_NULLABLE
{
    return nullptr;
}

template <typename T, typename F>
inline auto cast(F* IB_NULLABLE ptr) -> T* IB_NULLABLE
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
inline auto cast_mut(const T* IB_NULLABLE ptr IB_LIFETIMEBOUND) -> T* IB_NULLABLE
{
    return const_cast<T*>(ptr);
}

template <typename T>
inline auto read(T* IB_NONNULL src IB_NOESCAPE) -> T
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
inline void write(T* IB_NONNULL dst IB_NOESCAPE, T val)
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

#if COMPILER(CLANG)
#if __has_warning("-Wlifetime-safety-invalidation")
// Destroying an element invalidates `ptr`'s pointee in the analysis, so the walk to the next element reads as a
// use after invalidation.
IB_WARNING_DISABLE_CLANG_PUSH("-Wlifetime-safety-invalidation")
#endif
#endif
template <typename T>
inline void drop_in_place(T* IB_NONNULL ptr IB_NOESCAPE, usize cnt = 1)
{
    for (auto i = 0UL; i < cnt; ++i)
    {
        ptr[i].~T();
    }
}
#if COMPILER(CLANG)
#if __has_warning("-Wlifetime-safety-invalidation")
IB_WARNING_DISABLE_CLANG_POP
#endif
#endif

template <typename T>
inline void write_bytes(T* IB_NULLABLE dst IB_NOESCAPE, u8 val, usize cnt)
{
    if (cnt == 0)
    {
        return;
    }
    __builtin_memset(static_cast<void*>(dst), val, cnt * sizeof(T));
}

/// all ib type is memoveable, so we can just copy the bytes
template <typename T>
inline void copy(const T* IB_NULLABLE src IB_NOESCAPE, T* IB_NULLABLE dst IB_NOESCAPE, usize cnt)
{
    if (cnt == 0 || src == dst)
    {
        return;
    }
    __builtin_memmove(static_cast<void*>(dst), static_cast<const void*>(src), cnt * sizeof(T));
}

/// all ib type is memoveable, so we can just copy the bytes
template <typename T>
inline void copy_nonoverlapping(const T* IB_NULLABLE src IB_NOESCAPE, T* IB_NULLABLE dst IB_NOESCAPE, usize cnt)
{
    if (cnt == 0)
    {
        return;
    }
    __builtin_memcpy(static_cast<void*>(dst), static_cast<const void*>(src), cnt * sizeof(T));
}

template <typename T>
inline void shift_elements_left(T* IB_NULLABLE ptr IB_NOESCAPE, usize len, usize offset)
{
    if (len == 0 || offset == 0)
    {
        return;
    }
    __builtin_memmove(static_cast<void*>(ptr - offset), static_cast<const void*>(ptr), len * sizeof(T));
}

template <typename T>
inline void shift_elements_right(T* IB_NULLABLE ptr IB_NOESCAPE, usize len, usize offset)
{
    if (len == 0 || offset == 0)
    {
        return;
    }
    __builtin_memmove(static_cast<void*>(ptr + offset), static_cast<const void*>(ptr), len * sizeof(T));
}

}  // namespace ib::ptr
