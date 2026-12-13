// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc/string.hpp"

#include "ib/core/chr.hpp"

namespace ib::string
{

auto String::with_capacity(usize capacity) -> String
{
    auto res = String{};
    res.reserve(capacity);
    return res;
}

auto String::from(Str s) -> String
{
    auto res = String{};
    res.push_str(s);
    return res;
}

auto String::from_utf8(Vec<u8> v) -> String
{
    auto res = String{};
    res.m_buf = mem::move(v);
    return res;
}

auto String::from_utf16(Slice<const u16> v) -> String
{
    if (v.is_empty())
    {
        return String{};
    }

    auto res = String{};
    res.reserve(v.len());
    chr::decode_utf16(v).for_each([&](char32_t c) { res.push(c); });
    return res;
}

auto String::capacity() const -> usize
{
    return m_buf.capacity();
}

auto String::len() const -> usize
{
    return m_buf.len();
}

auto String::is_empty() const -> bool
{
    return m_buf.is_empty();
}

auto String::as_ptr() const -> const u8*
{
    return m_buf.as_ptr();
}

auto String::as_str() const -> Str
{
    return Str::from_utf8(m_buf.as_slice());
}

auto String::as_bytes() const -> Slice<const u8>
{
    return m_buf.as_slice();
}

auto String::as_mut_vec() -> Vec<u8>&
{
    return m_buf;
}

auto String::operator[](usize idx) const -> u8
{
    return m_buf[idx];
}

auto String::operator[](Range ids) const -> Str
{
    const auto v = m_buf[ids];
    return Str::from_utf8(v);
}

auto operator==(const String& a, const String& b) -> bool
{
    return a.as_str() == b.as_str();
}

auto operator==(const String& a, Str b) -> bool
{
    return a.as_str() == b;
}

auto operator==(Str a, const String& b) -> bool
{
    return a == b.as_str();
}

auto String::clone() const -> String
{
    return String::from(this->as_str());
}

void String::write_str(Str s)
{
    this->push_str(s);
}

void String::push_str(Str s)
{
    if (s.m_len == 0)
    {
        return;
    }
    m_buf.extend_from_slice(s.as_bytes());
}

void String::reserve(usize amt)
{
    m_buf.reserve(amt);
}

void String::truncate(usize len)
{
    m_buf.truncate(len);
}

void String::clear()
{
    m_buf.clear();
}

auto String::pop() -> Option<char32_t>
{
    if (m_buf.is_empty())
    {
        return {};
    }

    auto chars = this->as_str().chars();
    const auto ch = chars.next_back();
    m_buf.truncate(chars.m_buf.m_len);
    return ch;
}

void String::push(char32_t c)
{
    // ansii code point, just push as u8
    if (c < 0x80)
    {
        m_buf.push(u8(c));
        return;
    }

    u8 buf[4] = {};
    const auto v = chr::encode_utf8(buf, c);
    this->push_str(Str::from_utf8(v));
}

}  // namespace ib::string
