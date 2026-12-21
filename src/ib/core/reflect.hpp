// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/str.hpp"
#include "ib/macros.hpp"

namespace ib::reflect
{

template <typename T>
consteval Str TYPE_NAME()
{
#if COMPILER(MSVC) && !COMPILER(CLANG)
    return Str{__FUNCSIG__, sizeof(__FUNCSIG__) - sizeof(">(void)")};
#else
    return Str{__PRETTY_FUNCTION__, sizeof(__PRETTY_FUNCTION__) - sizeof("]")};
#endif
}

template <auto X>
consteval Str VALUE_NAME()
{
#if COMPILER(MSVC) && !COMPILER(CLANG)
    return Str{__FUNCSIG__, sizeof(__FUNCSIG__) - sizeof(">(void)")};
#else
    return Str{__PRETTY_FUNCTION__, sizeof(__PRETTY_FUNCTION__) - sizeof("]")};
#endif
};

namespace detail
{

template <usize N>
struct NameBuf
{
    char m_data[N];
    usize m_len;
};

consteval auto matches_at(Str str, usize pos, Str pat) -> bool
{
    if (pos + pat.m_len > str.m_len)
    {
        return false;
    }
    for (auto i = 0UZ; i < pat.m_len; ++i)
    {
        if (str[pos + i] != pat[i])
        {
            return false;
        }
    }
    return true;
}

consteval auto is_word_start(Str str, usize pos) -> bool
{
    if (pos == 0)
    {
        return true;
    }
    const auto prev = str[pos - 1];
    return prev == ' ' || prev == '<' || prev == ',' || prev == '(' || prev == '*' || prev == '&' || prev == ':';
}

// MSVC on x86 spells out `struct`, `class`, `union` and `enum` for every type in template arguments,
// while x64 omits them, so the same type would have two different names. Drop them all.
template <usize N>
consteval auto strip_elaborated(Str str) -> NameBuf<N>
{
    auto buf = NameBuf<N>{};
    auto len = 0UZ;
    for (auto i = 0UZ; i < str.m_len;)
    {
        if (is_word_start(str, i) && (matches_at(str, i, "struct ") || matches_at(str, i, "class ") ||
                                         matches_at(str, i, "union ") || matches_at(str, i, "enum ")))
        {
            i += sizeof("struct ") - 1;
            continue;
        }
        if (len < N)
        {
            buf.m_data[len++] = str[i++];
        }
    }
    buf.m_len = len;
    return buf;
}

consteval auto trim_elaborated_prefix(Str str IB_LIFETIMEBOUND) -> Str
{
#if COMPILER(MSVC) && !COMPILER(CLANG)
    if (str[4] == ' ')
    {
        return Str{str.m_ptr + 5, str.m_len - 5};  // enum
    }
    if (str[5] == ' ')
    {
        return Str{str.m_ptr + 6, str.m_len - 6};  // class / union
    }
    if (str[6] == ' ')
    {
        return Str{str.m_ptr + 7, str.m_len - 7};  // struct
    }
#endif

    return str;
}

}  // namespace detail

template <typename T>
consteval Str type_name()
{
    static constexpr auto Z = TYPE_NAME<void>();
    static constexpr auto S = TYPE_NAME<T>();
    static constexpr auto P = S.m_ptr + Z.m_len - (sizeof("void") - 1);
    static constexpr auto N = S.m_len - Z.m_len + (sizeof("void") - 1);
    static constexpr auto R = detail::trim_elaborated_prefix(Str{P, N});
#if COMPILER(MSVC) && !COMPILER(CLANG)
    static constexpr auto B = detail::strip_elaborated<R.m_len + 1>(R);
    return Str{B.m_data, B.m_len};
#else
    return R;
#endif
}

template <auto X>
consteval Str value_name()
{
    static constexpr auto Z = VALUE_NAME<true>();
    static constexpr auto S = VALUE_NAME<X>();
    static constexpr auto P = S.m_ptr + Z.m_len - (sizeof("true") - 1);
    static constexpr auto N = S.m_len - Z.m_len + (sizeof("true") - 1);
    for (auto I = N; I != 0; --I)
    {
        if (P[I - 1] == ':')
        {
            return Str{P + I, N - I};
        }
    }
    return Str{P, N};
}

}  // namespace ib::reflect
