// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/ser/error.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"
#include "toml_edit/error.hpp"

namespace ib::toml_edit::ser
{

/// a value that has no representation in TOML
class Error
{
public:
    enum class Kind : u8
    {
        UnsupportedType,
        OutOfRange,
        UnsupportedNone,
        KeyNotString,
        DateInvalid,
        Custom,
    };

private:
    Kind m_kind;
    String m_text;  // the type, or the message

public:
    /// `type` is empty if it is not known
    static auto unsupported_type(Str type) -> Error { return Error{Kind::UnsupportedType, String::from(type)}; }

    static auto out_of_range(Str type) -> Error { return Error{Kind::OutOfRange, String::from(type)}; }

    static auto unsupported_none() -> Error { return Error{Kind::UnsupportedNone, String{}}; }

    static auto key_not_string() -> Error { return Error{Kind::KeyNotString, String{}}; }

    static auto date_invalid() -> Error { return Error{Kind::DateInvalid, String{}}; }

    static auto custom(String message) -> Error { return Error{Kind::Custom, mem::move(message)}; }

    static auto from(const TomlError& error) -> Error { return Error::custom(string::format("{}", error)); }

    auto into_toml_error() const -> TomlError { return TomlError::custom(string::format("{}", *this), {}); }

    auto kind() const -> Kind { return m_kind; }

    auto clone() const -> Error { return Error{m_kind, m_text.clone()}; }

    auto operator==(const Error& other) const -> bool { return m_kind == other.m_kind && m_text == other.m_text; }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        switch (m_kind)
        {
            case Kind::UnsupportedType:
                f.write_fmt("unsupported {} type", m_text.is_empty() ? Str{"rust"} : m_text.as_str());
                break;
            case Kind::OutOfRange:
                m_text.is_empty() ? f.write_str("out-of-range value")
                                  : f.write_fmt("out-of-range value for {} type", m_text);
                break;
            case Kind::UnsupportedNone:
                f.write_str("unsupported None value");
                break;
            case Kind::KeyNotString:
                f.write_str("map key was not a string");
                break;
            case Kind::DateInvalid:
                f.write_str("a serialized date was invalid");
                break;
            case Kind::Custom:
                f.write_str(m_text.as_str());
                break;
        }
    }

private:
    Error(Kind kind, String text) : m_kind{kind}, m_text{mem::move(text)} {}
};

}  // namespace ib::toml_edit::ser
