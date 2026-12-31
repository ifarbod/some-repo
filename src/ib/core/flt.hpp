// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/option.hpp"
#include "ib/core/str.hpp"

// Correctly rounded float parsing, and shortest round-trip float formatting.
namespace ib::flt
{

/// `m_digits * 10^m_exp`, `m_digits` has no trailing zeros
struct Decimal
{
    u64 m_digits;
    i32 m_exp;
};

/// the shortest decimal that parses back to `val`, and the closest one to `val` among those, or the larger one if there
/// are two.
/// the sign is ignored, `val` has to be finite
template <trait::flt_ T>
auto to_shortest(T val) -> Decimal;

/// parses `[+-]digits[.digits][(e|E)[+-]digits]`, `[+-]inf` and `[+-]nan`, rounding to nearest, ties to even.
/// a value that is out of range becomes an infinity or a zero, the text has to match as a whole
template <trait::flt_ T>
auto parse(Str s) -> Option<T>;

/// formats a float as its shortest round-trip decimal, never with an exponent: `1`, `0.1`, `-inf`, `NaN`
class Shortest
{
    // "-0." and 324 decimals for the smallest f64
    static constexpr usize BUF_LEN = 336;

    char m_buf[BUF_LEN];
    usize m_len = 0;

public:
    explicit Shortest(f32 val);
    explicit Shortest(f64 val);

    auto as_str() const IB_LIFETIMEBOUND -> Str { return Str{m_buf, m_len}; }

    // trait: fmt::Display
    void fmt(auto& f) const { f.pad(this->as_str()); }

private:
    void push(char c) { m_buf[m_len++] = c; }

    void push_str(Str s);
    void init(trait::flt_ auto val);
};

}  // namespace ib::flt
