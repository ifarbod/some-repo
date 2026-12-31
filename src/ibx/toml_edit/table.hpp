// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/table.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/inline_table.hpp"

namespace ib::toml_edit
{

class Entry;

/// a table with a header, `[a]`, or the root of a document. a table of dotted keys is one as well
class Table
{
    friend struct detail::Access;

    Decor m_decor;
    bool m_implicit = false;
    bool m_dotted = false;
    Option<isize> m_position;
    Option<Range<usize>> m_span;
    KeyValuePairs m_items;

public:
    struct Iter : iter::Iterator<Tuple<Str, const toml_edit::Item&>>
    {
        KeyValuePairs::Iter m_inn;
        bool m_with_none;

        Iter(KeyValuePairs::Iter inn, bool with_none) : m_inn{inn}, m_with_none{with_none} {}

        auto len() const -> usize;
        auto next() -> Option<Tuple<Str, const toml_edit::Item&>>;
    };

    struct IterMut : iter::Iterator<Tuple<KeyMut, toml_edit::Item&>>
    {
        KeyValuePairs& m_items;
        bool m_with_none;
        usize m_idx = 0;

        IterMut(KeyValuePairs& items, bool with_none) : m_items{items}, m_with_none{with_none} {}

        auto next() -> Option<Tuple<KeyMut, toml_edit::Item&>>;
    };

public:
    Table();
    ~Table();
    Table(Table&& other);
    Table& operator=(Table&& other);

    /// a table of everything that a range has, which has to be tuples of a key and an item
    static auto from_iter(auto&& entries) -> Table
    {
        auto res = Table{};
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

    auto clone() const -> Table;

    auto into_inline_table() && -> InlineTable;

public:
    /// all the values, with those that are in tables of dotted keys, but not those of the tables with a header
    auto get_values() const -> Vec<PathValue>;

    /// writes the keys and the values in the default way
    void fmt();

    /// sorts by key, tables of dotted keys as well. it has no effect on tables with a header, see `set_position`
    void sort_values();

    /// stable sort, `f(const Key&, const Item&, const Key&, const Item&)` returns a negative number if the first entry
    /// is less
    void sort_values_by(auto&& f);

    /// whether it has no header of its own as long as it has no values: `[a]` is not written if there is only an
    /// `[a.b]`
    auto is_implicit() const -> bool { return m_implicit; }

    void set_implicit(bool implicit) { m_implicit = implicit; }

    /// whether it is written as dotted keys: `a.b = 1` instead of `[a]` and `b = 1`
    auto is_dotted() const -> bool { return m_dotted; }

    void set_dotted(bool yes) { m_dotted = yes; }

    /// where the table is in the document. the tables are written in the order of their positions, one without a
    /// position comes after the one in front of it
    auto position() const -> Option<isize> { return m_position; }

    void set_position(Option<isize> position) { m_position = position; }

    auto decor() const IB_LIFETIMEBOUND -> const Decor& { return m_decor; }

    auto decor_mut() IB_LIFETIMEBOUND -> Decor& { return m_decor; }

    auto key(Str key) const -> Option<const Key&>;
    auto key_mut(Str key) -> Option<KeyMut>;

    /// where its header is in a read-only `Document`
    auto span() const -> Option<Range<usize>> { return m_span; }

public:
    auto iter() const -> Iter;
    auto iter_mut() -> IterMut;

    /// moves every entry out, in order: `f(String, Item)`
    void into_each(auto&& f) &&;

    auto len() const -> usize;
    auto is_empty() const -> bool;
    void clear();

    auto entry(Str key) IB_LIFETIMEBOUND -> Entry;
    /// a new entry gets the key as it is written
    auto entry_format(const Key& key) IB_LIFETIMEBOUND -> Entry;

    auto get(Str key) const -> Option<const Item&>;
    auto get_mut(Str key) -> Option<Item&>;
    auto get_key_value(Str key) const -> Option<Tuple<const Key&, const Item&>>;
    auto get_key_value_mut(Str key) -> Option<Tuple<KeyMut, Item&>>;
    auto contains_key(Str key) const -> bool;
    auto contains_table(Str key) const -> bool;
    auto contains_value(Str key) const -> bool;
    auto contains_array_of_tables(Str key) const -> bool;

    /// adds an item, or replaces an existing one, which stays where it is. the key gets written in the default way
    auto insert(Str key, Item item) -> Option<Item>;
    /// like `insert`, the key gets written like `key`
    auto insert_formatted(const Key& key, Item item) -> Option<Item>;

    auto remove(Str key) -> Option<Item>;
    auto remove_entry(Str key) -> Option<Tuple<Key, Item>>;

    /// keeps the entries for which `f(Str, Item&)` is true
    void retain(auto&& f);

    /// panics if there is no such key
    auto operator[](Str key) const -> const Item&;
    /// adds a none item if there is no such key
    auto operator[](Str key) -> Item&;

    /// only the values, without the header and without other tables
    // trait: fmt::Display
    void fmt(auto& f) const
    {
        auto out = String{};
        this->encode(out);
        f.write_str(out.as_str());
    }

public:
    void despan(const Arc<String>& input);
    void encode(String& out) const;

private:
    void insert_entry(Key key, Item item);
};

/// a `Table` or an `InlineTable`
class IB_GSL_POINTER TableLikeRef
{
protected:
    // one of them is null. they are mutable if it is made from a mutable table
    Table* m_table = nullptr;
    InlineTable* m_inline = nullptr;

public:
    TableLikeRef(const Table& table IB_LIFETIMEBOUND) : m_table{const_cast<Table*>(&table)} {}
    TableLikeRef(const InlineTable& table IB_LIFETIMEBOUND) : m_inline{const_cast<InlineTable*>(&table)} {}

    /// the ones of an inline table can be none
    auto iter() const -> Table::Iter;
    auto len() const -> usize;
    auto is_empty() const -> bool;
    auto get(Str key) const -> Option<const Item&>;
    auto get_key_value(Str key) const -> Option<Tuple<const Key&, const Item&>>;
    auto contains_key(Str key) const -> bool;
    auto get_values() const -> Vec<PathValue>;
    auto is_dotted() const -> bool;
    auto key(Str key) const -> Option<const Key&>;
};

class IB_GSL_POINTER TableLikeMut : public TableLikeRef
{
public:
    TableLikeMut(Table& table IB_LIFETIMEBOUND) : TableLikeRef{table} {}
    TableLikeMut(InlineTable& table IB_LIFETIMEBOUND) : TableLikeRef{table} {}

    auto iter_mut() const -> Table::IterMut;
    void clear() const;
    auto entry(Str key) const -> Entry;
    auto entry_format(const Key& key) const -> Entry;
    auto get_mut(Str key) const -> Option<Item&>;
    auto get_key_value_mut(Str key) const -> Option<Tuple<KeyMut, Item&>>;
    auto insert(Str key, Item item) const -> Option<Item>;
    auto remove(Str key) const -> Option<Item>;
    void fmt() const;
    void sort_values() const;
    void set_dotted(bool yes) const;
    auto key_mut(Str key) const -> Option<KeyMut>;
};

}  // namespace ib::toml_edit
