// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/inline_table.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/array.hpp"
#include "toml_edit/key.hpp"

namespace ib::toml_edit
{

class Table;
class InlineEntry;

using KeyValuePairs = collections::IndexMap<Key, Item>;

/// a value, and the keys that lead to it from a table
struct PathValue
{
    Vec<const Key*> path;
    const Value* value;
};

/// a table that is a value: `{ a = 1, b = 2 }`
class InlineTable
{
    friend struct detail::Access;

    // what is in front of the `}`, behind the last comma
    RawString m_trailing;
    bool m_trailing_comma = false;
    bool m_implicit = false;
    bool m_dotted = false;
    Decor m_decor;
    Option<Range<usize>> m_span;
    KeyValuePairs m_items;

public:
    struct Iter : iter::Iterator<Tuple<Str, const Value&>>
    {
        KeyValuePairs::Iter m_inn;

        explicit Iter(KeyValuePairs::Iter inn) : m_inn{inn} {}

        auto len() const -> usize;
        auto next() -> Option<Tuple<Str, const Value&>>;
    };

    struct IterMut : iter::Iterator<Tuple<KeyMut, Value&>>
    {
        KeyValuePairs& m_items;
        usize m_idx = 0;

        explicit IterMut(KeyValuePairs& items) : m_items{items} {}

        auto next() -> Option<Tuple<KeyMut, Value&>>;
    };

public:
    InlineTable();
    ~InlineTable();
    InlineTable(InlineTable&& other);
    InlineTable& operator=(InlineTable&& other);

    /// a table of everything that a range has, which has to be tuples of a key and a value
    static auto from_iter(auto&& entries) -> InlineTable
    {
        auto res = InlineTable{};
        res.extend(static_cast<decltype(entries)>(entries));
        return res;
    }

    void extend(auto&& entries)
    {
        for (auto&& entry : entries)
        {
            this->insert_entry(mem::move(entry.template get<0>()), mem::move(entry.template get<1>()));
        }
    }

    auto clone() const -> InlineTable;

    auto into_table() && -> Table;

public:
    /// all the values, with those that are in tables of dotted keys
    auto get_values() const -> Vec<PathValue>;

    /// puts everything on one line
    void fmt();

    auto trailing_comma() const -> bool { return m_trailing_comma; }

    void set_trailing_comma(bool yes) { m_trailing_comma = yes; }

    auto trailing() const IB_LIFETIMEBOUND -> const RawString& { return m_trailing; }

    void set_trailing(RawString trailing) { m_trailing = mem::move(trailing); }

    /// sorts by key, tables of dotted keys as well
    void sort_values();

    /// stable sort, `f(const Key&, const Value&, const Key&, const Value&)` returns a negative number if the first
    /// entry is less
    void sort_values_by(auto&& f);

    /// whether it is there only for the sake of a dotted key
    auto is_implicit() const -> bool { return m_implicit; }

    /// whether it is written as dotted keys: `a.b = 1` instead of `a = { b = 1 }`
    auto is_dotted() const -> bool { return m_dotted; }

    void set_dotted(bool yes) { m_dotted = yes; }

    auto decor() const IB_LIFETIMEBOUND -> const Decor& { return m_decor; }

    auto decor_mut() IB_LIFETIMEBOUND -> Decor& { return m_decor; }

    auto key(Str key) const -> Option<const Key&>;
    auto key_mut(Str key) -> Option<KeyMut>;

    /// where it is in a read-only `Document`
    auto span() const -> Option<Range<usize>> { return m_span; }

public:
    auto iter() const -> Iter;
    auto iter_mut() -> IterMut;

    /// moves every entry out, in order: `f(String, Value)`
    void into_each(auto&& f) &&;

    auto len() const -> usize;
    auto is_empty() const -> bool;
    void clear();

    auto entry(Str key) IB_LIFETIMEBOUND -> InlineEntry;
    /// a new entry gets the key as it is written
    auto entry_format(const Key& key) IB_LIFETIMEBOUND -> InlineEntry;

    auto get(Str key) const -> Option<const Value&>;
    auto get_mut(Str key) -> Option<Value&>;
    auto get_key_value(Str key) const -> Option<Tuple<const Key&, const Item&>>;
    auto get_key_value_mut(Str key) -> Option<Tuple<KeyMut, Item&>>;
    auto contains_key(Str key) const -> bool;
    auto get_or_insert(Str key, Value val) IB_LIFETIMEBOUND -> Value&;

    /// adds a value, or replaces an existing one, which stays where it is. the key gets written in the default way
    auto insert(Str key, Value val) -> Option<Value>;

    auto remove(Str key) -> Option<Value>;
    auto remove_entry(Str key) -> Option<Tuple<Key, Value>>;

    /// keeps the entries for which `f(Str, Value&)` is true
    void retain(auto&& f);

    /// panics if there is no such key
    auto operator[](Str key) const -> const Value&;
    auto operator[](Str key) -> Value&;

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        auto out = String{};
        this->encode(out, "", "");
        f.write_str(out.as_str());
    }

public:
    void despan(const Arc<String>& input);
    void encode(String& out, Str default_prefix, Str default_suffix) const;

private:
    void insert_entry(Key key, Value val);
};

}  // namespace ib::toml_edit
