// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/mem.hpp"
#include "ib/macros.hpp"

#if COMPILER(MSVC) && !COMPILER(CLANG)
#include <intrin.h>
#endif

namespace ib::sync
{

enum class Ordering
{
    Relaxed,
    Consume,
    Acquire,
    Release,
    AcqRel,
    SeqCst,
};

#if COMPILER(MSVC) && !COMPILER(CLANG)
// MARK: pointers
// MSVC has no `__atomic_*` builtins: the interlocked intrinsics, with a full barrier (a stronger ordering than
// requested is always allowed), and volatile access with MSVC's default `/volatile:ms` for load and store.
namespace detail
{

template <typename T>
struct IsPointer
{
    static constexpr bool VALUE = false;
};

template <typename T>
struct IsPointer<T*>
{
    static constexpr bool VALUE = true;
};

// the interlocked intrinsics take and return integers, a pointer operand keeps its value in the same bits
template <typename T, typename U>
inline auto from_bits(U bits) -> T
{
    if constexpr (IsPointer<T>::VALUE)
    {
        return reinterpret_cast<T>(bits);
    }
    else
    {
        return T(bits);
    }
}

template <typename T>
inline auto load(const T* ptr) -> T
{
    return *static_cast<const volatile T*>(ptr);
}

template <typename T>
inline void store(T* ptr, T val)
{
    *static_cast<volatile T*>(ptr) = val;
}

// x86 (32-bit) has no `_InterlockedExchange64`/`_InterlockedExchangeAdd64`, but it does have the
// compare-exchange intrinsic: build the read-modify-write operations on top of it
inline auto exchange64(volatile long long* ptr, long long val) -> long long
{
    auto old = *ptr;
    for (;;)
    {
        const auto prev = _InterlockedCompareExchange64(ptr, val, old);
        if (prev == old)
        {
            return old;
        }
        old = prev;
    }
}

inline auto add64(volatile long long* ptr, long long val) -> long long
{
    auto old = *ptr;
    for (;;)
    {
        const auto prev = _InterlockedCompareExchange64(ptr, old + val, old);
        if (prev == old)
        {
            return old;
        }
        old = prev;
    }
}

template <typename T>
inline auto exchange(T* ptr, T val) -> T
{
    if constexpr (sizeof(T) == 1)
    {
        return from_bits<T>(_InterlockedExchange8((volatile char*)ptr, char(val)));
    }
    else if constexpr (sizeof(T) == 2)
    {
        return from_bits<T>(_InterlockedExchange16((volatile i16*)ptr, i16(val)));
    }
    else if constexpr (sizeof(T) == 4)
    {
        return from_bits<T>(_InterlockedExchange((volatile long*)ptr, long(val)));
    }
    else
    {
        return from_bits<T>(exchange64((volatile long long*)ptr, (long long)val));
    }
}

template <typename T>
inline auto fetch_add(T* ptr, T val) -> T
{
    if constexpr (sizeof(T) == 1)
    {
        return T(_InterlockedExchangeAdd8((volatile char*)ptr, char(val)));
    }
    else if constexpr (sizeof(T) == 2)
    {
        return T(_InterlockedExchangeAdd16((volatile i16*)ptr, i16(val)));
    }
    else if constexpr (sizeof(T) == 4)
    {
        return T(_InterlockedExchangeAdd((volatile long*)ptr, long(val)));
    }
    else
    {
        return T(add64((volatile long long*)ptr, (long long)val));
    }
}

template <typename T>
inline auto fetch_sub(T* ptr, T val) -> T
{
    // negate in a signed type: unary minus on an unsigned value is C4146
    if constexpr (sizeof(T) == 1)
    {
        return T(_InterlockedExchangeAdd8((volatile char*)ptr, char(-i8(val))));
    }
    else if constexpr (sizeof(T) == 2)
    {
        return T(_InterlockedExchangeAdd16((volatile i16*)ptr, i16(-i16(val))));
    }
    else if constexpr (sizeof(T) == 4)
    {
        return T(_InterlockedExchangeAdd((volatile long*)ptr, -long(val)));
    }
    else
    {
        return T(add64((volatile long long*)ptr, -i64(val)));
    }
}

template <typename T>
inline auto compare_exchange(T* ptr, T current, T new_val) -> bool
{
    if constexpr (sizeof(T) == 1)
    {
        return from_bits<T>(_InterlockedCompareExchange8((volatile char*)ptr, char(new_val), char(current))) == current;
    }
    else if constexpr (sizeof(T) == 2)
    {
        return from_bits<T>(_InterlockedCompareExchange16((volatile i16*)ptr, i16(new_val), i16(current))) == current;
    }
    else if constexpr (sizeof(T) == 4)
    {
        return from_bits<T>(_InterlockedCompareExchange((volatile long*)ptr, long(new_val), long(current))) == current;
    }
    else
    {
        return from_bits<T>(_InterlockedCompareExchange64(
                   (volatile long long*)ptr, (long long)new_val, (long long)current)) == current;
    }
}

inline void fence()
{
#if ARCH(AARCH64)
    __dmb(_ARM64_BARRIER_SY);
#elif ARCH(ARM)
    __dmb(_ARM_BARRIER_SY);
#else
    _mm_mfence();
#endif
}

}  // namespace detail
#endif

template <typename T>
struct Atomic
{
    // An atomic operation wants the value aligned to its size. The ABI of 32-bit x86 outside of Windows aligns a
    // 64-bit integer to 4 bytes only: the operation is then a call into a library, where there is one.
    alignas(sizeof(T) > alignof(T) ? sizeof(T) : alignof(T)) T m_val{};

public:
    auto load([[maybe_unused]] Ordering order = Ordering::SeqCst) const -> T
    {
#if defined(__INTELLISENSE__) || defined(__clang_analyzer__)
        return m_val;
#elif COMPILER(MSVC) && !COMPILER(CLANG)
        static_cast<void>(order);
        return detail::load(&m_val);
#else
        return __atomic_load_n(&m_val, i32(order));
#endif
    }

