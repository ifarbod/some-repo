// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' src/error.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"

namespace ib::json5
{

/// the kinds of errors of this library. the errors of the types that are read or written have a message instead
enum class ErrorCode : u8
{
    EofParsingArray,
    EofParsingBool,
    EofParsingComment,
    EofParsingEscapeSequence,
    EofParsingIdentifier,
    EofParsingNull,
    EofParsingNumber,
    EofParsingObject,
    EofParsingString,
    EofParsingValue,

    ExpectedBool,
    ExpectedClosingBrace,
    ExpectedClosingBracket,
    ExpectedColon,
    ExpectedComma,
    ExpectedComment,
    ExpectedIdentifier,
    ExpectedNull,
    ExpectedNumber,
    ExpectedOpeningBrace,
    ExpectedOpeningBracket,
    ExpectedString,
    ExpectedStringOrObject,
    ExpectedValue,

    InvalidBytes,
    InvalidEscapeSequence,
    InvalidKey,
    LeadingZero,
    LineTerminatorInString,
    OverflowParsingNumber,
    TrailingCharacters,
};

auto to_str(ErrorCode code) -> Str;

/// where an error is
struct Position
{
    /// the first line is line 0
    u32 line = 0;
    /// in Unicode scalar values, the first column is column 0
    u32 column = 0;

public:
    /// `offset` is in bytes
    static auto from_offset(usize offset, Str input) -> Position;

    auto operator==(const Position& other) const -> bool = default;

    // trait: fmt::Display. counts from 1, like editors do
    void fmt(auto& f) const { f.write_fmt("line {} column {}", line + 1, column + 1); }
};

/// an error serializing or deserializing JSON5
class Error
{
    struct Inner
    {
        Option<ErrorCode> code{};
        String message{};
        Option<Position> position{};
    };

    // the results of the parser stay small
    Box<Inner> m_inner;

    explicit Error(Inner inner) : m_inner{Box<Inner>::new_(mem::move(inner))} {}

public:
    static auto new_(ErrorCode code) -> Error;
    static auto new_at(Position position, ErrorCode code) -> Error;
    static auto custom(String message) -> Error;
    static auto custom_at(Position position, String message) -> Error;

    /// sets the position, unless there is one
    auto with_position(Position position) && -> Error;

    /// none if the error has a message
    auto code() const -> Option<ErrorCode> { return m_inner->code; }

    /// none if the input ended, and the error is not in an array or an object
    auto position() const -> Option<Position> { return m_inner->position; }

    /// the text without the position
    auto message() const IB_LIFETIMEBOUND -> Str;

    // trait: Clone
    auto clone() const -> Error;

    // trait: ops::Eq
    auto operator==(const Error& other) const -> bool;

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        f.write_str(this->message());
        if (m_inner->position)
        {
            f.write_fmt(" at {}", *m_inner->position);
        }
    }
};

template <typename T = Unit>
using Result = result::Result<T, Error>;

}  // namespace ib::json5
