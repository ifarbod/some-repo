// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_writer/src/string.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_writer/string.hpp"

namespace ib::toml_writer
{

// unquoted-key = 1*( ALPHA / DIGIT / %x2D / %x5F ) ; A-Z / a-z / 0-9 / - / _
static auto is_bare_key_byte(u8 b) -> bool
{
    return ('a' <= b && b <= 'z') || ('A' <= b && b <= 'Z') || ('0' <= b && b <= '9') || b == '-' || b == '_';
}

static auto is_control(u8 b) -> bool
{
    return b <= 0x1F || b == 0x7F;
}

static auto all_bytes(Str s, auto&& pred) -> bool
{
    for (const auto b : s.as_bytes())
    {
        if (!pred(b))
        {
            return false;
        }
    }
    return true;
}

TomlStringBuilder::TomlStringBuilder(Str decoded) : m_decoded{decoded}, m_metrics{}
{
    // is the string the same in all encodings? limited to the most common characters, to be safe against changes to
    // what is considered to be pretty
    m_metrics.subset =
        all_bytes(decoded, [](u8 b) { return is_bare_key_byte(b) || b == '.' || b == '/' || b == ' ' || b == ':'; });
    if (m_metrics.subset)
    {
        return;
    }

    auto single_quotes = u8{0};
    auto double_quotes = u8{0};
    for (const auto b : decoded.as_bytes())
    {
        single_quotes = b == '\'' ? num::saturating_add(single_quotes, u8{1}) : u8{0};
        double_quotes = b == '"' ? num::saturating_add(double_quotes, u8{1}) : u8{0};
        m_metrics.max_seq_single_quotes = cmp::max(m_metrics.max_seq_single_quotes, single_quotes);
        m_metrics.max_seq_double_quotes = cmp::max(m_metrics.max_seq_double_quotes, double_quotes);

        // literal-char = %x09 / %x20-26 / %x28-7E / non-ascii
        //
        // basic-unescaped = wschar / %x21 / %x23-5B / %x5D-7E / non-ascii
        // wschar =  %x20  ; Space
        // wschar =/ %x09  ; Horizontal tab
        // escape = %x5C                   ; backslash
        switch (b)
        {
            case '\\':
                m_metrics.escape = true;
                break;
            case '\t':
                // always allowed
                break;
            case '\n':
                m_metrics.newline = true;
                break;
            default:
                m_metrics.escape_codes = m_metrics.escape_codes || is_control(b);
                break;
        }
    }
}

auto TomlStringBuilder::with(Encoding encoding) const -> TomlString
{
    return TomlString{m_decoded, encoding, m_metrics.subset, m_metrics.newline};
}

auto TomlStringBuilder::as_default() const -> TomlString
{
    if (const auto res = this->as_basic_pretty())
    {
        return *res;
    }
    if (const auto res = this->as_literal())
    {
        return *res;
    }
    if (const auto res = this->as_ml_basic_pretty())
    {
        return *res;
    }
    if (const auto res = this->as_ml_literal())
    {
        return *res;
    }
    return m_metrics.newline ? this->as_ml_basic() : this->as_basic();
}

auto TomlStringBuilder::as_literal() const -> Option<TomlString>
{
    if (m_metrics.escape_codes || m_metrics.max_seq_single_quotes > 0 || m_metrics.newline)
    {
        return {};
    }
    return this->with(Encoding::LiteralString);
}

auto TomlStringBuilder::as_ml_literal() const -> Option<TomlString>
{
    if (m_metrics.escape_codes || m_metrics.max_seq_single_quotes > 2)
    {
        return {};
    }
    return this->with(Encoding::MlLiteralString);
}

auto TomlStringBuilder::as_basic_pretty() const -> Option<TomlString>
{
    if (m_metrics.escape_codes || m_metrics.escape || m_metrics.max_seq_double_quotes > 0 || m_metrics.newline)
    {
        return {};
    }
    return this->as_basic();
}

auto TomlStringBuilder::as_ml_basic_pretty() const -> Option<TomlString>
{
    if (m_metrics.escape_codes || m_metrics.escape || m_metrics.max_seq_double_quotes > 2)
    {
        return {};
    }
    return this->as_ml_basic();
}

auto TomlStringBuilder::as_basic() const -> TomlString
{
    return this->with(Encoding::BasicString);
}

auto TomlStringBuilder::as_ml_basic() const -> TomlString
{
    return this->with(Encoding::MlBasicString);
}

TomlKeyBuilder::TomlKeyBuilder(Str decoded) : m_decoded{decoded}, m_metrics{}
{
    m_metrics.unquoted = !decoded.is_empty() && all_bytes(decoded, is_bare_key_byte);
    if (m_metrics.unquoted)
    {
        return;
    }

    for (const auto b : decoded.as_bytes())
    {
        m_metrics.single_quotes = m_metrics.single_quotes || b == '\'';
        m_metrics.double_quotes = m_metrics.double_quotes || b == '"';
        m_metrics.escape = m_metrics.escape || b == '\\';
        m_metrics.escape_codes = m_metrics.escape_codes || (is_control(b) && b != '\t');
    }
}

auto TomlKeyBuilder::as_default() const -> TomlKey
{
    if (const auto res = this->as_unquoted())
    {
        return *res;
    }
    if (const auto res = this->as_basic_pretty())
    {
        return *res;
    }
    if (const auto res = this->as_literal())
    {
        return *res;
    }
    return this->as_basic();
}

auto TomlKeyBuilder::as_unquoted() const -> Option<TomlKey>
{
    if (!m_metrics.unquoted)
    {
        return {};
    }
    return TomlKey{m_decoded, Encoding::Unquoted};
}

auto TomlKeyBuilder::as_literal() const -> Option<TomlKey>
{
    if (m_metrics.escape_codes || m_metrics.single_quotes)
    {
        return {};
    }
    return TomlKey{m_decoded, Encoding::LiteralString};
}

auto TomlKeyBuilder::as_basic_pretty() const -> Option<TomlKey>
{
    if (m_metrics.escape_codes || m_metrics.escape || m_metrics.double_quotes)
    {
        return {};
    }
    return this->as_basic();
}

auto TomlKeyBuilder::as_basic() const -> TomlKey
{
    return TomlKey{m_decoded, Encoding::BasicString};
}

auto detail::next_escape(Str stream, bool is_ml) -> Escaped
{
    const auto simple = [](usize idx, char c) { return Escaped{idx, idx + 1, {'\\', c}, 2}; };

    // two quotes in a row do not end a multi-line string
    const auto max_seq_double_quotes = is_ml ? 2U : 0U;
    auto seq_double_quotes = 0U;

    const auto bytes = stream.as_bytes();
    for (auto idx = usize{0}; idx < bytes.len(); ++idx)
    {
        const auto b = bytes.ptr()[idx];
        seq_double_quotes = b == '"' ? seq_double_quotes + 1 : 0;
        switch (b)
        {
            case '"':
                if (seq_double_quotes > max_seq_double_quotes)
                {
                    return simple(idx, '"');
                }
                break;
            case '\b':
                return simple(idx, 'b');
            case '\t':
                return simple(idx, 't');
            case '\n':
                if (!is_ml)
                {
                    return simple(idx, 'n');
                }
                break;
            case '\f':
                return simple(idx, 'f');
            case '\r':
                return simple(idx, 'r');
            case '\\':
                return simple(idx, '\\');
            default:
                if (is_control(b))
                {
                    const auto hex = "0123456789ABCDEF";
                    return Escaped{idx, idx + 1, {'\\', 'u', '0', '0', hex[b >> 4], hex[b & 15]}, 6};
                }
                break;
        }
    }
    return Escaped{bytes.len(), bytes.len(), {}, 0};
}

}  // namespace ib::toml_writer
