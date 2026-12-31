// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/core/flt.hpp"

#include "ib/core/cmp.hpp"
#include "ib/core/fmt.hpp"
#include "ib/core/num.hpp"

namespace ib::flt
{

namespace
{

struct U128
{
    u64 m_hi;
    u64 m_lo;
};

constexpr i32 POW10_MIN = -342;
constexpr i32 POW10_MAX = 324;

// the 128 most significant bits of 10^k, rounded up for negative powers and down for the others
constexpr U128 POW10_TBL[] = {
#include "ib/core/flt_pow10.inc"
};
static_assert(sizeof(POW10_TBL) / sizeof(U128) == usize(POW10_MAX - POW10_MIN + 1));

template <typename T>
struct Format;

template <>
struct Format<f64>
{
    using Bits = u64;
    static constexpr i32 MANT_BITS = 52;
    static constexpr i32 MIN_EXP = -1023;
    static constexpr i32 INF_EXP = 0x7FF;
    // the powers of ten for which a product can be exactly halfway between two floats
    static constexpr i32 MIN_TIE_POW = -4;
    static constexpr i32 MAX_TIE_POW = 23;
};

template <>
struct Format<f32>
{
    using Bits = u32;
    static constexpr i32 MANT_BITS = 23;
    static constexpr i32 MIN_EXP = -127;
    static constexpr i32 INF_EXP = 0xFF;
    static constexpr i32 MIN_TIE_POW = -17;
    static constexpr i32 MAX_TIE_POW = 10;
};

auto mul_64x64(u64 a, u64 b) -> U128
{
    const auto a_lo = a & 0xFFFFFFFFU;
    const auto a_hi = a >> 32;
    const auto b_lo = b & 0xFFFFFFFFU;
    const auto b_hi = b >> 32;

    const auto ll = a_lo * b_lo;
    const auto lh = a_lo * b_hi;
    const auto hl = a_hi * b_lo;
    const auto hh = a_hi * b_hi;

    const auto mid = (ll >> 32) + (lh & 0xFFFFFFFFU) + (hl & 0xFFFFFFFFU);
    return {hh + (lh >> 32) + (hl >> 32) + (mid >> 32), (mid << 32) | (ll & 0xFFFFFFFFU)};
}

auto leading_zeros(u64 val) -> i32
{
    auto res = 0;
    for (auto step = 32; step != 0; step /= 2)
    {
        if ((val >> (64 - step)) == 0)
        {
            val <<= step;
            res += step;
        }
    }
    return res;
}

// MARK: format

/// the 128 most significant bits of 10^k, rounded up
auto pow10_ceil(i32 k) -> U128
{
    auto res = POW10_TBL[k - POW10_MIN];
    // 5^55 is the largest power of five that fits into 128 bits
    if (k > 55)
    {
        res.m_lo += 1;
        res.m_hi += res.m_lo == 0 ? 1 : 0;
    }
    return res;
}

/// `g * cp / 2^128`, the lowest bit is set if the result is inexact
auto round_to_odd(U128 g, u64 cp) -> u64
{
    const auto x = mul_64x64(g.m_lo, cp);
    const auto y = mul_64x64(g.m_hi, cp);

    const auto lo = y.m_lo + x.m_hi;
    const auto hi = y.m_hi + (lo < y.m_lo ? 1 : 0);
    return hi | (lo > 1 ? 1 : 0);
}

// Schubfach: Raffaello Giulietti, "The Schubfach way to render doubles"
auto schubfach(u64 c, i32 q, bool is_lower_closer) -> Decimal
{
    const auto is_even = c % 2 == 0;

    const auto cb_l = 4 * c - 2 + (is_lower_closer ? 1 : 0);
    const auto cb = 4 * c;
    const auto cb_r = 4 * c + 2;

    // floor(log10(2^q)), floor(log10(3/4 * 2^q)) if the lower neighbor is closer
    const auto k = (q * 1262611 - (is_lower_closer ? 524031 : 0)) >> 22;
    // floor(log2(10^-k))
    const auto h = q + ((-k * 1741647) >> 19) + 1;

    const auto g = pow10_ceil(-k);
    const auto vb_l = round_to_odd(g, cb_l << h);
    const auto vb = round_to_odd(g, cb << h);
    const auto vb_r = round_to_odd(g, cb_r << h);

    const auto lower = vb_l + (is_even ? 0 : 1);
    const auto upper = vb_r - (is_even ? 0 : 1);

    const auto s = vb / 4;
    if (s >= 10)
    {
        // one digit less
        const auto sp = s / 10;
        const auto down_inside = lower <= 40 * sp;
        const auto up_inside = 40 * sp + 40 <= upper;
        if (down_inside != up_inside)
        {
            return {sp + (up_inside ? 1 : 0), k + 1};
        }
    }

    const auto down_inside = lower <= 4 * s;
    const auto up_inside = 4 * s + 4 <= upper;
    if (down_inside != up_inside)
    {
        return {s + (up_inside ? 1 : 0), k};
    }

    const auto mid = 4 * s + 2;
    // a tie is rounded up like in Rust, and not to the even digit
    const auto round_up = vb >= mid;
    return {s + (round_up ? 1 : 0), k};
}

// MARK: parse

template <typename T>
struct Biased
{
    using Bits = typename Format<T>::Bits;
    static constexpr auto INF = Bits(Bits(Format<T>::INF_EXP) << Format<T>::MANT_BITS);
};

struct Approx
{
    u64 m_bits;
    bool m_exact;
};

/// Eisel-Lemire: the bits of the float closest to `w * 10^q`
template <typename T>
auto eisel_lemire(u64 w, i64 q) -> Approx
{
    using Fmt = Format<T>;
    constexpr auto SHIFT = 64 - Fmt::MANT_BITS - 3;
    constexpr auto HIDDEN_BIT = u64{1} << Fmt::MANT_BITS;

    if (w == 0 || q < POW10_MIN)
    {
        return {0, true};
    }
    if (q > 308)
    {
        return {Biased<T>::INF, true};
    }

    const auto exp10 = i32(q);
    const auto lz = leading_zeros(w);
    w <<= lz;

    constexpr auto PRECISION_MASK = ~u64{0} >> (Fmt::MANT_BITS + 3);
    const auto g = POW10_TBL[exp10 - POW10_MIN];
    auto product = mul_64x64(w, g.m_hi);
    if ((product.m_hi & PRECISION_MASK) == PRECISION_MASK)
    {
        const auto second = mul_64x64(w, g.m_lo);
        product.m_lo += second.m_hi;
        product.m_hi += product.m_lo < second.m_hi ? 1 : 0;
    }
    // the truncated power may hide a carry
    const auto is_exact = product.m_lo != ~u64{0} || (exp10 >= -27 && exp10 <= 55);

    const auto upper_bit = i32(product.m_hi >> 63);
    auto mant = product.m_hi >> (upper_bit + SHIFT);
    // floor(log2(10^q)) + 63
    auto exp2 = ((exp10 * 217706) >> 16) + 63 + upper_bit - lz - Fmt::MIN_EXP;

    if (exp2 <= 0)
    {
        // subnormal
        if (-exp2 + 1 >= 64)
        {
            return {0, is_exact};
        }
        mant >>= -exp2 + 1;
        mant += mant & 1;
        mant >>= 1;
        // rounding up to the smallest normal sets the exponent's lowest bit by itself
        return {mant, is_exact};
    }

    // exactly halfway: ties to even
    if (product.m_lo <= 1 && exp10 >= Fmt::MIN_TIE_POW && exp10 <= Fmt::MAX_TIE_POW && (mant & 3) == 1 &&
        (mant << (upper_bit + SHIFT)) == product.m_hi)
    {
        mant &= ~u64{1};
    }

    mant += mant & 1;
    mant >>= 1;
    if (mant >= 2 * HIDDEN_BIT)
    {
        mant = HIDDEN_BIT;
        exp2 += 1;
    }
    if (exp2 >= Fmt::INF_EXP)
    {
        return {Biased<T>::INF, is_exact};
    }
    return {(mant & ~HIDDEN_BIT) | (u64(exp2) << Fmt::MANT_BITS), is_exact};
}

/// an unsigned integer that is large enough for every product `slow_path` compares
class BigUint
{
    static constexpr u32 MAX_WORDS = 256;
    u32 m_words[MAX_WORDS];
    u32 m_len = 0;

public:
    explicit BigUint(u64 val)
    {
        for (; val != 0; val >>= 32)
        {
            m_words[m_len++] = u32(val);
        }
    }

