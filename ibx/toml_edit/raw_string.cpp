// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/raw_string.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/raw_string.hpp"

#include "ib/core/fmt.hpp"

namespace ib::toml_edit
{

RawString::RawString(Str s)
{
    if (!s.is_empty())
    {
        m_buf = Arc<String>::new_(String::from(s));
        m_start = 0;
        m_end = s.len();
    }
}

RawString::RawString(String s)
{
    if (!s.is_empty())
    {
        m_start = 0;
        m_end = s.len();
        m_buf = Arc<String>::new_(mem::move(s));
    }
}

auto RawString::with_span(Range<usize> span) -> RawString
{
    auto res = RawString{};
    res.m_start = span.m_start;
    res.m_end = span.m_end;
    return res;
}

auto RawString::as_str() const -> Option<Str>
{
    if (this->is_empty())
    {
        return Str{};
    }
    if (this->is_span())
    {
        return {};
    }
    return Str{m_buf->as_str().ptr() + m_start, m_end - m_start};
}

auto RawString::span() const -> Option<Range<usize>>
{
    if (!this->is_span())
    {
        return {};
    }
    return Range<usize>{m_start, m_end};
}

auto RawString::clone() const -> RawString
{
    auto res = RawString{};
    res.m_buf = m_buf.clone();
    res.m_start = m_start;
    res.m_end = m_end;
    return res;
}

auto RawString::operator==(const RawString& other) const -> bool
{
    if (this->is_span() || other.is_span())
    {
        return this->is_span() == other.is_span() && m_start == other.m_start && m_end == other.m_end;
    }
    return *this->as_str() == *other.as_str();
}

void RawString::despan(const Arc<String>& input)
{
    if (!this->is_span())
    {
        return;
    }
    if (m_start == m_end)
    {
        *this = RawString{};
        return;
    }
    ib::assert_(m_end <= input->len(), "RawString: the span {}..{} is not in the input", m_start, m_end);
    m_buf = input.clone();
}

void RawString::encode_with_default(String& out, Str default_text) const
{
    auto rest = this->as_str().unwrap_or(default_text);
    while (const auto pos = rest.find('\r'))
    {
        out.push_str(rest[{0, *pos}]);
        rest = rest[{*pos + 1, rest.len()}];
    }
    out.push_str(rest);
}

}  // namespace ib::toml_edit
