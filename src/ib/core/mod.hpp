// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/macros.hpp"
#include "ib/types.hpp"

IB_WARNING_DISABLE_CLANG("-Wc++26-extensions")
IB_WARNING_DISABLE_CLANG("-Wgnu-statement-expression")

// never a macro named no_unique_address: the MSVC standard library forbids macroizing that attribute token
#if __has_cpp_attribute(msvc::no_unique_address)
#define IB_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
#elif __has_cpp_attribute(no_unique_address)
#define IB_NO_UNIQUE_ADDRESS [[no_unique_address]]
#else
#define IB_NO_UNIQUE_ADDRESS
#endif

// MSVC only lays out the first empty base without a size of its own, unless it is asked for the others
#if COMPILER(MSVC)
#define IB_EMPTY_BASES __declspec(empty_bases)
#else
#define IB_EMPTY_BASES
#endif

namespace ib
{

using cstr_t = const char*;

struct Unit
{
};

namespace str
{
struct Str;
}  // namespace str

namespace fmt
{
class Formatter;
}  // namespace fmt

namespace slice
{
template <typename T>
struct Slice;
}  // namespace slice

namespace option
{
template <typename T>
class Option;
}  // namespace option

namespace result
{
template <typename T, typename E>
class Result;
}  // namespace result

}  // namespace ib

// MARK: compiler builtins

// The library is written against the GCC/Clang builtins; MSVC has none of them, so map the few that are used
// onto the C runtime (and constexpr equivalents, for the ones used in constant expressions). Both clang and
// GCC provide the real builtins, clang-cl included.
#if COMPILER(MSVC) && !COMPILER(CLANG)
#include <math.h>
#include <string.h>

namespace ib::detail
{

constexpr auto builtin_strlen(cstr_t s) -> usize
{
    usize n = 0;
    while (s != nullptr && s[n] != '\0')
    {
        n += 1;
    }
    return n;
}

inline auto builtin_isnan(f64 x) -> bool
{
    return x != x;
}

inline auto builtin_isinf(f64 x) -> bool
{
    union
    {
        f64 m_f;
        u64 m_i;
    } u{x};
    return (u.m_i & 0x7FFFFFFFFFFFFFFFULL) == 0x7FF0000000000000ULL;
}

inline auto builtin_nan(cstr_t) -> f64
{
    union
    {
        u64 m_i;
        f64 m_f;
    } u{0x7FF8000000000000ULL};
    return u.m_f;
}

inline auto builtin_isfinite(f64 x) -> bool
{
    return !builtin_isnan(x) && !builtin_isinf(x);
}

inline auto builtin_signbit(f64 x) -> bool
{
    union
    {
        f64 m_f;
        u64 m_i;
    } u{x};
    return (u.m_i >> 63) != 0;
}

}  // namespace ib::detail

#define __builtin_memcpy ::memcpy
#define __builtin_memmove ::memmove
#define __builtin_memset ::memset
#define __builtin_memcmp ::memcmp
#define __builtin_memchr ::memchr
#define __builtin_strlen ::ib::detail::builtin_strlen
#define __builtin_fabs ::fabs
#define __builtin_ceil ::ceil
#define __builtin_round ::round
#define __builtin_frexp ::frexp
#define __builtin_isnan ::ib::detail::builtin_isnan
#define __builtin_isinf ::ib::detail::builtin_isinf
#define __builtin_nan ::ib::detail::builtin_nan
#define __builtin_isfinite ::ib::detail::builtin_isfinite
#define __builtin_signbit ::ib::detail::builtin_signbit
#define __builtin_copysign ::copysign
#define __builtin_inf __builtin_huge_val
#endif

// Replacement allocation functions necessarily repeat the library's placement
// new/delete signatures, which -Wshadow reports as shadowing library functions.
IB_WARNING_DISABLE_GCC_PUSH("-Wshadow")

template <typename T>
inline void* operator new([[maybe_unused]] usize size, T* p)
{
    return p;
}

template <typename T>
inline void operator delete([[maybe_unused]] void* ptr, [[maybe_unused]] T* p)
{
}

IB_WARNING_DISABLE_GCC_POP
