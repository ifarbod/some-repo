// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/serde_spanned/src/{spanned,de}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"

namespace ib::serde_spanned
{

/// a value, and the range of bytes in the source that defines it.
/// comparing, hashing, formatting and serializing it is up to the value alone
template <typename T>
class Spanned
{
    Range<usize> m_span{0, 0};
    T m_value{};

public:
    Spanned() = default;
    Spanned(Range<usize> span, T value) : m_span{span}, m_value{mem::move(value)} {}

    auto span() const -> Range<usize> { return m_span; }

    auto get_ref() const IB_LIFETIMEBOUND -> const T& { return m_value; }

    auto get_mut() IB_LIFETIMEBOUND -> T& { return m_value; }

    auto into_inner() && -> T { return mem::move(m_value); }

    // trait: Deref
    auto operator*() const IB_LIFETIMEBOUND->const T& { return m_value; }

    auto operator*() IB_LIFETIMEBOUND->T& { return m_value; }

    auto operator->() const IB_LIFETIMEBOUND->const T* IB_NONNULL { return &m_value; }

    auto operator->() IB_LIFETIMEBOUND->T* IB_NONNULL { return &m_value; }

public:
    // trait: Borrow<str>, a map with spanned strings as its keys can be searched for a `Str`
    auto as_str() const -> Str
        requires requires(const T& x) { x.as_str(); }
    {
        return m_value.as_str();
    }

    // trait: Clone
    auto clone() const -> Spanned
    {
        if constexpr (requires { m_value.clone(); })
        {
            return Spanned{m_span, m_value.clone()};
        }
        else
        {
            return Spanned{m_span, T(m_value)};
        }
    }

    // trait: ops::Eq
    auto operator==(const Spanned& other) const -> bool { return m_value == other.m_value; }

    // trait: ops::Ord
    auto cmp(const Spanned& other) const -> i32
    {
        if constexpr (requires { m_value.as_str(); })
        {
            return m_value.as_str().cmp(other.m_value.as_str());
        }
        else
        {
            return m_value < other.m_value ? -1 : (other.m_value < m_value ? 1 : 0);
        }
    }

    auto operator<=>(const Spanned& other) const -> i32 { return this->cmp(other); }

    // trait: hash::Hash
    void hash(auto& state) const { state.write_any(m_value); }

    // trait: fmt::Display
    void fmt(auto& f) const { f.write_val(m_value); }

public:
    // trait: serde::Serialize
    auto serialize(auto& ser) const { return ser.serialize_any(m_value); }

    // trait: serde::Deserialize
    /// a deserializer that knows where its values are has `current_span() -> Result<Range<usize>>`
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Spanned>
    {
        static_assert(requires { des.current_span(); }, "Spanned: the deserializer does not support spans");
        auto span_res = des.current_span();
        _TRY(span_res);
        auto res = des.template deserialize_any<T>();
        _TRY(res);
        return Spanned{span_res.unwrap_unchecked(), res.unwrap_unchecked()};
    }
};

}  // namespace ib::serde_spanned
