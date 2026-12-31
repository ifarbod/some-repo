// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/repr.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/collections.hpp"
#include "toml_datetime.hpp"
#include "toml_edit/raw_string.hpp"
#include "toml_parser/decoder.hpp"

namespace ib::toml_edit
{

using toml_datetime::Date;
using toml_datetime::Datetime;
using toml_datetime::DatetimeParseError;
using toml_datetime::Offset;
using toml_datetime::Time;

using toml_parser::CowStr;

/// how a key or a value is written
class Repr
{
    RawString m_raw;

public:
    /// `raw` has to be valid TOML
    static auto new_unchecked(RawString raw) -> Repr { return Repr{mem::move(raw)}; }

    auto as_raw() const IB_LIFETIMEBOUND -> const RawString& { return m_raw; }

    auto span() const -> Option<Range<usize>> { return m_raw.span(); }

    auto clone() const -> Repr { return Repr{m_raw.clone()}; }

    auto operator==(const Repr& other) const -> bool { return m_raw == other.m_raw; }

    void fmt(auto& f) const { m_raw.fmt(f); }

    void despan(const Arc<String>& input) { m_raw.despan(input); }

private:
    explicit Repr(RawString raw) : m_raw{mem::move(raw)} {}
};

/// what is around a key or a value: whitespace, and comments where they are allowed.
/// something without a prefix or a suffix gets a default one, that depends on where it is
class Decor
{
    Option<RawString> m_prefix;
    Option<RawString> m_suffix;

public:
    Decor() = default;
    Decor(RawString prefix, RawString suffix) : m_prefix{mem::move(prefix)}, m_suffix{mem::move(suffix)} {}

    /// goes back to the defaults
    void clear();

    auto prefix() const -> Option<const RawString&>;
    void set_prefix(RawString prefix) { m_prefix = Option<RawString>{mem::move(prefix)}; }

    auto suffix() const -> Option<const RawString&>;
    void set_suffix(RawString suffix) { m_suffix = Option<RawString>{mem::move(suffix)}; }

    auto clone() const -> Decor;

    auto operator==(const Decor& other) const -> bool
    {
        return m_prefix == other.m_prefix && m_suffix == other.m_suffix;
    }

public:
    void despan(const Arc<String>& input);
    void encode_prefix(String& out, Str default_text) const;
    void encode_suffix(String& out, Str default_text) const;
};

namespace detail
{

auto to_repr(const String& val) -> Repr;
auto to_repr(i64 val) -> Repr;
auto to_repr(f64 val) -> Repr;
auto to_repr(bool val) -> Repr;
auto to_repr(const Datetime& val) -> Repr;

auto display_repr(const Option<Repr>& repr, auto&& default_repr) -> CowStr
{
    if (repr)
    {
        if (const auto text = repr->as_raw().as_str())
        {
            return CowStr{*text};
        }
    }
    const auto res = default_repr();
    return CowStr{String::from(*res.as_raw().as_str())};
}

}  // namespace detail

/// a scalar value: a `String`, `i64`, `f64`, `bool` or `Datetime`, with the way it is written and what is around it
template <typename T>
class Formatted
{
    T m_value;
    Option<Repr> m_repr;
    Decor m_decor;

public:
    /// a value that is written in the default way
    explicit Formatted(T value) : m_value{mem::move(value)} {}

    auto value() const IB_LIFETIMEBOUND -> const T& { return m_value; }

    auto into_value() && -> T { return mem::move(m_value); }

    /// none if it is written in the default way
    auto as_repr() const -> Option<const Repr&>
    {
        return m_repr ? Option<const Repr&>{*m_repr} : Option<const Repr&>{};
    }

    void set_repr_unchecked(Repr repr) { m_repr = Option<Repr>{mem::move(repr)}; }

    auto default_repr() const -> Repr { return detail::to_repr(m_value); }

    auto display_repr() const IB_LIFETIMEBOUND -> CowStr
    {
        return detail::display_repr(m_repr, [&] { return this->default_repr(); });
    }

    /// where it is in a read-only `Document`
    auto span() const -> Option<Range<usize>> { return m_repr ? m_repr->span() : Option<Range<usize>>{}; }

    auto decor() const IB_LIFETIMEBOUND -> const Decor& { return m_decor; }

    auto decor_mut() IB_LIFETIMEBOUND -> Decor& { return m_decor; }

    /// writes it in the default way
    void fmt() { m_repr = Option<Repr>{}; }

    auto clone() const -> Formatted
    {
        auto res = Formatted{collections::detail::clone(m_value)};
        if (m_repr)
        {
            res.m_repr = Option<Repr>{m_repr->clone()};
        }
        res.m_decor = m_decor.clone();
        return res;
    }

    auto operator==(const Formatted& other) const -> bool
    {
        return m_value == other.m_value && m_repr == other.m_repr && m_decor == other.m_decor;
    }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        auto out = String{};
        this->encode(out, "", "");
        f.write_str(out.as_str());
    }

public:
    void despan(const Arc<String>& input)
    {
        m_decor.despan(input);
        if (m_repr)
        {
            m_repr->despan(input);
        }
    }

    void encode(String& out, Str default_prefix, Str default_suffix) const
    {
        m_decor.encode_prefix(out, default_prefix);
        out.push_str(this->display_repr().as_str());
        m_decor.encode_suffix(out, default_suffix);
    }
};

}  // namespace ib::toml_edit
