// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/core/fmt.hpp"

#include "ib/core/num.hpp"

namespace ib::fmt
{

namespace detail
{

constexpr u32 MAX_PRECISION = 20U;

struct FixFloat
{
    u64 m_int;  // i32 part
    u64 m_flt;  // flt part
};

struct ExpFloat
{
    u64 m_base;  // fixed point value
    i32 m_iexp;  // exponent, the actual value is m_val * 10^(-m_exp)
};

auto exp10(i32 n) -> f64
{
    constexpr u32 TBL_LEN = 32U;
    constexpr f64 EXP_TBL[] = {
        1e0,
        1e1,
        1e2,
        1e3,
        1e4,
        1e5,
        1e6,
        1e7,
        1e8,
        1e9,
        1e10,
        1e11,
        1e12,
        1e13,
        1e14,
        1e15,
        1e16,
        1e17,
        1e18,
        1e19,
        1e20,
        1e21,
        1e22,
        1e23,
        1e24,
        1e25,
        1e26,
        1e27,
        1e28,
        1e29,
        1e30,
        1e31,
    };

    auto u = n < 0 ? u32(-n) : u32(n);
    if (u == 0)
    {
        return 1.0;
    }

    auto x = 1.0;
    for (; u >= TBL_LEN; u -= TBL_LEN)
    {
        x *= 1e32;
    }
    x *= EXP_TBL[u];

    if (n < 0)
    {
        x = 1.0 / x;
    }
    return x;
}

auto frexp10(f64 uflt, i32* exp)
{
    auto e2 = 0;
    static_cast<void>(__builtin_frexp(uflt, &e2));  // only the exponent is needed

    auto e10 = i32(e2 * 0.301029995663981195);

    // 10^e10 overflows for the exponent of a subnormal: scale such a value into the normal range first
    auto scaled = uflt;
    auto e10_scaled = e10;
    if (e10_scaled < -300)
    {
        scaled *= 1e300;
        e10_scaled += 300;
    }
    auto m10 = scaled / exp10(e10_scaled);

    // `e10` is an estimate. Truncating toward zero leaves it up to two decades too high for a negative
    // exponent (0.0089: -1 instead of -3), so the mantissa is brought into [1, 10) one decade at a time.
    while (m10 >= 10.0)
    {
        m10 /= 10.0;
        e10 += 1;
    }
    while (m10 < 1.0 && m10 != 0.0)
    {
        m10 *= 10.0;
        e10 -= 1;
    }

    *exp = e10;
    return m10;
}

auto prec_ratio(u32 precision) -> u64
{
    constexpr auto EXP_10 = u64(1e10);   // 1e10
    constexpr auto EXP_MAX = u64(1e19);  // 1e19
    constexpr u64 EXP_TBL[10] = {1U, 10U, 100U, 1000U, 10000U, 100000U, 1000000U, 10000000U, 100000000U, 1000000000U};

    if (precision < 10)
    {
        return EXP_TBL[precision];
    }
    if (precision < 20)
    {
        return EXP_10 * EXP_TBL[precision - 10];
    }
    return EXP_MAX;
}

auto build_fix(f64 uflt, u32 precision) -> FixFloat
{
    if (precision >= MAX_PRECISION)
    {
        precision = MAX_PRECISION - 1;
    }

    // 1000...
    const auto prec_ratio = detail::prec_ratio(precision);

    // extract integer part
    auto int_part = u64(uflt);
    auto flt_part = u64(__builtin_round((uflt - f64(int_part)) * f64(prec_ratio)));
    if (flt_part >= prec_ratio)
    {
        flt_part -= prec_ratio;
        int_part += 1;
    }

    // add 1000... to flt_part
    // to ensure it has leading zeros when converted to string
    flt_part += prec_ratio;

    return FixFloat{int_part, flt_part};
}

auto build_exp(f64 uflt, u32 precision) -> ExpFloat
{
    const auto prec_ratio = detail::prec_ratio(precision);

    auto exp_cnt = 0;
    auto flt_val = frexp10(uflt, &exp_cnt);

    auto int_part = u64(__builtin_round(flt_val * f64(prec_ratio)));
    if (int_part / 10 >= prec_ratio)
    {
        int_part /= 10;
        exp_cnt += 1;
    }

    return ExpFloat{u64(int_part), exp_cnt};
}

struct RevBuf
{
    static constexpr usize BUF_SIZE = 128;

    char m_buf[BUF_SIZE];
    usize m_pos = BUF_SIZE;

public:
    auto as_str() const -> Str { return Str{m_buf + m_pos, BUF_SIZE - m_pos}; }

