// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_writer/src/integer.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_writer/write.hpp"

namespace ib::toml_writer
{

template <trait::int_ N>
class TomlInteger;

/// describes how an integer is formatted, in decimal by default
class TomlIntegerFormat
{
    template <trait::int_ N>
    friend class TomlInteger;

    enum class Radix : u8
    {
        Decimal,
        HexUpper,
        HexLower,
        Octal,
        Binary,
    };
    Radix m_radix = Radix::Decimal;

    explicit TomlIntegerFormat(Radix radix) : m_radix{radix} {}

public:
    TomlIntegerFormat() = default;

    auto as_decimal() const -> TomlIntegerFormat { return TomlIntegerFormat{Radix::Decimal}; }

    auto as_hex_upper() const -> TomlIntegerFormat { return TomlIntegerFormat{Radix::HexUpper}; }

    auto as_hex_lower() const -> TomlIntegerFormat { return TomlIntegerFormat{Radix::HexLower}; }

    auto as_octal() const -> TomlIntegerFormat { return TomlIntegerFormat{Radix::Octal}; }

    auto as_binary() const -> TomlIntegerFormat { return TomlIntegerFormat{Radix::Binary}; }

    /// nothing if the integer cannot be formatted: a negative one has to be decimal
    template <trait::int_ N>
    auto format(N value) const -> Option<TomlInteger<N>>
    {
        if constexpr (trait::sint_<N>)
        {
            if (m_radix != Radix::Decimal && value < 0)
            {
                return {};
            }
        }
        return TomlInteger<N>{value, *this};
    }
};

/// an integer value, and how it is formatted
template <trait::int_ N>
class TomlInteger
{
    friend class TomlIntegerFormat;
    N m_value;
    TomlIntegerFormat m_format;

    TomlInteger(N value, TomlIntegerFormat format) : m_value{value}, m_format{format} {}

public:
    explicit TomlInteger(N value) : m_value{value}, m_format{} {}

    void write_toml_value(auto& writer) const
    {
        using Radix = TomlIntegerFormat::Radix;

        auto is_neg = false;
        auto rest = u64{0};
        if constexpr (trait::sint_<N>)
        {
            is_neg = m_value < 0;
            rest = num::unsigned_abs(m_value);
        }
        else
        {
            rest = m_value;
        }

        auto radix = 10U;
        auto prefix = Str{is_neg ? "-" : ""};
        switch (m_format.m_radix)
        {
            case Radix::Decimal:
                break;
            case Radix::HexUpper:
            case Radix::HexLower:
                radix = 16;
                prefix = "0x";
                break;
            case Radix::Octal:
                radix = 8;
                prefix = "0o";
                break;
            case Radix::Binary:
                radix = 2;
                prefix = "0b";
                break;
        }
        const auto digits = m_format.m_radix == Radix::HexUpper ? "0123456789ABCDEF" : "0123456789abcdef";

        static constexpr usize BUF_LEN = 64;
        char buf[BUF_LEN];
        auto pos = BUF_LEN;
        do
        {
            buf[--pos] = digits[rest % radix];
            rest /= radix;
        } while (rest != 0);

        writer.write_str(prefix);
        writer.write_str(Str{buf + pos, BUF_LEN - pos});
    }
};

}  // namespace ib::toml_writer
