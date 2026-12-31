// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_writer/src/value.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_writer/integer.hpp"
#include "toml_writer/key.hpp"
#include "toml_writer/string.hpp"

namespace ib::toml_writer
{

namespace detail
{

void write_float(trait::flt_ auto value, auto& writer)
{
    if (__builtin_isnan(value))
    {
        writer.write_str(__builtin_signbit(value) ? "-nan" : "nan");
        return;
    }

    const auto text = flt::Shortest{value};
    writer.write_str(text.as_str());
    // it has to look like a float
    if (!__builtin_isinf(value) && !text.as_str().contains('.'))
    {
        writer.write_str(".0");
    }
}

}  // namespace detail

/// writes a value. a type of its own provides `write_toml_value(writer)`, the scalars, the strings, the slices and the
/// maps are encoded by default
template <typename T>
void write_toml_value(const T& value, auto& writer)
{
    if constexpr (requires { value.write_toml_value(writer); })
    {
        value.write_toml_value(writer);
    }
    else if constexpr (trait::same_<T, bool>)
    {
        writer.write_str(value ? "true" : "false");
    }
    else if constexpr (trait::int_<T>)
    {
        TomlInteger<T>{value}.write_toml_value(writer);
    }
    else if constexpr (trait::flt_<T>)
    {
        detail::write_float(value, writer);
    }
    else if constexpr (trait::same_<T, char32_t>)
    {
        u8 buf[4] = {};
        const auto s = Str::from_utf8(chr::encode_utf8(buf, value));
        TomlStringBuilder{s}.as_default().write_toml_value(writer);
    }
    else if constexpr (requires { Str{value}; })
    {
        TomlStringBuilder{Str{value}}.as_default().write_toml_value(writer);
    }
    else if constexpr (requires { value.as_str(); })
    {
        TomlStringBuilder{value.as_str()}.as_default().write_toml_value(writer);
    }
    else if constexpr (requires { value.contains_key(Str{}); })
    {
        writer.write_str("{");
        auto is_first = true;
        value.iter().for_each(
            [&](const auto& kv)
            {
                writer.write_str(is_first ? " " : ", ");
                is_first = false;
                toml_writer::write_toml_key(kv.template get<0>(), writer);
                writer.write_str(" = ");
                toml_writer::write_toml_value(kv.template get<1>(), writer);
            });
        writer.write_str(is_first ? "}" : " }");
    }
    else
    {
        writer.write_str("[");
        auto is_first = true;
        for (const auto& x : value)
        {
            writer.write_str(is_first ? "" : ", ");
            is_first = false;
            toml_writer::write_toml_value(x, writer);
        }
        writer.write_str("]");
    }
}

auto to_toml_value(const auto& value) -> String
{
    auto res = String{};
    toml_writer::write_toml_value(value, res);
    return res;
}

template <typename W>
void TomlWrite<W>::value(const auto& value)
{
    toml_writer::write_toml_value(value, m_out);
}

}  // namespace ib::toml_writer