    void mul_add(u32 mul, u32 add)
    {
        auto carry = u64{add};
        for (auto i = 0U; i < m_len; ++i)
        {
            const auto x = u64{m_words[i]} * mul + carry;
            m_words[i] = u32(x);
            carry = x >> 32;
        }
        if (carry != 0)
        {
            this->push(u32(carry));
        }
    }

    void mul_pow5(u32 n)
    {
        constexpr u32 POW5_13 = 1220703125U;
        for (; n >= 13; n -= 13)
        {
            this->mul_add(POW5_13, 0);
        }
        for (; n != 0; --n)
        {
            this->mul_add(5, 0);
        }
    }

    void mul_pow2(u32 n)
    {
        this->mul_add(1U << (n % 32), 0);

        const auto words = n / 32;
        if (m_len == 0 || words == 0)
        {
            return;
        }
        ib::assert_(m_len + words <= MAX_WORDS, "flt::BigUint: overflow");
        for (auto i = m_len; i != 0; --i)
        {
            m_words[i - 1 + words] = m_words[i - 1];
        }
        for (auto i = 0U; i < words; ++i)
        {
            m_words[i] = 0;
        }
        m_len += words;
    }

    auto cmp(const BigUint& other) const -> i32
    {
        if (m_len != other.m_len)
        {
            return m_len < other.m_len ? -1 : 1;
        }
        for (auto i = m_len; i != 0; --i)
        {
            const auto a = m_words[i - 1];
            const auto b = other.m_words[i - 1];
            if (a != b)
            {
                return a < b ? -1 : 1;
            }
        }
        return 0;
    }

private:
    void push(u32 word)
    {
        ib::assert_(m_len < MAX_WORDS, "flt::BigUint: overflow");
        m_words[m_len++] = word;
    }
};

auto is_digit(char c) -> bool
{
    return '0' <= c && c <= '9';
}

/// a decimal number, split into its digits (with the point in between) and its exponent
struct Number
{
    Str m_digits;          // from the first non-zero digit on
    i64 m_exp = 0;         // the exponent of the last digit in `m_mant`
    u64 m_mant = 0;        // the first digits, up to `MAX_MANT_DIGITS`
    u32 m_mant_len = 0;    // the number of digits in `m_mant`
    bool m_trunc = false;  // are there non-zero digits that are not in `m_mant`

