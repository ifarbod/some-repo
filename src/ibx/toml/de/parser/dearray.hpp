// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/parser/dearray.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "serde_spanned.hpp"
#include "toml/map.hpp"

namespace ib::toml::de
{

using serde_spanned::Spanned;

class DeValue;

/// the elements of an array, with where they are
class DeArray
{
    Vec<Spanned<DeValue>> m_items{};
    bool m_is_array_of_tables = false;

public:
    DeArray() = default;

    void push(Spanned<DeValue> val);

    auto len() const -> usize { return m_items.len(); }

    auto is_empty() const -> bool { return m_items.is_empty(); }

    auto get(usize idx) const -> Option<const Spanned<DeValue>&>;
    auto get_mut(usize idx) -> Option<Spanned<DeValue>&>;

    auto operator[](usize idx) const IB_LIFETIMEBOUND->const Spanned<DeValue>&;

    auto as_slice() const IB_LIFETIMEBOUND -> Slice<const Spanned<DeValue>>;

    auto as_mut_slice() IB_LIFETIMEBOUND -> Slice<Spanned<DeValue>>;

    auto begin() const -> const Spanned<DeValue>*;

    auto end() const -> const Spanned<DeValue>*;

    auto clone() const -> DeArray;

private:
    friend struct toml::detail::Access;
};

}  // namespace ib::toml::de
