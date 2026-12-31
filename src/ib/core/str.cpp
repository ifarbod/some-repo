// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/core/str.hpp"

#include "ib/core/cmp.hpp"
#include "ib/core/flt.hpp"
#include "ib/core/fmt.hpp"
#include "ib/core/hash.hpp"

namespace ib::str
{

auto Str::trim_start() const -> Str
{
    const auto is_space = [](char c) { return c == ' ' || ('\x09' <= c && c <= '\x0d'); };
    return this->trim_start_matches(is_space);
}

auto Str::trim_end() const -> Str
{
    const auto is_space = [](char c) { return c == ' ' || ('\x09' <= c && c <= '\x0d'); };
    return this->trim_end_matches(is_space);
}

auto Str::trim() const -> Str
{
    const auto is_space = [](char c) { return c == ' ' || ('\x09' <= c && c <= '\x0d'); };
    return this->trim_matches(is_space);
}

void Str::fmt(fmt::Formatter& f) const
{
    const auto type = f.type();
    if (type == 's' || type == '?')
    {
        f.write_char('"');
        f.write_str(*this);
        f.write_char('"');
    }
    else
    {
        f.pad(*this);
    }
}

auto CharSearcher::next() -> SearchStep
{
    if (m_finger >= m_haystack.m_len)
    {
        return {SearchStep::Done};
    }

    const auto ch = m_haystack[m_finger];
    m_finger++;
    if (ch == m_needle)
    {
        return {SearchStep::Match, {m_finger - 1, m_finger}};
    }
    else
    {
        return {SearchStep::Reject, {m_finger - 1, m_finger}};
    }
}

auto CharSearcher::next_back() -> SearchStep
{
    if (m_finger_back == 0)
    {
        return {SearchStep::Done};
    }

    const auto ch = m_haystack[m_finger_back - 1];
    if (ch == m_needle)
    {
        m_finger_back -= 1;
        return {SearchStep::Match, {m_finger_back, m_finger_back + 1}};
    }
    else
    {
        m_finger_back -= 1;
        return {SearchStep::Reject, {m_finger_back, m_finger_back + 1}};
    }
}

auto StrSearcher::next() -> SearchStep
{
    if (m_finger >= m_haystack.m_len)
    {
        return {SearchStep::Done};
    }

    if (m_needle.m_len == 0)
    {
        return {SearchStep::Match, {m_finger, m_finger}};
    }

    if (m_finger + m_needle.m_len > m_haystack.m_len)
    {
        const auto old_finger = m_finger;
        m_finger = m_haystack.m_len;
        return {SearchStep::Reject, {old_finger, m_finger}};
    }

    const auto va = Slice{m_haystack.m_ptr + m_finger, m_needle.m_len};
    if (const auto vb = Slice{m_needle.m_ptr, m_needle.m_len}; va != vb)
    {
        m_finger += 1;
        return {SearchStep::Reject, {m_finger - 1, m_finger}};
    }

    m_finger += m_needle.m_len;
    return {SearchStep::Match, {m_finger - m_needle.m_len, m_finger}};
}

auto StrSearcher::next_back() -> SearchStep
{
    if (m_finger_back == 0)
    {
        return {SearchStep::Done};
    }

    if (m_needle.m_len == 0)
    {
        return {SearchStep::Match, {m_finger_back, m_finger_back}};
    }

    if (m_finger_back < m_needle.m_len)
    {
        const auto old_finger_back = m_finger_back;
        m_finger_back = 0;
        return {SearchStep::Reject, {0, old_finger_back}};
    }

    const auto va = Slice{m_needle.m_ptr, m_needle.m_len};
    if (const auto vb = Slice{m_haystack.m_ptr + m_finger_back - m_needle.m_len, m_needle.m_len}; va != vb)
    {
        m_finger_back -= 1;
        return {SearchStep::Reject, {m_finger_back, m_finger_back + 1}};
    }

    m_finger_back -= m_needle.m_len;
    return {SearchStep::Match, {m_finger_back, m_finger_back + m_needle.m_len}};
}

auto CharPredicateSearcher::next() -> SearchStep
{
    if (m_finger >= m_haystack.m_len)
    {
        return {SearchStep::Done};
    }

    const auto ch = m_haystack[m_finger];
    m_finger++;
    if (m_pred(ch))
    {
        return {SearchStep::Match, {m_finger - 1, m_finger}};
    }
    else
    {
        return {SearchStep::Reject, {m_finger - 1, m_finger}};
    }
}

auto CharPredicateSearcher::next_back() -> SearchStep
{
    if (m_finger_back == 0)
    {
        return {SearchStep::Done};
    }

    m_finger_back--;
    const auto ch = m_haystack[m_finger_back];
    if (m_pred(ch))
    {
        return {SearchStep::Match, {m_finger_back, m_finger_back + 1}};
    }
    else
    {
        return {SearchStep::Reject, {m_finger_back, m_finger_back + 1}};
    }
}

struct NumReader
{
    const char* m_ptr;
    const char* m_end;

public:
    auto is_empty() const -> bool { return m_ptr >= m_end; }

