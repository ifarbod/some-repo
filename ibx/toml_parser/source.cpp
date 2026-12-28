// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/source.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_parser/source.hpp"

#include "toml_parser/decoder/decode.hpp"

namespace ib::toml_parser
{

/// makes the errors of a part of the source relative to the source
struct Rebase
{
    Dyn<ErrorSink> m_sink;
    usize m_offset;

public:
    void report_error(ParseError error) { m_sink.report_error(mem::move(error).rebase_spans(m_offset)); }
};

static constexpr Expected QUOTED_KEY[] = {
    Expected::description("basic string"),
    Expected::description("literal string"),
};

void Raw::decode_key(Dyn<StringBuilder> output, Dyn<ErrorSink> error) const
{
    auto sink = Rebase{error, m_span.start()};
    if (!m_encoding)
    {
        return detail::decode_unquoted_key(*this, output, sink);
    }

    const auto report = [&](const char* description)
    { sink.report_error(ParseError{description}.with_expected(QUOTED_KEY).with_unexpected(Span{0, this->len()})); };
    switch (*m_encoding)
    {
        case Encoding::LiteralString:
            return detail::decode_literal_string(*this, output, sink);
        case Encoding::BasicString:
            return detail::decode_basic_string(*this, output, sink);
        case Encoding::MlLiteralString:
            report("keys cannot be multi-line literal strings");
            return detail::decode_ml_literal_string(*this, output, sink);
        case Encoding::MlBasicString:
            report("keys cannot be multi-line basic strings");
            return detail::decode_ml_basic_string(*this, output, sink);
    }
}

auto Raw::decode_scalar(Dyn<StringBuilder> output, Dyn<ErrorSink> error) const -> ScalarKind
{
    auto sink = Rebase{error, m_span.start()};
    if (!m_encoding)
    {
        return detail::decode_unquoted_scalar(*this, output, sink);
    }

    switch (*m_encoding)
    {
        case Encoding::LiteralString:
            detail::decode_literal_string(*this, output, sink);
            break;
        case Encoding::BasicString:
            detail::decode_basic_string(*this, output, sink);
            break;
        case Encoding::MlLiteralString:
            detail::decode_ml_literal_string(*this, output, sink);
            break;
        case Encoding::MlBasicString:
            detail::decode_ml_basic_string(*this, output, sink);
            break;
    }
    return ScalarKind::of(ScalarKind::String);
}

void Raw::decode_comment(Dyn<ErrorSink> error) const
{
    auto sink = Rebase{error, m_span.start()};
    detail::decode_comment(*this, sink);
}

void Raw::decode_newline(Dyn<ErrorSink> error) const
{
    auto sink = Rebase{error, m_span.start()};
    detail::decode_newline(*this, sink);
}

auto Source::get(Span span, Option<Encoding> encoding) const -> Option<Raw>
{
    const auto is_boundary = [&](usize pos) { return pos == m_input.len() || (u8(m_input[pos]) & 0xC0U) != 0x80U; };
    if (span.start() > span.end() || span.end() > m_input.len() || !is_boundary(span.start()) ||
        !is_boundary(span.end()))
    {
        return {};
    }
    return Raw{Str{m_input.ptr() + span.start(), span.len()}, encoding, span};
}

}  // namespace ib::toml_parser