    auto write_u64(u64 uval, char type = 0) -> Str
    {
        switch (type)
        {
            default:
                this->push_dec(uval);
                break;
            case 'B':
            case 'b':
                this->push_bin<2>(uval);
                break;
            case 'O':
            case 'o':
                this->push_bin<8>(uval);
                break;
            case 'X':
            case 'x':
                this->push_bin<16>(uval, type);
                break;
        }
        return this->as_str();
    }

    auto write_ptr(usize uval, char type) -> Str
    {
        constexpr u32 MIN_LEN = 12;
        const auto upcase = 'A' <= type && type <= 'Z';

        this->push_bin<16>(uval, type);
        while (BUF_SIZE - m_pos < MIN_LEN)
        {
            this->push('0');
        }
        this->push(upcase ? 'X' : 'x');
        this->push('0');
        return this->as_str();
    }

    auto write_flt(f64 val, u32 precision, char type) -> Str
    {
        constexpr auto MAX_UVAL = f64(num::Int<u64>::MAX);

        if (__builtin_isnan(val))
        {
            return "NaN";
        }
        if (__builtin_isinf(val))
        {
            return val > 0 ? Str{"inf"} : Str{"-inf"};
        }

        if (precision > MAX_PRECISION)
        {
            precision = MAX_PRECISION;
        }

        const auto uval = __builtin_fabs(val);
        const auto upcase = chr::is_upcase(type);
        if (const auto use_exp = type == 'e' || type == 'E' || uval >= MAX_UVAL; use_exp)
        {
            const auto [base, iexp] = build_exp(uval, precision);
            this->write_exp(base, iexp, upcase);
        }
        else
        {
            const auto [int_part, flt_part] = build_fix(uval, precision);
            this->write_fix(int_part, flt_part);
        }
        if (val < 0)
        {
            this->push('-');
        }
        return this->as_str();
    }

    void write_fix(u64 int_part, u64 flt_part)
    {
        if (flt_part >= 10)
        {
            this->push_dec(flt_part);
            m_buf[m_pos] = '.';
        }
        this->push_dec(int_part);
    }

    void write_exp(u64 base, i32 exp, bool upcase)
    {
        const auto uexp = exp < 0 ? u32(-exp) : u32(exp);
        this->push_dec(uexp);
        if (uexp < 10)
        {
            this->push('0');
        }
        this->push(exp < 0 ? '-' : '+');

        this->push(upcase ? 'E' : 'e');
        this->push_dec(base);

        if (base >= 10)
        {
            // 12e3 -> 1.2e3
            const auto c = m_buf[m_pos];
            m_buf[m_pos] = '.';
            this->push(c);
        }
    }

private:
    void push(char c)
    {
        if (m_pos == 0)
        {
            return;
        }
        m_buf[--m_pos] = c;
    }

    void push_dec(u64 val)
    {
        static const char DIGITS_1[] = "0123456789";
        static const char DIGITS_2[] = "0001020304050607080910111213141516171819"
                                       "2021222324252627282930313233343536373839"
                                       "4041424344454647484950515253545556575859"
                                       "6061626364656667686970717273747576777879"
                                       "8081828384858687888990919293949596979899";

        // write digits
        auto uval = val > 0 ? val : 0 - val;
        for (; uval >= 100; uval /= 100)
        {
            const auto n = uval % 100 * 2;
            this->push(DIGITS_2[n + 1]);
            this->push(DIGITS_2[n + 0]);
        }
        if (uval >= 10)
        {
            const auto n = uval % 100 * 2;
            this->push(DIGITS_2[n + 1]);
            this->push(DIGITS_2[n + 0]);
        }
        else
        {
            this->push(DIGITS_1[uval]);
        }
    }