    auto pop_matches(auto... c) -> char
    {
        if (m_ptr >= m_end)
        {
            return 0;
        }
        if (((*m_ptr != c) && ...))
        {
            return 0;
        }
        return *m_ptr++;
    }

    auto next_sign() -> i32
    {
        const auto c = this->pop_matches('+', '-');
        return c == '-' ? -1 : 1;
    }

    auto next_radix() -> u16
    {
        if (m_ptr + 1 >= m_end)
        {
            return 10;
        }

        if (const auto h = m_ptr[0]; h != '0')
        {
            return 10;
        }

        const auto r = m_ptr[1];
        switch (r)
        {
            default:
                return 10;
            case 'x':
            case 'X':
                m_ptr += 2;
                return 16;
            case 'b':
            case 'B':
                m_ptr += 2;
                return 2;
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
                m_ptr += 1;
                return 8;
        }
    }

    template <trait::uint_ T>
    auto next_uint(u16 radix = 10) -> Tuple<T, u32>
    {
        static constexpr auto U64_MAX = num::Int<u64>::MAX;

        if (m_ptr >= m_end)
        {
            return {0, 0};
        }

        auto n = 0U;
        auto s = u64{0};
        for (; m_ptr + n < m_end; ++n)
        {
            const auto c = m_ptr[n] | 32;  // to lower
            const auto d = u16(c - '0');
            const auto x = u16(c - 'a' + 10);
            const auto t = d <= 9 ? d : x;
            if (t >= radix)
            {
                break;
            }
            if (s > (U64_MAX - t) / radix)
            {
                break;
            }
            s = s * radix + u16(t);
        }

        if (s > num::Int<T>::MAX)
        {
            return {0, 0};
        }

        m_ptr += n;
        return {T(s), n};
    }
};

template <trait::uint_ T>
struct FromStr<T>
{
    static constexpr auto MAX_VAL = num::Int<T>::MAX;

    static auto from_str(Str s) -> Option<T>
    {
        if (s.is_empty())
        {
            return {};
        }

        auto r = NumReader{s.ptr(), s.ptr() + s.len()};

        if (const auto sign = r.next_sign(); sign == -1)
        {
            return {};
        }

        const auto radix = r.next_radix();
        const auto uval_cnt = r.next_uint<u64>(radix);
        const auto uval = uval_cnt.get<0>();
        const auto cnt = uval_cnt.get<1>();
        if (cnt == 0)
        {
            return {};
        }
        if (uval > MAX_VAL)
        {
            return {};
        }
        if (!r.is_empty())
        {
            return {};
        }
        return T(uval);
    }
};

template <trait::sint_ T>
struct FromStr<T>
{
    static constexpr auto MAX_VAL = u64(num::Int<T>::MAX);

