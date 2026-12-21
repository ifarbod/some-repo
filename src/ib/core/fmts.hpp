// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/cmp.hpp"
#include "ib/core/num.hpp"
#include "ib/core/tuple.hpp"

namespace ib::fmt
{

struct Spec
{
    char m_fill = 0;
    char m_align = 0;    // [<>^=]
    char m_sign = 0;     // [+- ]
    char m_alt = 0;      // [#]
    char m_point = 0;    // [.]
    char m_type = 0;     // [*]

    u8 m_width = 0;      // max width=255
    u8 m_precision = 0;  // max precision is 255

public:
    auto type(char default_type = 0) const -> char { return m_type ? m_type : default_type; }

    auto align(char default_align = 0) const -> char { return m_align ? m_align : default_align; }

    auto fill(char default_type = ' ') const -> char { return m_fill ? m_fill : default_type; }

    auto width() const -> u32 { return m_width; }

    auto precision(u32 default_prec = 0) const -> u32 { return m_point ? m_precision : default_prec; }

    auto sign(bool is_neg) const -> str::Str;
    auto prefix() const -> str::Str;

public:
    struct IB_UNSAFE Parser
    {
        const char* m_ptr = nullptr;
        const char* m_end = nullptr;

    public:
        IB_UNSAFE constexpr auto pop() -> char
        {
            if (m_ptr >= m_end)
            {
                return 0;
            }
            return *m_ptr++;
        }

        IB_UNSAFE constexpr auto pop_if(auto... c) -> char
        {
            const auto t = m_ptr < m_end ? *m_ptr : 0;
            if (!((t == c) || ...))
            {
                return 0;
            }
            return *m_ptr++;
        }

        template <typename T = u32>
        IB_UNSAFE constexpr auto extract_uint() -> T
        {
            auto res = u64{0};
            for (; m_ptr < m_end; ++m_ptr)
            {
                const auto c = *m_ptr;
                if (!(c >= '0' && c <= '9'))
                {
                    break;
                }
                res = res * 10 + u32(c - '0');
            }
            return T(cmp::min(res, num::Int<T>::MAX));
        }
    };

    // [[fill]align][sign][#][0][width][.precision][type]
    IB_UNSAFE consteval static auto from_str(auto s) -> Spec
    {
        if (s.m_len == 0)
        {
            return {};
        }

        auto p = Parser{s.m_ptr, s.m_ptr + s.m_len};
        p.pop_if(':');

        auto res = Spec{};
        res.m_fill = p.pop();
        res.m_align = p.pop_if('<', '>', '=', '^');
        if (res.m_fill && !res.m_align)
        {
            p.m_ptr -= 1;
            res.m_fill = 0;
            res.m_align = p.pop_if('<', '>', '=', '^');
        }

        res.m_sign = p.pop_if('+', '-');
        res.m_alt = p.pop_if('#');
        if (!res.m_fill)
        {
            res.m_fill = p.pop_if('0');
        }

        res.m_width = p.extract_uint<u8>();
        if (char ch = p.pop_if('.'))
        {
            res.m_point = ch;
            res.m_precision = p.extract_uint<u8>();
        }
        res.m_type = p.pop();
        return res;
    }
};

#if defined(__SAFE_CXX__)
struct IB_UNSAFE Fmts
#else
struct IB_GSL_POINTER Fmts
#endif
{
    static constexpr auto MAX_LEN = 16U;
    struct IB_UNSAFE Fill
    {
        const char* m_ptr = nullptr;
        usize m_len = 0;

        IB_UNSAFE constexpr Fill(const char* ptr = nullptr, usize len = 0) : m_ptr{ptr}, m_len{len} {}
    };

    struct IB_UNSAFE Item
    {
        Fill m_fill = {};
        Spec m_spec = {};
    };

    usize m_len = 0;
    Item m_vals[MAX_LEN] = {};
    Fill m_tail = {};

public:
    IB_UNSAFE consteval Fmts(const char* s)
    {
#if !defined(__INTELLISENSE__) && !defined(__clang_analyzer__)
        auto read_to = [&](const char* p IB_LIFETIMEBOUND, char c)
        {
            while (*p && *p != c)
            {
                p++;
            }
            return p;
        };

        auto p = s;
        for (m_len = 0U; m_len < MAX_LEN; ++m_len)
        {
            const auto a = read_to(p, '{');
            const auto b = read_to(a, '}');
            if (*a != '{' || *b != '}')
            {
                break;
            }
            m_vals[m_len] = {Fill{p, usize(a - p)}, Spec::from_str(Fill{a + 1, usize(b - a) - 1})};
            p = b + 1;
        }
        m_tail = Fill{p, __builtin_strlen(p)};
#endif
    }
};

struct IB_UNSAFE Args
{
    static constexpr auto MAX_LEN = 16U;

    Fmts m_fmts;
    const void* m_args[MAX_LEN] = {};
    void (*m_fmt)(const Args& self, Formatter& f) = nullptr;

public:
    IB_UNSAFE Args(const Fmts& fmts, const auto&... args);

    IB_UNSAFE void fmt(Formatter& f) const { m_fmt(*this, f); }
};

}  // namespace ib::fmt