    template <u32 RADIX>
    void push_bin(u64 val, char type = 0)
    {
        static_assert((RADIX & (RADIX - 1)) == 0, "radix must be power of 2");
        constexpr auto MASK = RADIX - 1;

        const auto digits_upper = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        const auto digits_lower = "0123456789abcdefghijklmnopqrstuvwxyz";

        // write digits
        const auto upcase = 'A' <= type && type <= 'Z';
        const auto digits = upcase ? digits_upper : digits_lower;
        if (auto uval = val > 0 ? val : 0 - val; uval == 0)
        {
            this->push('0');
        }
        else
        {
            for (; uval != 0; uval /= RADIX)
            {
                this->push(digits[uval & MASK]);
            }
        }

        // write sign
        if constexpr (trait::sint_<decltype(val)>)
        {
            if (val < 0)
            {
                this->push('-');
            }
        }
    }
};

}  // namespace detail

auto Spec::sign(bool is_neg) const -> str::Str
{
    if (is_neg)
    {
        return "-";
    }

    switch (m_sign)
    {
        case '+':
            return "+";
        case '-':
            return " ";
        default:
            return "";
    }
}

auto Spec::prefix() const -> str::Str
{
    if (m_alt != '#')
    {
        return "";
    }

    switch (m_type)
    {
        case 'O':
        case 'o':
            return "0";
        case 'B':
            return "0B";
        case 'b':
            return "0b";
        case 'X':
            return "0X";
        case 'x':
            return "0x";
        case 'P':
            return "0X";
        case 'p':
            return "0x";
        default:
            return "";
    }
}

auto Buf::as_str() const -> Str
{
    const auto len = cmp::min(m_len, m_buf.m_len);
    return Str{m_buf.m_ptr, len};
}

void Buf::truncate(usize new_len)
{
    m_len = cmp::min(new_len, m_buf.m_len);
}

void Buf::write_str(Str s)
{
    if (m_len >= m_buf.m_len || s.m_len == 0)
    {
        return;
    }
    const auto n = cmp::min(s.m_len, m_buf.m_len - m_len);
    ptr::copy_nonoverlapping(s.m_ptr, m_buf.m_ptr + m_len, n);
    m_len += n;
}

void Debug::fmt(bool val, Formatter& f)
{
    f.write_str(val ? Str{"true"} : Str{"false"});
}

void Debug::fmt(char val, Formatter& f)
{
    f.write_char(val);
}

void Debug::fmt(char16_t val, Formatter& f)
{
    u8 buf[4] = {};

    const auto v = chr::encode_utf8(buf, val);
    f.write_str(Str::from_utf8(v));
}

void Debug::fmt(char32_t val, Formatter& f)
{
    u8 buf[4] = {};

    const auto v = chr::encode_utf8(buf, val);
    f.write_str(Str::from_utf8(v));
}

void Debug::fmt(u32 val, Formatter& f)
{
    auto buf = detail::RevBuf{};
    const auto s = buf.write_u64(val, f.type());
    f.pad_num(false, s);
}

void Debug::fmt(u64 val, Formatter& f)
{
    auto buf = detail::RevBuf{};
    const auto s = buf.write_u64(val, f.type());
    f.pad_num(false, s);
}

void Debug::fmt(i32 val, Formatter& f)
{
    const auto uval = num::unsigned_abs(val);

    auto buf = detail::RevBuf{};
    const auto s = buf.write_u64(uval, f.type());
    f.pad_num(val < 0, s);
}

void Debug::fmt(i64 val, Formatter& f)
{
    const auto uval = num::unsigned_abs(val);

    auto buf = detail::RevBuf{};
    const auto s = buf.write_u64(uval, f.type());
    f.pad_num(val < 0, s);
}

void Debug::fmt(f32 val, Formatter& f)
{
    constexpr u32 DEFAULT_PRECISION = 4U;
    const auto prec = f.precision().unwrap_or(DEFAULT_PRECISION);

    const auto uval = val < 0 ? -val : val;
    auto buf = detail::RevBuf{};
    const auto s = buf.write_flt(uval, prec, f.type());
    f.pad_num(val < 0, s);
}

void Debug::fmt(f64 val, Formatter& f)
{
    constexpr u32 DEFAULT_PRECISION = 6U;
    const auto prec = f.precision().unwrap_or(DEFAULT_PRECISION);

    const auto uval = val < 0 ? -val : val;

    auto buf = detail::RevBuf{};
    const auto s = buf.write_flt(uval, prec, f.type());
    f.pad_num(val < 0, s);
}

void Debug::fmt([[maybe_unused]] decltype(nullptr) val, Formatter& f)
{
    f.write_str("nullptr");
}

void Debug::fmt(const void* IB_NULLABLE val, Formatter& f)
{
    const auto type = f.type();
    const auto uval = __builtin_bit_cast(usize, val);

    auto buf = detail::RevBuf{};
    const auto s = buf.write_ptr(uval, type);
    f.write_str(s);
}

void Debug::fmt(const char* IB_NULLABLE val, Formatter& f)
{
    const auto s = Str::from_cstr(val);
    s.fmt(f);
}

auto Formatter::spec() const -> Spec
{
    return m_spec;
}

auto Formatter::type() const -> char
{
    return m_spec.m_type;
}

auto Formatter::width() const -> Option<u32>
{
    if (!m_spec.m_width)
    {
        return {};
    }
    return m_spec.m_width;
}

auto Formatter::precision() const -> Option<u32>
{
    if (!m_spec.m_point)
    {
        return {};
    }
    return m_spec.m_precision;
}

auto Formatter::depth() const -> u32
{
    return m_depth;
}

auto Formatter::write_str(Str s) -> Formatter&
{
    if (s.m_len != 0)
    {
        m_out.write_str(s);
    }
    return *this;
}

auto Formatter::write_char(char c) -> Formatter&
{
    m_out.write_str({&c, 1});
    return *this;
}

auto Formatter::write_pad(char c, usize n) -> Formatter&
{
    constexpr u32 BUF_LEN = 16;
    char buf[BUF_LEN] = {c, c, c, c, c, c, c, c, c, c, c, c, c, c, c, c};

    for (auto rem = n; rem > 0;)
    {
        const auto chunk = rem < BUF_LEN ? rem : BUF_LEN;
        this->write_str({buf, chunk});
        rem -= chunk;
    }
    return *this;
}

void Formatter::pad(Str s)
{
    const auto pad_len = m_spec.m_width < s.m_len ? 0 : m_spec.m_width - s.m_len;
    const auto pad_chr = m_spec.fill();

    switch (m_spec.m_align)
    {
        default:
        case '<':
            this->write_str(s);
            this->write_pad(pad_chr, pad_len);
            break;
        case '>':
            this->write_pad(pad_chr, pad_len);
            this->write_str(s);
            break;
        case '=':
        case '^':
            this->write_pad(pad_chr, (pad_len + 0) / 2);
            this->write_str(s);
            this->write_pad(pad_chr, (pad_len + 1) / 2);
            break;
    }
}

void Formatter::pad_num(bool is_neg, Str body)
{
    const auto pad_len = m_spec.m_width < body.m_len ? 0 : m_spec.m_width - body.m_len;
    const auto pad_chr = m_spec.fill(m_spec.m_alt ? '0' : ' ');

    const auto sign = m_spec.sign(is_neg);
    const auto prefix = m_spec.prefix();
    const auto align = m_spec.align(pad_chr == '0' ? '=' : '>');

    switch (align)
    {
        default:
        case '>':
            this->write_pad(pad_chr, pad_len);
            this->write_str(sign);
            this->write_str(prefix);
            this->write_str(body);
            break;
        case '<':
            this->write_str(sign);
            this->write_str(prefix);
            this->write_str(body);
            this->write_pad(pad_chr, pad_len);
            break;
        case '=':
            this->write_str(sign);
            this->write_str(prefix);
            this->write_pad(pad_chr, pad_len);
            this->write_str(body);
            break;
        case '^':
            this->write_pad(pad_chr, (pad_len + 0) / 2);
            this->write_str(sign);
            this->write_str(prefix);
            this->write_str(body);
            this->write_pad(pad_chr, (pad_len + 1) / 2);
    }
}

auto Formatter::debug_list() -> DebugList
{
    return DebugList{*this};
}

auto Formatter::debug_set() -> DebugSet
{
    return DebugSet{*this};
}

auto Formatter::debug_map() -> DebugMap
{
    return DebugMap{*this};
}

auto Formatter::debug_tuple(Str name) -> DebugTuple
{
    this->write_str(name);
    return DebugTuple{*this};
}

auto Formatter::debug_struct(Str name) -> DebugStruct
{
    this->write_str(name);
    return DebugStruct{*this};
}

auto Formatter::Block::item(Str begin) -> Formatter&
{
    const auto is_pretty = m_fmt.m_spec.m_alt == '#';

    if (m_fields == 0)
    {
        m_fmt.write_str(begin);

        if (is_pretty)
        {
            m_fmt.m_depth += 1;
        }
    }

    if (is_pretty)
    {
        if (m_fields == 0)
        {
            m_fmt.write_str("\n");
        }
        else
        {
            m_fmt.write_str(",\n");
        }
        this->indent();
    }
    else
    {
        if (m_fields != 0)
        {
            m_fmt.write_str(", ");
        }
    }

    m_fields += 1;

    return m_fmt;
}

void Formatter::Block::indent()
{
    constexpr u32 TAB_SIZE = 2U;
    const auto indent_len = m_fmt.m_depth * TAB_SIZE;
    m_fmt.write_pad(' ', indent_len);
}

void Formatter::Block::finish(Str begin, Str end)
{
    const auto is_pretty = m_fmt.m_spec.m_alt == '#';

    if (const auto has_fields = m_fields > 0; has_fields)
    {
        if (is_pretty)
        {
            m_fmt.m_depth -= 1;
            m_fmt.write_str("\n");
            this->indent();
        }
    }
    else
    {
        m_fmt.write_str(begin);
    }

    m_fmt.write_str(end);
}

auto DebugMap::key(Str key) -> DebugMap&
{
    auto& fmter = m_blk.item("{");
    fmter.write_str("\"");
    fmter.write_str(key);
    fmter.write_str("\": ");
    return *this;
}

auto DebugStruct::key(Str key) -> DebugStruct&
{
    auto& fmter = m_blk.item("{");
    fmter.write_str(key);
    fmter.write_str(": ");
    return *this;
}

}  // namespace ib::fmt
