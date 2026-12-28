// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/key.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/error.hpp"
#include "toml_edit/repr.hpp"

namespace ib::toml_edit
{

/// a key, with the way it is written and what is around it.
///
/// comparing and hashing it is up to its value alone.
///
/// the decor of a key depends on where it is: in `a.b.c = 1`, `c` is a leaf, and `a` and `b` are dotted. a table is
/// the parent of many keys, so its key has both
class Key
{
    String m_key;
    Option<Repr> m_repr;
    Decor m_leaf_decor;
    Decor m_dotted_decor;

public:
    Key(const char* key) : m_key{String::from(Str{key})} {}
    Key(Str key) : m_key{String::from(key)} {}
    Key(String key) : m_key{mem::move(key)} {}

    /// parses a dotted key, like `a . "b"`
    static auto parse(Str repr, const ParseOptions& opts = {}) -> Result<Vec<Key>, TomlError>;

    /// parses a simple key, like `a` or `"b"`
    static auto from_str(Str repr) -> Result<Key, TomlError>;

    auto with_repr_unchecked(Repr repr) && -> Key;
    auto with_leaf_decor(Decor decor) && -> Key;
    auto with_dotted_decor(Decor decor) && -> Key;

public:
    /// the key itself, without quotes and escapes
    auto get() const IB_LIFETIMEBOUND -> Str { return m_key.as_str(); }

    auto as_str() const IB_LIFETIMEBOUND -> Str { return m_key.as_str(); }

    auto into_string() && -> String { return mem::move(m_key); }

    /// none if it is written in the default way
    auto as_repr() const -> Option<const Repr&>
    {
        return m_repr ? Option<const Repr&>{*m_repr} : Option<const Repr&>{};
    }

    auto default_repr() const -> Repr;
    auto display_repr() const IB_LIFETIMEBOUND -> CowStr;

    auto leaf_decor() const IB_LIFETIMEBOUND -> const Decor& { return m_leaf_decor; }

    auto leaf_decor_mut() IB_LIFETIMEBOUND -> Decor& { return m_leaf_decor; }

    auto dotted_decor() const IB_LIFETIMEBOUND -> const Decor& { return m_dotted_decor; }

    auto dotted_decor_mut() IB_LIFETIMEBOUND -> Decor& { return m_dotted_decor; }

    /// where it is in a read-only `Document`
    auto span() const -> Option<Range<usize>> { return m_repr ? m_repr->span() : Option<Range<usize>>{}; }

    /// writes it in the default way
    void fmt();

    auto clone() const -> Key;

    auto operator==(const Key& other) const -> bool { return this->get() == other.get(); }

    auto operator==(Str other) const -> bool { return this->get() == other; }

    auto operator<=>(const Key& other) const -> i32 { return this->get().cmp(other.get()); }

    // trait: hash::Hash
    void hash(auto& state) const { this->get().hash(state); }

    // trait: fmt::Display
    void fmt(auto& f) const { f.write_str(this->display_repr().as_str()); }

public:
    void despan(const Arc<String>& input);
};

/// a key that is in a table: how it is written can be changed, what it is cannot
class IB_GSL_POINTER KeyMut
{
    Key& m_key;

public:
    explicit KeyMut(Key& key IB_LIFETIMEBOUND) : m_key{key} {}

    auto get() const -> Str { return m_key.get(); }

    auto as_str() const -> Str { return m_key.get(); }

    auto as_repr() const -> Option<const Repr&> { return m_key.as_repr(); }

    auto default_repr() const -> Repr { return m_key.default_repr(); }

    auto display_repr() const -> CowStr { return m_key.display_repr(); }

    auto leaf_decor() const -> const Decor& { return m_key.leaf_decor(); }

    auto leaf_decor_mut() const -> Decor& { return m_key.leaf_decor_mut(); }

    auto dotted_decor() const -> const Decor& { return m_key.dotted_decor(); }

    auto dotted_decor_mut() const -> Decor& { return m_key.dotted_decor_mut(); }

    void fmt() const { m_key.fmt(); }

    auto operator==(Str other) const -> bool { return m_key == other; }

    // trait: fmt::Display
    void fmt(auto& f) const { static_cast<const Key&>(m_key).fmt(f); }
};

}  // namespace ib::toml_edit
