// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/decimal.hpp"

namespace ib::bench::detail
{

// A double is an integer of up to 53 bits times a power of two between 2^-1074 and 2^971. Above the binary
// point that is an integer of up to 1024 bits, below it a fraction with up to 1074 bits. Both are kept exactly,
// as 32-bit limbs with the least significant one first, and turned into decimal digits a few at a time.

static constexpr u32 LIMB_BITS = 32;

// Puts `val`, shifted left by `shift` bits, into the three limbs it can reach. `shift` is below 32.
static void spread(u32* limbs, u64 val, u32 shift)
{
    const auto lo = val << shift;
    limbs[0] = u32(lo);
    limbs[1] = u32(lo >> LIMB_BITS);

    // the bits the shift pushed out of the 64
    limbs[2] = shift == 0 ? 0U : u32(val >> (64U - shift));
}

// The part of the value before the binary point.
struct Integer
{
    // 2^1024 is the bound, and `spread` reaches two limbs past the one the shift starts in
    static constexpr usize LIMBS = 1024 / LIMB_BITS + 2;

    // the largest double has 309 digits
    static constexpr usize MAX_DIGITS = 309;

    u32 limbs[LIMBS] = {};
    usize len = 0;

public:
    // `mantissa` times two to the power of `exp2`, which is not negative
    static auto from_shifted(u64 mantissa, u32 exp2) -> Integer
    {
        auto res = Integer{};
        const auto first = usize{exp2 / LIMB_BITS};
        detail::spread(res.limbs + first, mantissa, exp2 % LIMB_BITS);
        res.len = first + 3;
        res.trim();
        return res;
    }

    static auto from_u64(u64 val) -> Integer
    {
        auto res = Integer{};
        detail::spread(res.limbs, val, 0);
        res.len = 3;
        res.trim();
        return res;
    }

    auto is_zero() const -> bool { return len == 0; }

    // Divides by `divisor` and returns the remainder.
    auto div_rem(u32 divisor) -> u32
    {
        auto rem = u64{0};
        for (auto i = len; i != 0; --i)
        {
            const auto cur = (rem << LIMB_BITS) | limbs[i - 1];
            limbs[i - 1] = u32(cur / divisor);
            rem = cur % divisor;
        }
        this->trim();
        return u32(rem);
    }

    // Writes the decimal digits, without leading zeros, to `out` and returns how many there are: none for zero.
    // The value is used up.
    auto write_digits(char* out) -> usize
    {
        // nine digits at a time, the last digit first
        constexpr auto CHUNK = u32{1'000'000'000};
        constexpr auto CHUNK_DIGITS = usize{9};

        char rev[MAX_DIGITS + CHUNK_DIGITS];
        auto cnt = usize{0};
        while (!this->is_zero())
        {
            auto rem = this->div_rem(CHUNK);
            for (auto i = usize{0}; i < CHUNK_DIGITS; ++i)
            {
                rev[cnt++] = char('0' + rem % 10);
                rem /= 10;
            }
        }

        // the first chunk was padded with zeros
        while (cnt != 0 && rev[cnt - 1] == '0')
        {
            cnt -= 1;
        }
        for (auto i = usize{0}; i < cnt; ++i)
        {
            out[i] = rev[cnt - 1 - i];
        }
        return cnt;
    }

private:
    void trim()
    {
        while (len != 0 && limbs[len - 1] == 0)
        {
            len -= 1;
        }
    }
};

// The part of the value after the binary point: `limbs` over two to the power of 32 * `len`.
struct Fraction
{
    // 1074 bits, rounded up to whole limbs, and the two more limbs that `spread` reaches
    static constexpr usize LIMBS = (1074 + LIMB_BITS - 1) / LIMB_BITS + 2;

    u32 limbs[LIMBS] = {};
    usize len = 0;

public:
    // `numerator` over two to the power of `bits`. The numerator is below that power, `bits` is at most 1074.
    static auto from_ratio(u64 numerator, u32 bits) -> Fraction
    {
        auto res = Fraction{};
        res.len = (bits + LIMB_BITS - 1) / LIMB_BITS;

        // scale the denominator up to a whole number of limbs, so the digits come out as whole limbs
        const auto shift = u32(res.len * LIMB_BITS) - bits;
        detail::spread(res.limbs, numerator, shift);
        return res;
    }

    auto is_zero() const -> bool
    {
        for (auto i = usize{0}; i < len; ++i)
        {
            if (limbs[i] != 0)
            {
                return false;
            }
        }
        return true;
    }

    // Takes the next digit after the point off the front: ten times the fraction is the digit and a new fraction.
    auto next_digit() -> u32
    {
        auto carry = u64{0};
        for (auto i = usize{0}; i < len; ++i)
        {
            const auto cur = u64{limbs[i]} * 10 + carry;
            limbs[i] = u32(cur);
            carry = cur >> LIMB_BITS;
        }
        return u32(carry);
    }
};

enum class Cut
{
    // after so many digits from the first one that is not zero
    Significant,

