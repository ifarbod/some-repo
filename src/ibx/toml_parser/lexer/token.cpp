// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/lexer/token.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_parser/lexer/token.hpp"

namespace ib::toml_parser
{

auto to_str(TokenKind kind) -> Str
{
    switch (kind)
    {
        case TokenKind::Dot:
            return "Dot";
        case TokenKind::Equals:
            return "Equals";
        case TokenKind::Comma:
            return "Comma";
        case TokenKind::LeftSquareBracket:
            return "LeftSquareBracket";
        case TokenKind::RightSquareBracket:
            return "RightSquareBracket";
        case TokenKind::LeftCurlyBracket:
            return "LeftCurlyBracket";
        case TokenKind::RightCurlyBracket:
            return "RightCurlyBracket";
        case TokenKind::Whitespace:
            return "Whitespace";
        case TokenKind::Comment:
            return "Comment";
        case TokenKind::Newline:
            return "Newline";
        case TokenKind::LiteralString:
            return "LiteralString";
        case TokenKind::BasicString:
            return "BasicString";
        case TokenKind::MlLiteralString:
            return "MlLiteralString";
        case TokenKind::MlBasicString:
            return "MlBasicString";
        case TokenKind::Atom:
            return "Atom";
        case TokenKind::Eof:
            return "Eof";
    }
    return {};
}

auto description(TokenKind kind) -> Str
{
    switch (kind)
    {
        case TokenKind::Dot:
            return "`.`";
        case TokenKind::Equals:
            return "`=`";
        case TokenKind::Comma:
            return "`,`";
        case TokenKind::LeftSquareBracket:
            return "`[`";
        case TokenKind::RightSquareBracket:
            return "`]`";
        case TokenKind::LeftCurlyBracket:
            return "`{`";
        case TokenKind::RightCurlyBracket:
            return "`}`";
        case TokenKind::Whitespace:
            return "whitespace";
        case TokenKind::Comment:
            return "comment";
        case TokenKind::Newline:
            return "newline";
        case TokenKind::LiteralString:
            return "literal string";
        case TokenKind::BasicString:
            return "basic string";
        case TokenKind::MlLiteralString:
            return "multi-line literal string";
        case TokenKind::MlBasicString:
            return "multi-line basic string";
        case TokenKind::Atom:
            return "token";
        case TokenKind::Eof:
            return "end-of-input";
    }
    return {};
}

auto encoding(TokenKind kind) -> Option<Encoding>
{
    switch (kind)
    {
        case TokenKind::LiteralString:
            return Encoding::LiteralString;
        case TokenKind::BasicString:
            return Encoding::BasicString;
        case TokenKind::MlLiteralString:
            return Encoding::MlLiteralString;
        case TokenKind::MlBasicString:
            return Encoding::MlBasicString;
        default:
            return {};
    }
}

}  // namespace ib::toml_parser
