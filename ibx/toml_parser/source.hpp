// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/source.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_parser/decoder/scalar.hpp"
#include "toml_parser/lexer.hpp"

namespace ib::toml_parser
{

/// an encoded part of a `Source`
class IB_GSL_POINTER Raw
{
    Str m_raw;
    Option<Encoding> m_encoding;
    Span m_span;

public:
    /// `raw` has to be what is at `span`, and to be encoded with `encoding`. the functions report errors otherwise
    Raw(Str raw IB_LIFETIMEBOUND, Option<Encoding> encoding, Span span) : m_raw{raw}, m_encoding{encoding}, m_span{span}
    {
    }

    void decode_key(Dyn<StringBuilder> output, Dyn<ErrorSink> error) const;
    [[nodiscard]]
    auto decode_scalar(Dyn<StringBuilder> output, Dyn<ErrorSink> error) const -> ScalarKind;
    void decode_comment(Dyn<ErrorSink> error) const;
    void decode_newline(Dyn<ErrorSink> error) const;

    // whitespace is always valid
    static void decode_whitespace(Dyn<ErrorSink>) {}

public:
    auto as_str() const -> Str { return m_raw; }

    auto as_bytes() const -> Slice<const u8> { return m_raw.as_bytes(); }

    auto len() const -> usize { return m_raw.len(); }

    auto is_empty() const -> bool { return m_raw.is_empty(); }
};

/// a TOML document that is not parsed yet
class IB_GSL_POINTER Source
{
    Str m_input;

public:
    explicit Source(Str input IB_LIFETIMEBOUND) : m_input{input} {}

    auto lex() const -> Lexer { return Lexer{m_input}; }

    auto input() const -> Str { return m_input; }

    auto operator==(const Source& other) const -> bool { return m_input == other.m_input; }

public:
    /// what is at a span. none if it is out of range or splits a character
    auto get(Span span) const -> Option<Raw> { return this->get(span, {}); }

    /// what a `Token` or an `Event` is made of
    auto get(const auto& item) const -> Option<Raw> { return this->get(item.span(), item.encoding()); }

private:
    auto get(Span span, Option<Encoding> encoding) const -> Option<Raw>;
};

}  // namespace ib::toml_parser
