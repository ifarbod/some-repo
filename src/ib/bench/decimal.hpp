// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::bench::detail
{

// The decimal digits of a number, as many of them as a format prints.
//
// The reports are defined by the number formats of printf, and printf rounds the exact binary value of a double,
// a tie to the even digit. `ib::fmt` computes its digits in floating point: that is right for the sixteen digits
// a double holds, but the seventeenth that JSON needs is off, and a tie goes away from zero. So the reports take
// their digits from here, where they are computed in integer arithmetic on the exact value.
struct Decimal
{
    // the most digits a format may ask for: significant ones, or ones after the point
    static constexpr usize MAX_COUNT = 40;

    // the 309 digits before the point of the largest double, the digits after the point, and one for a carry
    static constexpr usize CAPACITY = 309 + MAX_COUNT + 1;

    char digits[CAPACITY];
    usize len = 0;

    // How many of the digits stand before the decimal point: the value is 0.<digits> times ten to the power of
    // `point`. Negative when zeros follow the point, more than `len` when the digits end before the point.
    i32 point = 0;

public:
    auto as_str() const -> Str { return Str{digits, len}; }
};

// The first `count` significant digits of `val`, rounded: what "%e" and "%g" print. `val` is finite and not
// negative, `count` is at least 1 and at most `Decimal::MAX_COUNT`. Zero has `count` zeros, the first of them
// before the point.
auto decimal_significant(f64 val, usize count) -> Decimal;

// The digits of `val` before the point and `count` digits after it, rounded: what "%f" prints. `val` is finite
// and not negative, `count` is at most `Decimal::MAX_COUNT`. A value below one has no digit before the point,
// `point` is zero then.
auto decimal_fixed(f64 val, usize count) -> Decimal;

}  // namespace ib::bench::detail