    // after so many digits from the point
    Fixed,
};

static auto to_decimal(f64 val, Cut cut, usize count) -> Decimal
{
    ib::assert_(val >= 0.0 && !__builtin_isinf(val), "bench: {} has no decimal digits", val);
    count = cmp::min(count, Decimal::MAX_COUNT);
    if (cut == Cut::Significant)
    {
        count = cmp::max(count, usize{1});
    }

    auto res = Decimal{};

    if (val == 0.0)
    {
        for (auto i = usize{0}; i < count; ++i)
        {
            res.digits[res.len++] = '0';
        }
        res.point = cut == Cut::Significant ? 1 : 0;
        return res;
    }

    // the value is `mantissa` times two to the power of `exp2`
    constexpr auto MANTISSA_BITS = u32{52};
    constexpr auto EXP_MASK = u64{0x7FF};
    constexpr auto EXP_BIAS = i32{1075};

    const auto bits = __builtin_bit_cast(u64, val);
    const auto exp_bits = i32((bits >> MANTISSA_BITS) & EXP_MASK);
    const auto frac_bits = bits & ((u64{1} << MANTISSA_BITS) - 1);

    // a subnormal has no implicit leading bit, and the exponent of the smallest normal
    const auto mantissa = exp_bits == 0 ? frac_bits : (frac_bits | (u64{1} << MANTISSA_BITS));
    const auto exp2 = exp_bits == 0 ? 1 - EXP_BIAS : exp_bits - EXP_BIAS;

    auto integer = Integer{};
    auto fraction = Fraction{};
    if (exp2 >= 0)
    {
        integer = Integer::from_shifted(mantissa, u32(exp2));
    }
    else
    {
        // the low `below` bits of the mantissa are after the point
        const auto below = u32(-exp2);
        if (below < 64)
        {
            integer = Integer::from_u64(mantissa >> below);
            fraction = Fraction::from_ratio(mantissa & ((u64{1} << below) - 1), below);
        }
        else
        {
            fraction = Fraction::from_ratio(mantissa, below);
        }
    }

    char int_digits[Integer::MAX_DIGITS];
    const auto int_len = integer.write_digits(int_digits);

    // `guard` is the digit after the last one that is kept, `sticky` says whether anything but zeros follows it
    auto guard = u32{0};
    auto sticky = false;

    res.point = i32(int_len);
    if (cut == Cut::Significant && int_len > count)
    {
        // the cut is before the point
        for (auto i = usize{0}; i < count; ++i)
        {
            res.digits[res.len++] = int_digits[i];
        }
        guard = u32(int_digits[count] - '0');
        for (auto i = count + 1; i < int_len; ++i)
        {
            sticky = sticky || int_digits[i] != '0';
        }
        sticky = sticky || !fraction.is_zero();
    }
    else
    {
        for (auto i = usize{0}; i < int_len; ++i)
        {
            res.digits[res.len++] = int_digits[i];
        }

        auto wanted = int_len + count;
        if (cut == Cut::Significant)
        {
            wanted = count;
            if (int_len == 0)
            {
                // the zeros after the point do not count. The value is not zero, so a digit follows them.
                auto digit = fraction.next_digit();
                while (digit == 0)
                {
                    res.point -= 1;
                    digit = fraction.next_digit();
                }
                res.digits[res.len++] = char('0' + digit);
            }
        }

        while (res.len < wanted)
        {
            res.digits[res.len++] = char('0' + fraction.next_digit());
        }
        guard = fraction.next_digit();
        sticky = !fraction.is_zero();
    }

    // round to nearest, a tie to the even digit
    const auto last_is_odd = res.len != 0 && ((res.digits[res.len - 1] - '0') % 2) != 0;
    const auto round_up = guard > 5 || (guard == 5 && (sticky || last_is_odd));
    if (!round_up)
    {
        return res;
    }

    auto pos = res.len;
    while (pos != 0 && res.digits[pos - 1] == '9')
    {
        res.digits[pos - 1] = '0';
        pos -= 1;
    }
    if (pos != 0)
    {
        res.digits[pos - 1] = char(res.digits[pos - 1] + 1);
        return res;
    }

    // Every digit was a nine, or there was none: the value rounds up to a one with zeros behind it. A fixed cut
    // keeps its digits after the point and gains one before it, a significant cut keeps its count.
    if (cut == Cut::Fixed)
    {
        res.digits[res.len++] = '0';
    }
    res.digits[0] = '1';
    res.point += 1;
    return res;
}

auto decimal_significant(f64 val, usize count) -> Decimal
{
    return detail::to_decimal(val, Cut::Significant, count);
}

auto decimal_fixed(f64 val, usize count) -> Decimal
{
    return detail::to_decimal(val, Cut::Fixed, count);
}

}  // namespace ib::bench::detail
