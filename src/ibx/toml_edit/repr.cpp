// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/repr.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/repr.hpp"

namespace ib::toml_edit
{

void Decor::clear()
{
    m_prefix = Option<RawString>{};
    m_suffix = Option<RawString>{};
}

auto Decor::prefix() const -> Option<const RawString&>
{
    return m_prefix ? Option<const RawString&>{*m_prefix} : Option<const RawString&>{};
}

auto Decor::suffix() const -> Option<const RawString&>
{
    return m_suffix ? Option<const RawString&>{*m_suffix} : Option<const RawString&>{};
}

auto Decor::clone() const -> Decor
{
    auto res = Decor{};
    if (m_prefix)
    {
        res.set_prefix(m_prefix->clone());
    }
    if (m_suffix)
    {
        res.set_suffix(m_suffix->clone());
    }
    return res;
}

void Decor::despan(const Arc<String>& input)
{
    if (m_prefix)
    {
        m_prefix->despan(input);
    }
    if (m_suffix)
    {
        m_suffix->despan(input);
    }
}

void Decor::encode_prefix(String& out, Str default_text) const
{
    m_prefix ? m_prefix->encode_with_default(out, default_text) : out.push_str(default_text);
}

void Decor::encode_suffix(String& out, Str default_text) const
{
    m_suffix ? m_suffix->encode_with_default(out, default_text) : out.push_str(default_text);
}

}  // namespace ib::toml_edit