    void store(T val, [[maybe_unused]] Ordering order = Ordering::SeqCst)
    {
#if defined(__INTELLISENSE__) || defined(__clang_analyzer__)
        m_val = val;
#elif COMPILER(MSVC) && !COMPILER(CLANG)
        static_cast<void>(order);
        detail::store(&m_val, val);
#else
        __atomic_store_n(&m_val, val, i32(order));
#endif
    }

    auto exchange(T val, [[maybe_unused]] Ordering order = Ordering::SeqCst) -> T
    {
#if defined(__INTELLISENSE__) || defined(__clang_analyzer__)
        return mem::replace(m_val, val);
#elif COMPILER(MSVC) && !COMPILER(CLANG)
        static_cast<void>(order);
        return detail::exchange(&m_val, val);
#else
        return __atomic_exchange_n(&m_val, val, i32(order));
#endif
    }

    auto fetch_add(T val, [[maybe_unused]] Ordering order = Ordering::SeqCst) -> T
    {
#if defined(__INTELLISENSE__) || defined(__clang_analyzer__)
        return mem::replace(m_val, m_val + val);
#elif COMPILER(MSVC) && !COMPILER(CLANG)
        static_cast<void>(order);
        return detail::fetch_add(&m_val, val);
#else
        return __atomic_fetch_add(&m_val, val, i32(order));
#endif
    }

    auto fetch_sub(T val, [[maybe_unused]] Ordering order = Ordering::SeqCst) -> T
    {
#if defined(__INTELLISENSE__) || defined(__clang_analyzer__)
        return mem::replace(m_val, m_val - val);
#elif COMPILER(MSVC) && !COMPILER(CLANG)
        static_cast<void>(order);
        return detail::fetch_sub(&m_val, val);
#else
        return __atomic_fetch_sub(&m_val, val, i32(order));
#endif
    }

    auto compare_exchange(T current, T new_val, [[maybe_unused]] Ordering success, [[maybe_unused]] Ordering failure)
        -> bool
    {
#if defined(__INTELLISENSE__) || defined(__clang_analyzer__)
        if (m_val != current)
        {
            return false;
        }
        m_val = new_val;
        return true;
#elif COMPILER(MSVC) && !COMPILER(CLANG)
        static_cast<void>(success);
        static_cast<void>(failure);
        return detail::compare_exchange(&m_val, current, new_val);
#else
        return __atomic_compare_exchange_n(&m_val, &current, new_val, 0, i32(success), i32(failure));
#endif
    }
};

inline void fence([[maybe_unused]] Ordering order)
{
#if defined(__INTELLISENSE__) || defined(__clang_analyzer__)
#elif COMPILER(MSVC) && !COMPILER(CLANG)
    static_cast<void>(order);
    detail::fence();
#else
    __atomic_thread_fence(i32(order));
#endif
}

// convenience aliases
using AtomicBool = Atomic<bool>;
using AtomicI8 = Atomic<i8>;
using AtomicI16 = Atomic<i16>;
using AtomicI32 = Atomic<i32>;
using AtomicI64 = Atomic<i64>;
using AtomicIsize = Atomic<isize>;
using AtomicU8 = Atomic<u8>;
using AtomicU16 = Atomic<u16>;
using AtomicU32 = Atomic<u32>;
using AtomicU64 = Atomic<u64>;
using AtomicUsize = Atomic<usize>;

template <typename T>
using AtomicPtr = Atomic<T*>;

}  // namespace ib::sync
