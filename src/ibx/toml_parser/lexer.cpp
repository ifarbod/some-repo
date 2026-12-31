// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/lexer/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_parser/lexer.hpp"

namespace ib::toml_parser
{

namespace detail
{

static constexpr auto NEWLINE = ByteSet{}.with('\r').with('\n');
static constexpr auto LITERAL_END = ByteSet{}.with('\'').with('\n');
static constexpr auto BASIC_END = ByteSet{}.with('"').with('\\').with('\n');
// leaves off the quotes on purpose, in case the opening one is missing
static constexpr auto TOKEN_START = ByteSet{}
                                        .with('.')
                                        .with('=')
                                        .with(',')
                                        .with('[')
                                        .with(']')
                                        .with('{')
                                        .with('}')
                                        .with(' ')
                                        .with('\t')
                                        .with('#')
                                        .with('\r')
                                        .with('\n');

static auto lex_literal_string(Str s) -> usize
{
    const auto end = 1 + LITERAL_END.until_len(detail::skip(s, 1));
    // a newline is not a part of it, for error recovery
    return end < s.len() && s[end] == '\'' ? end + 1 : end;
}

/// up to two quotes in front of the closing delimiter are a part of the string: the delimiter is the first one that is
/// found, so they come after it
static auto extra_quotes(Str s, usize pos, char quote) -> usize
{
    for (auto i = 0; i < 2 && pos < s.len() && s[pos] == quote; ++i)
    {
        ++pos;
    }
    return pos;
}

static auto lex_ml_literal_string(Str s) -> usize
{
    for (auto pos = usize{3}; pos + 3 <= s.len(); ++pos)
    {
        if (s[pos] == '\'' && s[pos + 1] == '\'' && s[pos + 2] == '\'')
        {
            return detail::extra_quotes(s, pos + 3, '\'');
        }
    }
    return s.len();
}

static auto lex_basic_string(Str s) -> usize
{
    auto pos = usize{1};
    while (true)
    {
        pos += BASIC_END.until_len(detail::skip(s, pos));
        if (pos == s.len())
        {
            return pos;
        }
        const auto found = s[pos];
        if (found == '"')
        {
            return pos + 1;
        }
        if (found == '\n')
        {
            return pos;
        }
        ++pos;
        if (pos < s.len() && (s[pos] == '\\' || s[pos] == '"'))
        {
            ++pos;
        }
    }
}

static auto lex_ml_basic_string(Str s) -> usize
{
    auto pos = usize{3};
    while (pos < s.len())
    {
        if (s[pos] == '\\')
        {
            ++pos;
            if (pos < s.len() && (s[pos] == '\\' || s[pos] == '"'))
            {
                ++pos;
            }
        }
        else if (s[pos] == '"' && s[pos + 1] == '"' && s[pos + 2] == '"')
        {
            return detail::extra_quotes(s, pos + 3, '"');
        }
        else
        {
            ++pos;
        }
    }
    return pos;
}

auto lex_token(Str stream) -> Lexed
{
    const auto first = stream[0];
    switch (first)
    {
        case '.':
        case '=':
        case ',':
        case '[':
        case ']':
        case '{':
        case '}':
        case '\n':
            return {TokenKind(u8(first)), 1};
        case ' ':
        case '\t':
            return {TokenKind::Whitespace, WSCHAR.prefix_len(stream)};
        case '#':
            return {TokenKind::Comment, NEWLINE.until_len(stream)};
        case '\r':
            return {TokenKind::Newline, stream[1] == '\n' ? 2UL : 1UL};
        case '\'':
            return detail::starts_with(stream, ML_LITERAL_STRING_DELIM)
                       ? Lexed{TokenKind::MlLiteralString, detail::lex_ml_literal_string(stream)}
                       : Lexed{TokenKind::LiteralString, detail::lex_literal_string(stream)};
        case '"':
            return detail::starts_with(stream, ML_BASIC_STRING_DELIM)
                       ? Lexed{TokenKind::MlBasicString, detail::lex_ml_basic_string(stream)}
                       : Lexed{TokenKind::BasicString, detail::lex_basic_string(stream)};
        default:
            return {TokenKind::Atom, TOKEN_START.until_len(stream)};
    }
}

}  // namespace detail

Lexer::Lexer(Str input) : m_input{input}
{
    if (detail::starts_with(input, "\xEF\xBB\xBF"))
    {
        m_pos = 3;
    }
}

auto Lexer::next() -> Option<Token>
{
    if (m_pos == m_input.len())
    {
        if (m_eof)
        {
            return {};
        }
        m_eof = true;
        return Token{TokenKind::Eof, Span{m_pos, m_pos}};
    }

    const auto start = m_pos;
    const auto token = detail::lex_token(detail::skip(m_input, start));
    m_pos += token.len;
    return Token{token.kind, Span{start, m_pos}};
}

auto Lexer::into_vec() && -> Vec<Token>
{
    // the ratio comes from upstream, which looked at the manifests of large projects
    auto res = Vec<Token>::with_capacity((m_input.len() - m_pos) / 7 * 2);
    while (auto token = this->next())
    {
        res.push(*token);
    }
    return res;
}

}  // namespace ib::toml_parser
