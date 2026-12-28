// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/lexer/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_parser/lexer/token.hpp"

namespace ib::toml_parser
{

/// splits a document into tokens, without a gap between them. it accepts anything, the errors are found when the tokens
/// are parsed and decoded.
///
/// the last token is `TokenKind::Eof`
class IB_GSL_POINTER Lexer : public iter::Iterator<Token>
{
    Str m_input;
    usize m_pos = 0;
    bool m_eof = false;

public:
    explicit Lexer(Str input IB_LIFETIMEBOUND);

    auto next() -> Option<Token>;

    /// the remaining tokens, for the functions in parser.hpp
    auto into_vec() && -> Vec<Token>;
};

namespace detail
{

/// the token at the start of `stream`, which is not empty, and its length
struct Lexed
{
    TokenKind kind;
    usize len;
};

auto lex_token(Str stream) -> Lexed;

}  // namespace detail

}  // namespace ib::toml_parser
