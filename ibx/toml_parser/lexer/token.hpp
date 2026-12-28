// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/lexer/token.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_parser/decoder.hpp"

namespace ib::toml_parser
{

enum class TokenKind : u8
{
    Dot = '.',
    Equals = '=',
    Comma = ',',
    LeftSquareBracket = '[',
    RightSquareBracket = ']',
    LeftCurlyBracket = '{',
    RightCurlyBracket = '}',
    Whitespace = ' ',
    Comment = '#',
    Newline = '\n',
    LiteralString = '\'',
    BasicString = '"',
    MlLiteralString = 1,
    MlBasicString,

    /// anything else: a bare key, a number, a boolean, a datetime, or garbage
    Atom,

    Eof,
};

/// the name of the enumerator, for debugging
auto to_str(TokenKind kind) -> Str;
auto description(TokenKind kind) -> Str;
/// how a string token is written, none for the other tokens
auto encoding(TokenKind kind) -> Option<Encoding>;

class Token
{
    TokenKind m_kind = TokenKind::Eof;
    Span m_span;

public:
    Token() = default;

    Token(TokenKind kind, Span span) : m_kind{kind}, m_span{span} {}

    auto kind() const -> TokenKind { return m_kind; }

    auto span() const -> Span { return m_span; }

    auto encoding() const -> Option<Encoding> { return toml_parser::encoding(m_kind); }

    auto operator==(const Token& other) const -> bool = default;
};

}  // namespace ib::toml_parser
