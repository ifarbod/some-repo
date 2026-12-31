// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_writer/src/string.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_writer/write.hpp"

namespace ib::toml_writer
{

enum class Encoding : u8
{
    Unquoted,  // only for keys
    LiteralString,
    BasicString,
    MlLiteralString,
    MlBasicString,
};

/// a string value, and how it is encoded
class IB_GSL_POINTER TomlString
{
    friend class TomlStringBuilder;
    Str m_decoded;
    Encoding m_encoding;
    bool m_subset;   // no encoding has to escape anything
    bool m_newline;  // there is a newline

    TomlString(Str decoded IB_LIFETIMEBOUND, Encoding encoding, bool subset, bool newline)
        : m_decoded{decoded}, m_encoding{encoding}, m_subset{subset}, m_newline{newline}
    {
    }

public:
    void write_toml_value(auto& writer) const;
};

/// picks the encoding of a string value. the ones that return an `Option` cannot encode every string, or do it only
/// if nothing has to be escaped
class IB_GSL_POINTER TomlStringBuilder
{
    struct Metrics
    {
        bool subset = false;
        u8 max_seq_single_quotes = 0;
        u8 max_seq_double_quotes = 0;
        bool escape_codes = false;  // there are control characters
        bool escape = false;        // there are backslashes
        bool newline = false;
    };

    Str m_decoded;
    Metrics m_metrics;

public:
    explicit TomlStringBuilder(Str decoded IB_LIFETIMEBOUND);

    auto as_default() const -> TomlString;
    auto as_literal() const -> Option<TomlString>;
    auto as_ml_literal() const -> Option<TomlString>;
    auto as_basic_pretty() const -> Option<TomlString>;
    auto as_ml_basic_pretty() const -> Option<TomlString>;
    auto as_basic() const -> TomlString;
    auto as_ml_basic() const -> TomlString;

private:
    auto with(Encoding encoding) const -> TomlString;
};

/// a key, and how it is encoded
class IB_GSL_POINTER TomlKey
{
    friend class TomlKeyBuilder;
    Str m_decoded;
    Encoding m_encoding;

    TomlKey(Str decoded IB_LIFETIMEBOUND, Encoding encoding) : m_decoded{decoded}, m_encoding{encoding} {}

public:
    void write_toml_key(auto& writer) const;
};

/// picks the encoding of a key
class IB_GSL_POINTER TomlKeyBuilder
{
    struct Metrics
    {
        bool unquoted = false;
        bool single_quotes = false;
        bool double_quotes = false;
        bool escape_codes = false;
        bool escape = false;
    };

    Str m_decoded;
    Metrics m_metrics;

public:
    explicit TomlKeyBuilder(Str decoded IB_LIFETIMEBOUND);

    auto as_default() const -> TomlKey;
    auto as_unquoted() const -> Option<TomlKey>;
    auto as_literal() const -> Option<TomlKey>;
    auto as_basic_pretty() const -> Option<TomlKey>;
    auto as_basic() const -> TomlKey;
};

namespace detail
{

/// a run of characters that need no escaping, and what follows it
struct Escaped
{
    usize unescaped_len;  // the length of the run
    usize len;            // the length of the run and the escaped character
    char escape[6];       // the escape sequence
    u8 escape_len;        // 0 at the end of the string
};

/// the first character of a basic string that has to be escaped
auto next_escape(Str stream, bool is_ml) -> Escaped;

void write_string(Str decoded, Encoding encoding, bool subset, bool newline, auto& writer)
{
    const auto is_ml = encoding == Encoding::MlLiteralString || encoding == Encoding::MlBasicString;
    const auto is_basic = encoding == Encoding::BasicString || encoding == Encoding::MlBasicString;
    const auto delimiter = encoding == Encoding::Unquoted ? Str{}
                           : is_basic                     ? (is_ml ? Str{"\"\"\""} : Str{"\""})
                                                          : (is_ml ? Str{"'''"} : Str{"'"});

    writer.write_str(delimiter);
    if (!subset && newline && is_ml)
    {
        // a newline right after the delimiter is not a part of the string
        writer.write_str("\n");
    }
    if (subset || !is_basic)
    {
        writer.write_str(decoded);
    }
    else
    {
        for (auto stream = decoded; !stream.is_empty();)
        {
            const auto esc = detail::next_escape(stream, is_ml);
            writer.write_str(Str{stream.ptr(), esc.unescaped_len});
            writer.write_str(Str{esc.escape, esc.escape_len});
            stream = Str{stream.ptr() + esc.len, stream.len() - esc.len};
        }
    }
    writer.write_str(delimiter);
}

}  // namespace detail

void TomlString::write_toml_value(auto& writer) const
{
    detail::write_string(m_decoded, m_encoding, m_subset, m_newline, writer);
}

void TomlKey::write_toml_key(auto& writer) const
{
    detail::write_string(m_decoded, m_encoding, false, false, writer);
}

}  // namespace ib::toml_writer
