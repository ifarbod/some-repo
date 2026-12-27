// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/ffi/wstr.hpp"

namespace ib::ffi
{

using chr::U16Chars;

auto wstrlen(const wchar_t* s) -> usize
{
    if (s == nullptr)
    {
        return 0;
    }

    auto n = usize{0};
    while (s[n] != 0)
    {
        ++n;
    }
    return n;
}

auto WStr::to_string() const -> String
{
    if (m_len == 0)
    {
        return String{};
    }

    if constexpr (sizeof(wchar_t) == sizeof(char32_t))
    {
        auto res = String{};
        for (auto ch : Slice{m_ptr, m_len})
        {
            res.push(char32_t(ch));
        }
        return res;
    }

    if constexpr (sizeof(wchar_t) == sizeof(char16_t))
    {
        const auto u16_buf = Slice{reinterpret_cast<const u16*>(m_ptr), m_len};
        return String::from_utf16(u16_buf);
    }
}

auto WCStr::to_string() const -> String
{
    const auto len = wstrlen(m_inn);
    const auto str = WStr{m_inn, len};
    return str.to_string();
}

auto WCString::from_str(Str s) -> WCString
{
    auto res = WCString{};
    res.push_str(s);
    return res;
}

auto WCString::as_ptr() const -> const wchar_t* IB_NULLABLE
{
    return m_buf.as_ptr();
}

void WCString::push(char32_t c)
{
    if (!m_buf.is_empty())
    {
        m_buf.pop();
    }

    if constexpr (sizeof(wchar_t) == sizeof(char32_t))
    {
        m_buf.push(wchar_t(c));
    }

    if constexpr (sizeof(wchar_t) == sizeof(char16_t))
    {
        u16 buf[2] = {};
        const auto u16s = chr::encode_utf16(buf, c);
        m_buf.extend_from_slice({reinterpret_cast<const wchar_t*>(u16s.m_ptr), u16s.m_len});
    }

    m_buf.push(0);
}

void WCString::push_str(Str s)
{
    if (s.is_empty())
    {
        return;
    }

    m_buf.reserve(s.len());
    s.chars().for_each([this](char32_t ch) { this->push(ch); });

    return;
}

auto WCString::into_string() const -> String
{
    const auto ws = WCStr{m_buf.as_ptr()};
    return ws.to_string();
}

}  // namespace ib::ffi
