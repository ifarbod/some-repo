// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' src/error.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "json5/error.hpp"

#include "json5/char.hpp"

namespace ib::json5
{

auto to_str(ErrorCode code) -> Str
{
    switch (code)
    {
        case ErrorCode::EofParsingArray:
            return "EOF parsing array";
        case ErrorCode::EofParsingBool:
            return "EOF parsing bool";
        case ErrorCode::EofParsingComment:
            return "EOF parsing comment";
        case ErrorCode::EofParsingEscapeSequence:
            return "EOF parsing escape sequence";
        case ErrorCode::EofParsingIdentifier:
            return "EOF parsing identifier";
        case ErrorCode::EofParsingNull:
            return "EOF parsing null";
        case ErrorCode::EofParsingNumber:
            return "EOF parsing number";
        case ErrorCode::EofParsingObject:
            return "EOF parsing object";
        case ErrorCode::EofParsingString:
            return "EOF parsing string";
        case ErrorCode::EofParsingValue:
            return "EOF parsing value";
        case ErrorCode::ExpectedBool:
            return "expected bool";
        case ErrorCode::ExpectedClosingBrace:
            return "expected closing brace";
        case ErrorCode::ExpectedClosingBracket:
            return "expected closing bracket";
        case ErrorCode::ExpectedColon:
            return "expected colon";
        case ErrorCode::ExpectedComma:
            return "expected comma";
        case ErrorCode::ExpectedComment:
            return "expected comment";
        case ErrorCode::ExpectedIdentifier:
            return "expected identifier";
        case ErrorCode::ExpectedNull:
            return "expected null";
        case ErrorCode::ExpectedNumber:
            return "expected number";
        case ErrorCode::ExpectedOpeningBrace:
            return "expected opening brace";
        case ErrorCode::ExpectedOpeningBracket:
            return "expected opening bracket";
        case ErrorCode::ExpectedString:
            return "expected string";
        case ErrorCode::ExpectedStringOrObject:
            return "expected string or object";
        case ErrorCode::ExpectedValue:
            return "expected value";
        case ErrorCode::InvalidBytes:
            return "invalid bytes";
        case ErrorCode::InvalidEscapeSequence:
            return "invalid escape sequence";
        case ErrorCode::InvalidKey:
            return "invalid key";
        case ErrorCode::LeadingZero:
            return "leading zero";
        case ErrorCode::LineTerminatorInString:
            return "line terminator in string";
        case ErrorCode::OverflowParsingNumber:
            return "overflow parsing number";
        case ErrorCode::TrailingCharacters:
            return "trailing characters";
    }
    return "";
}

auto Position::from_offset(usize offset, Str input) -> Position
{
    auto res = Position{};
    for (auto pos = usize{0}; pos < offset;)
    {
        const auto c = detail::decode(input, pos);
        pos += c.len;
        if (!json5::is_json5_line_terminator(c.ch))
        {
            res.column += 1;
            continue;
        }
        // "The character sequence <CR><LF> is commonly used as a line terminator. It should be considered a single
        // character for the purpose of reporting line numbers." – https://262.ecma-international.org/5.1/#sec-7.3
        if (c.ch == U'\r' && pos < offset && input[pos] == '\n')
        {
            pos += 1;
        }
        res.line += 1;
        res.column = 0;
    }
    return res;
}

auto Error::new_(ErrorCode code) -> Error
{
    return Error{Inner{Option<ErrorCode>{code}, {}, {}}};
}

auto Error::new_at(Position position, ErrorCode code) -> Error
{
    return Error::new_(code).with_position(position);
}

auto Error::custom(String message) -> Error
{
    return Error{Inner{{}, mem::move(message), {}}};
}

auto Error::custom_at(Position position, String message) -> Error
{
    return Error::custom(mem::move(message)).with_position(position);
}

auto Error::with_position(Position position) && -> Error
{
    if (!m_inner->position)
    {
        m_inner->position = Option<Position>{position};
    }
    return mem::move(*this);
}

auto Error::message() const -> Str
{
    return m_inner->code ? json5::to_str(*m_inner->code) : m_inner->message.as_str();
}

auto Error::clone() const -> Error
{
    return Error{Inner{m_inner->code, m_inner->message.clone(), m_inner->position}};
}

auto Error::operator==(const Error& other) const -> bool
{
    return m_inner->code == other.m_inner->code && m_inner->message == other.m_inner->message &&
           m_inner->position == other.m_inner->position;
}

}  // namespace ib::json5