    static auto from_str(Str s) -> Option<T>
    {
        if (s.is_empty())
        {
            return {};
        }

        auto r = NumReader{s.ptr(), s.ptr() + s.len()};
        const auto sign = r.next_sign();
        const auto radix = r.next_radix();
        const auto uval_cnt = r.next_uint<u64>(radix);
        const auto uval = uval_cnt.get<0>();
        const auto cnt = uval_cnt.get<1>();
        if (cnt == 0 || !r.is_empty())
        {
            return {};
        }

        if (sign > 0)
        {
            if (uval > MAX_VAL)
            {
                return {};
            }
            return T(uval);
        }

        if (sign < 0)
        {
            if (uval > MAX_VAL + 1)
            {
                return {};
            }
            return T(0U - uval);
        }

        return {};
    }
};

template <trait::flt_ T>
struct FromStr<T>
{
    static auto from_str(Str s) -> Option<T> { return flt::parse<T>(s); }
};

void Utf8Error::fmt(fmt::Formatter& f) const
{
    if (error_len != 0)
    {
        f.write_fmt("invalid utf-8 sequence of {} bytes from index {}", error_len, valid_up_to);
    }
    else
    {
        f.write_fmt("incomplete utf-8 byte sequence from index {}", valid_up_to);
    }
}

auto validate_utf8(Slice<const u8> s) -> Option<Utf8Error>
{
    const auto p = s.as_ptr();
    const auto n = s.len();
    auto i = usize{0};
    while (i < n)
    {
        const auto first = p[i];
        if (first < 0x80)
        {
            ++i;
            continue;
        }

        // the range of the second byte excludes the overlong forms, the surrogates and what is too large
        auto len = u8{0};
        auto lo = u8{0x80};
        auto hi = u8{0xBF};
        if (first >= 0xC2 && first <= 0xDF)
        {
            len = 2;
        }
        else if (first >= 0xE0 && first <= 0xEF)
        {
            len = 3;
            lo = first == 0xE0 ? u8{0xA0} : lo;
            hi = first == 0xED ? u8{0x9F} : hi;
        }
        else if (first >= 0xF0 && first <= 0xF4)
        {
            len = 4;
            lo = first == 0xF0 ? u8{0x90} : lo;
            hi = first == 0xF4 ? u8{0x8F} : hi;
        }
        else
        {
            return Utf8Error{i, 1};
        }

        for (auto k = u8{1}; k < len; ++k)
        {
            if (i + k == n)
            {
                return Utf8Error{i, 0};
            }
            if (p[i + k] < lo || p[i + k] > hi)
            {
                return Utf8Error{i, k};
            }
            lo = 0x80;
            hi = 0xBF;
        }
        i += len;
    }
    return {};
}

auto from_str_radix(Str s, u32 radix) -> Option<i64>
{
    const auto is_neg = s[0] == '-';
    auto i = is_neg || s[0] == '+' ? usize{1} : usize{0};
    if (i == s.len())
    {
        return {};
    }

    const auto limit = u64(num::Int<i64>::MAX) + (is_neg ? 1U : 0U);
    auto res = u64{0};
    for (; i < s.len(); ++i)
    {
        const auto c = s[i];
        const auto digit = chr::is_number(c) ? u32(c - '0') : (chr::is_alpha(c) ? u32((c | 32) - 'a') + 10U : radix);
        if (digit >= radix || res > (limit - digit) / radix)
        {
            return {};
        }
        res = res * radix + digit;
    }
    return i64(is_neg ? 0U - res : res);
}

template struct FromStr<u8>;
template struct FromStr<u16>;
template struct FromStr<u32>;
template struct FromStr<u64>;
template struct FromStr<unsigned long>;

template struct FromStr<i8>;
template struct FromStr<i16>;
template struct FromStr<i32>;
template struct FromStr<i64>;
template struct FromStr<long>;

template struct FromStr<f32>;
template struct FromStr<f64>;
}  // namespace ib::str
