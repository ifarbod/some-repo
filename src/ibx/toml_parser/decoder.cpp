// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/decoder/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_parser/decoder.hpp"

#include "toml_parser/lexer/token.hpp"

namespace ib::toml_parser
{

auto to_str(Encoding encoding) -> Str
{
    switch (encoding)
    {
        case Encoding::LiteralString:
            return "LiteralString";
        case Encoding::BasicString:
            return "BasicString";
        case Encoding::MlLiteralString:
            return "MlLiteralString";
        case Encoding::MlBasicString:
            return "MlBasicString";
    }
    return {};
}

auto description(Encoding encoding) -> Str
{
    // the values are the same on purpose
    return toml_parser::description(TokenKind(u8(encoding)));
}

void CowStr::clear()
{
    m_borrowed = Str{m_borrowed.ptr(), 0};
    m_owned.clear();
}

auto CowStr::push_str(Str s) -> bool
{
    if (!m_is_owned && m_borrowed.is_empty())
    {
        m_borrowed = s;
        return true;
    }
    this->to_mut().push_str(s);
    return true;
}

auto CowStr::push_char(char32_t c) -> bool
{
    this->to_mut().push(c);
    return true;
}

auto CowStr::to_mut() -> String&
{
    if (!m_is_owned)
    {
        m_owned = String::from(m_borrowed);
        m_is_owned = true;
    }
    return m_owned;
}

}  // namespace ib::toml_parser