    static constexpr u32 MAX_MANT_DIGITS = 19;
};

/// compares the number with the point halfway between the float `bits` and the next one
template <typename T>
auto cmp_halfway(const Number& num, u64 bits) -> i32
{
    using Fmt = Format<T>;
    constexpr auto HIDDEN_BIT = u64{1} << Fmt::MANT_BITS;
    // a halfway point has at most 767 significant digits, whatever follows only matters if it is not zero
    constexpr u32 MAX_DIGITS = 800;

    auto lhs = BigUint{0};
    auto digits = 0U;
    auto is_tail = false;
    // the digits are appended nine at a time
    auto chunk = 0U;
    auto chunk_mul = 1U;
    for (const auto c : num.m_digits.as_bytes())
    {
        if (c == '.')
        {
            continue;
        }
        if (digits == MAX_DIGITS)
        {
            is_tail = is_tail || c != '0';
            continue;
        }
        chunk = chunk * 10 + (c - U'0');
        chunk_mul *= 10;
        digits += 1;
        if (chunk_mul == 1000000000U)
        {
            lhs.mul_add(chunk_mul, chunk);
            chunk = 0;
            chunk_mul = 1;
        }
    }
    lhs.mul_add(chunk_mul, chunk);
    auto exp10 = num.m_exp + i64{num.m_mant_len} - i64{digits};
    if (is_tail)
    {
        lhs.mul_add(10, 1);
        exp10 -= 1;
    }

    const auto biased_exp = i32(bits >> Fmt::MANT_BITS);
    const auto frac = bits & (HIDDEN_BIT - 1);
    const auto mant = biased_exp == 0 ? frac : frac | HIDDEN_BIT;
    // one bit more than the float has, for the half
    const auto exp2 = cmp::max(biased_exp, 1) + Fmt::MIN_EXP - Fmt::MANT_BITS - 1;
    auto rhs = BigUint{2 * mant + 1};

    exp10 >= 0 ? lhs.mul_pow5(u32(exp10)) : rhs.mul_pow5(u32(-exp10));
    const auto shift = i32(exp10) - exp2;
    shift >= 0 ? lhs.mul_pow2(u32(shift)) : rhs.mul_pow2(u32(-shift));
    return lhs.cmp(rhs);
}

/// moves an approximation to the correctly rounded float
template <typename T>
auto slow_path(const Number& num, u64 bits) -> u64
{
    while (bits < Biased<T>::INF)
    {
        const auto ord = cmp_halfway<T>(num, bits);
        if (ord < 0 || (ord == 0 && bits % 2 == 0))
        {
            break;
        }
        bits += 1;
    }
    while (bits > 0)
    {
        const auto ord = cmp_halfway<T>(num, bits - 1);
        if (ord > 0 || (ord == 0 && bits % 2 == 0))
        {
            break;
        }
        bits -= 1;
    }
    return bits;
}

template <typename T>
auto number_to_bits(const Number& num) -> u64
{
    const auto approx = eisel_lemire<T>(num.m_mant, num.m_exp);
    if (approx.m_exact)
    {
        if (!num.m_trunc)
        {
            return approx.m_bits;
        }
        // the number is somewhere between two mantissas: done if both round to the same float
        if (const auto next = eisel_lemire<T>(num.m_mant + 1, num.m_exp); next.m_exact && next.m_bits == approx.m_bits)
        {
            return approx.m_bits;
        }
    }
    return slow_path<T>(num, approx.m_bits);
}

/// reads `digits[.digits][e[+-]digits]`
auto read_number(Str s) -> Option<Number>
{
    // beyond the exponent of any text that fits into the memory
    constexpr auto MAX_EXP = i64{1} << 60;

    const auto p = s.ptr();
    const auto len = s.len();
    auto res = Number{};
    auto idx = usize{0};
    auto start = len;
    auto end = usize{0};

    const auto read_digits = [&](bool is_frac) -> usize
    {
        const auto begin = idx;
        for (; idx < len && is_digit(p[idx]); ++idx)
        {
            const auto digit = u64(p[idx] - '0');
            const auto is_leading_zero = digit == 0 && res.m_mant_len == 0;
            if (is_leading_zero || res.m_mant_len < Number::MAX_MANT_DIGITS)
            {
                if (!is_leading_zero)
                {
                    start = cmp::min(start, idx);
                    res.m_mant = res.m_mant * 10 + digit;
                    res.m_mant_len += 1;
                }
                res.m_exp -= is_frac ? 1 : 0;
            }
            else
            {
                res.m_trunc = res.m_trunc || digit != 0;
                res.m_exp += is_frac ? 0 : 1;
            }
        }
        end = idx;
        return idx - begin;
    };

    if (read_digits(false) == 0)
    {
        return {};
    }
    if (idx < len && p[idx] == '.')
    {
        idx += 1;
        read_digits(true);
    }
    if (start < end)
    {
        res.m_digits = Str{p + start, end - start};
    }

    if (idx < len && (p[idx] == 'e' || p[idx] == 'E'))
    {
        idx += 1;
        auto is_neg = false;
        if (idx < len && (p[idx] == '+' || p[idx] == '-'))
        {
            is_neg = p[idx] == '-';
            idx += 1;
        }
        const auto begin = idx;
        auto exp = i64{0};
        for (; idx < len && is_digit(p[idx]); ++idx)
        {
            exp = exp < MAX_EXP / 16 ? exp * 10 + (p[idx] - '0') : exp;
        }
        if (idx == begin)
        {
            return {};
        }
        res.m_exp += is_neg ? -exp : exp;
    }

    if (idx != len)
    {
        return {};
    }
    return res;
}

}  // namespace

template <trait::flt_ T>
auto to_shortest(T val) -> Decimal
{
    using Fmt = Format<T>;
    constexpr auto HIDDEN_BIT = u64{1} << Fmt::MANT_BITS;

    // not in braces, MSVC does not parse the cast there
    const u64 bits = __builtin_bit_cast(typename Fmt::Bits, val);
    const auto frac = bits & (HIDDEN_BIT - 1);
    const auto biased_exp = i32(bits >> Fmt::MANT_BITS) & Fmt::INF_EXP;
    ib::assert_(biased_exp != Fmt::INF_EXP, "flt::to_shortest: not a finite number");

    if (biased_exp == 0 && frac == 0)
    {
        return {0, 0};
    }

    const auto mant = biased_exp == 0 ? frac : frac | HIDDEN_BIT;
    const auto exp2 = cmp::max(biased_exp, 1) + Fmt::MIN_EXP - Fmt::MANT_BITS;
    auto res = schubfach(mant, exp2, frac == 0 && biased_exp > 1);
    while (res.m_digits % 10 == 0)
    {
        res.m_digits /= 10;
        res.m_exp += 1;
    }
    return res;
}

template <trait::flt_ T>
auto parse(Str s) -> Option<T>
{
    using Bits = typename Format<T>::Bits;
    constexpr auto SIGN_BIT = Bits(Bits{1} << (sizeof(T) * 8 - 1));
    constexpr auto QUIET_NAN = Bits(Biased<T>::INF | (Bits{1} << (Format<T>::MANT_BITS - 1)));

    if (s.is_empty())
    {
        return {};
    }

    const auto is_neg = s[0] == '-';
    if (is_neg || s[0] == '+')
    {
        s = Str{s.ptr() + 1, s.len() - 1};
    }

    auto bits = Bits{0};
    if (s == "inf")
    {
        bits = Biased<T>::INF;
    }
    else if (s == "nan")
    {
        bits = QUIET_NAN;
    }
    else
    {
        const auto num = read_number(s);
        if (!num)
        {
            return {};
        }
        bits = Bits(number_to_bits<T>(*num));
    }
    return __builtin_bit_cast(T, Bits(is_neg ? bits | SIGN_BIT : bits));
}

template auto to_shortest(f32) -> Decimal;
template auto to_shortest(f64) -> Decimal;

template auto parse<f32>(Str) -> Option<f32>;
template auto parse<f64>(Str) -> Option<f64>;

Shortest::Shortest(f32 val)
{
    this->init(val);
}

Shortest::Shortest(f64 val)
{
    this->init(val);
}

void Shortest::push_str(Str s)
{
    ptr::copy_nonoverlapping(s.ptr(), m_buf + m_len, s.len());
    m_len += s.len();
}

void Shortest::init(trait::flt_ auto val)
{
    if (__builtin_isnan(val))
    {
        return this->push_str("NaN");
    }
    if (__builtin_signbit(val))
    {
        this->push('-');
    }
    if (__builtin_isinf(val))
    {
        return this->push_str("inf");
    }

    const auto [digits, exp] = flt::to_shortest(val);

    char rev[20];
    auto cnt = 0;
    for (auto x = digits; x != 0 || cnt == 0; x /= 10)
    {
        rev[cnt++] = char('0' + x % 10);
    }

    // the number of digits in front of the point
    const auto int_len = cnt + exp;
    if (int_len <= 0)
    {
        this->push_str("0.");
        for (auto i = int_len; i < 0; ++i)
        {
            this->push('0');
        }
    }
    for (auto i = 0; i < cnt; ++i)
    {
        if (i != 0 && i == int_len)
        {
            this->push('.');
        }
        this->push(rev[cnt - 1 - i]);
    }
    for (auto i = cnt; i < int_len; ++i)
    {
        this->push('0');
    }
}

}  // namespace ib::flt
