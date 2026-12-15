// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

// The few functions of the C math library that the statistics, the complexity fit and the number formats need.
//
// `ib` has no math module. GCC and Clang have these functions as builtins; MSVC has not, and `ib/core/mod.hpp`
// maps only the builtins that the core itself uses onto the C runtime. So the ones `ib::bench` needs on top of
// those are all reached through this header, and no other file of the module has to know about the difference.

#if COMPILER(MSVC) && !COMPILER(CLANG)
#include <math.h>
#endif

namespace ib::bench::detail
{

inline auto math_sqrt(f64 x) -> f64
{
#if COMPILER(MSVC) && !COMPILER(CLANG)
    return ::sqrt(x);
#else
    return __builtin_sqrt(x);
#endif
}

// `x` to the power of `y`
inline auto math_pow(f64 x, f64 y) -> f64
{
#if COMPILER(MSVC) && !COMPILER(CLANG)
    return ::pow(x, y);
#else
    return __builtin_pow(x, y);
#endif
}

// the logarithm to the base 2
inline auto math_log2(f64 x) -> f64
{
#if COMPILER(MSVC) && !COMPILER(CLANG)
    return ::log2(x);
#else
    return __builtin_log2(x);
#endif
}

// `x` times two to the power of `exp`
inline auto math_ldexp(f64 x, i32 exp) -> f64
{
#if COMPILER(MSVC) && !COMPILER(CLANG)
    return ::ldexp(x, exp);
#else
    return __builtin_ldexp(x, exp);
#endif
}

// positive infinity
constexpr auto math_inf() -> f64
{
    return __builtin_bit_cast(f64, u64{0x7FF0000000000000});
}

// whether the sign bit is set: true for a negative number, and for a negative zero
constexpr auto math_signbit(f64 x) -> bool
{
    return (__builtin_bit_cast(u64, x) >> 63U) != 0;
}

}  // namespace ib::bench::detail
