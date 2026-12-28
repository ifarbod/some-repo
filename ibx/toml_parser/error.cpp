// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/error.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_parser/error.hpp"

namespace ib::toml_parser
{

auto to_str(Expected::Kind kind) -> Str
{
    return kind == Expected::Kind::Literal ? Str{"Literal"} : Str{"Description"};
}

auto ParseError::with_context(Span context) && -> ParseError
{
    m_context = Option<Span>{context};
    return mem::move(*this);
}

auto ParseError::with_expected(Slice<const Expected> expected) && -> ParseError
{
    m_expected = Option<Slice<const Expected>>{expected};
    return mem::move(*this);
}

auto ParseError::with_unexpected(Span unexpected) && -> ParseError
{
    m_unexpected = Option<Span>{unexpected};
    return mem::move(*this);
}

auto ParseError::clone() const -> ParseError
{
    auto res = m_owned.is_empty() ? ParseError{m_static} : ParseError{m_owned.clone()};
    res.m_context = m_context;
    res.m_expected = m_expected;
    res.m_unexpected = m_unexpected;
    return res;
}

auto ParseError::operator==(const ParseError& other) const -> bool
{
    return m_context == other.m_context && this->description() == other.description() &&
           m_expected == other.m_expected && m_unexpected == other.m_unexpected;
}

auto ParseError::rebase_spans(usize offset) && -> ParseError
{
    if (m_context)
    {
        *m_context += offset;
    }
    if (m_unexpected)
    {
        *m_unexpected += offset;
    }
    return mem::move(*this);
}

}  // namespace ib::toml_parser
