// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/{item,index}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/array_of_tables.hpp"
#include "toml_edit/value.hpp"

namespace ib::toml_edit
{

/// what a key of a table refers to: a value, a table, or an array of tables
class Item
{
    struct Empty
    {
    };

    using Inn = Variant<Empty, toml_edit::Value, toml_edit::Table, toml_edit::ArrayOfTables>;
    Inn m_inn;

public:
    enum class Kind : u8
    {
        None,
        Value,
        Table,
        ArrayOfTables,
    };

public:
    /// none: a key without a value, that is not written
    Item() : m_inn{Empty{}} {}

    Item(toml_edit::Value val) : m_inn{mem::move(val)} {}
    Item(toml_edit::Table val) : m_inn{mem::move(val)} {}
    Item(toml_edit::ArrayOfTables val) : m_inn{mem::move(val)} {}

    /// everything that converts to a value
    template <typename T>
        requires(!trait::any_<T, Item, toml_edit::Value, toml_edit::Table, toml_edit::ArrayOfTables> &&
                 requires(T x) { toml_edit::Value{mem::move(x)}; })
    Item(T val) : m_inn{toml_edit::Value{mem::move(val)}}
    {
    }

    ~Item();
    Item(Item&& other);
    Item& operator=(Item&& other);

    /// parses a value
    static auto from_str(Str s, const ParseOptions& opts = {}) -> Result<Item, TomlError>;

    auto clone() const -> Item;

public:
    auto kind() const -> Kind { return Kind(m_inn.tag()); }

    auto type_name() const -> Str;

    auto as_value() const -> Option<const toml_edit::Value&> { return m_inn.as<toml_edit::Value>(); }

    auto as_value_mut() -> Option<toml_edit::Value&> { return m_inn.as_mut<toml_edit::Value>(); }

    auto as_table() const -> Option<const toml_edit::Table&> { return m_inn.as<toml_edit::Table>(); }

    auto as_table_mut() -> Option<toml_edit::Table&> { return m_inn.as_mut<toml_edit::Table>(); }

    auto as_array_of_tables() const -> Option<const toml_edit::ArrayOfTables&>
    {
        return m_inn.as<toml_edit::ArrayOfTables>();
    }

    auto as_array_of_tables_mut() -> Option<toml_edit::ArrayOfTables&>
    {
        return m_inn.as_mut<toml_edit::ArrayOfTables>();
    }

    auto is_none() const -> bool { return this->kind() == Kind::None; }

    auto is_value() const -> bool { return this->kind() == Kind::Value; }

    auto is_table() const -> bool { return this->kind() == Kind::Table; }

    auto is_array_of_tables() const -> bool { return this->kind() == Kind::ArrayOfTables; }

public:
    // the functions of `Value`, they return none for something else
    auto as_str() const -> Option<Str>;
    auto as_integer() const -> Option<i64>;
    auto as_float() const -> Option<f64>;
    auto as_bool() const -> Option<bool>;
    auto as_datetime() const -> Option<const Datetime&>;
    auto as_array() const -> Option<const Array&>;
    auto as_array_mut() -> Option<Array&>;
    auto as_inline_table() const -> Option<const InlineTable&>;
    auto as_inline_table_mut() -> Option<InlineTable&>;

    auto as_table_like() const -> Option<TableLikeRef>;
    auto as_table_like_mut() -> Option<TableLikeMut>;

    auto is_str() const -> bool { return this->as_str().is_some(); }

    auto is_integer() const -> bool { return this->as_integer().is_some(); }

    auto is_float() const -> bool { return this->as_float().is_some(); }

    auto is_bool() const -> bool { return this->as_bool().is_some(); }

    auto is_datetime() const -> bool { return this->as_datetime().is_some(); }

    auto is_array() const -> bool { return this->as_array().is_some(); }

    auto is_inline_table() const -> bool { return this->as_inline_table().is_some(); }

    auto is_table_like() const -> bool { return this->is_table() || this->is_inline_table(); }

public:
    /// tables become inline tables, only none is returned as an error
    auto into_value() && -> Result<toml_edit::Value, Item>;
    /// an inline table becomes a table, everything else is returned as an error
    auto into_table() && -> Result<toml_edit::Table, Item>;
    /// an array of inline tables becomes an array of tables, everything else is returned as an error
    auto into_array_of_tables() && -> Result<toml_edit::ArrayOfTables, Item>;

    /// makes it a value in place
    void make_value();
    /// makes it a table or an array of tables in place, if it can be one
    void make_item();

    auto or_insert(Item item) IB_LIFETIMEBOUND -> Item&;

    /// where it is in a read-only `Document`
    auto span() const -> Option<Range<usize>>;

public:
    /// an item of a table or an inline table
    auto get(Str key) const -> Option<const Item&>;
    /// an item of an array or an array of tables
    auto get(trait::int_ auto idx) const -> Option<const Item&> { return this->get_index(usize(idx)); }

    /// like the mutable `operator[]`, but none if it is no table
    auto get_mut(Str key) -> Option<Item&>;
    auto get_mut(trait::int_ auto idx) -> Option<Item&> { return this->get_index_mut(usize(idx)); }

    /// panics if there is no such item
    auto operator[](Str key) const -> const Item&;
    auto operator[](trait::int_ auto idx) const -> const Item& { return this->get(idx).expect("index not found"); }

    /// adds a none item if there is no such key. an item that is none itself becomes an inline table. panics if it is
    /// something else
    auto operator[](Str key) -> Item&;
    auto operator[](trait::int_ auto idx) -> Item& { return this->get_mut(idx).expect("index not found"); }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        m_inn.map(
            [&](const auto& val)
            {
                if constexpr (requires { val.fmt(f); })
                {
                    val.fmt(f);
                }
            });
    }

public:
    void despan(const Arc<String>& input);

private:
    auto get_index(usize idx) const -> Option<const Item&>;
    auto get_index_mut(usize idx) -> Option<Item&>;
};

/// an item with a value that is written in the default way
inline auto value(Value val) -> Item
{
    return Item{mem::move(val)};
}

/// an empty table
inline auto table() -> Item
{
    return Item{Table{}};
}

/// an empty array of tables
inline auto array() -> Item
{
    return Item{ArrayOfTables{}};
}

/// a key of a table, that may or may not have an item.
/// the table must not be touched otherwise as long as the entry is alive
class IB_GSL_POINTER Entry
{
    collections::Entry<KeyValuePairs> m_inn;

public:
    explicit Entry(collections::Entry<KeyValuePairs> inn) : m_inn{mem::move(inn)} {}

    auto key() const -> Str { return m_inn.key().get(); }

    auto is_occupied() const -> bool { return m_inn.is_occupied(); }

    auto is_vacant() const -> bool { return m_inn.is_vacant(); }

    /// how the key of an occupied entry is written
    auto key_mut() -> KeyMut { return KeyMut{m_inn.stored_key_mut()}; }

    auto get() const -> Option<const Item&> { return m_inn.get(); }

    auto get_mut() -> Option<Item&> { return m_inn.get_mut(); }

    /// sets the item, and returns the old one
    auto insert(Item item) -> Option<Item> { return m_inn.insert(mem::move(item)); }

    /// removes an occupied entry
    auto remove() -> Item { return m_inn.remove(); }

    auto or_insert(Item item) -> Item& { return m_inn.or_insert(mem::move(item)); }

    auto or_insert_with(auto&& f) -> Item& { return m_inn.or_insert_with(f); }
};

/// an `Entry` of an inline table
class IB_GSL_POINTER InlineEntry
{
    collections::Entry<KeyValuePairs> m_inn;

public:
    /// an existing item has to be a value
    explicit InlineEntry(collections::Entry<KeyValuePairs> inn) : m_inn{mem::move(inn)} {}

    auto key() const -> Str { return m_inn.key().get(); }

    auto is_occupied() const -> bool { return m_inn.is_occupied(); }

    auto is_vacant() const -> bool { return m_inn.is_vacant(); }

    /// how the key of an occupied entry is written
    auto key_mut() -> KeyMut { return KeyMut{m_inn.stored_key_mut()}; }

    auto get() const -> Option<const Value&>;
    auto get_mut() -> Option<Value&>;

    /// sets the value, and returns the old one
    auto insert(Value val) -> Option<Value>;

    /// removes an occupied entry
    auto remove() -> Value;

    auto or_insert(Value val) -> Value& { return *m_inn.or_insert(Item{mem::move(val)}).as_value_mut(); }

    auto or_insert_with(auto&& f) -> Value&
    {
        return *m_inn.or_insert_with([&] { return Item{Value{f()}}; }).as_value_mut();
    }
};

namespace detail
{

/// what is private to the crate
struct Access
{
    static auto items(auto& table) -> auto& { return table.m_items; }

    static auto values(auto& array) -> auto& { return array.m_values; }

    static void set_span(auto& x, Option<Range<usize>> span) { x.m_span = span; }

    static void set_decor(auto& x, Decor decor) { x.m_decor = mem::move(decor); }

    static void set_implicit(InlineTable& table, bool implicit) { table.m_implicit = implicit; }
};

}  // namespace detail

// MARK: the templates that need complete types

void Array::retain(auto&& f)
{
    m_values.retain([&](const Item& item) -> bool { return item.is_value() && f(*item.as_value()); });
}

void Array::sort_by(auto&& f)
{
    collections::detail::sort_by(
        m_values, [&](const Item& b, const Item& a) -> bool { return f(*b.as_value(), *a.as_value()) < 0; });
}

void ArrayOfTables::retain(auto&& f)
{
    m_values.retain([&](const Item& item) -> bool { return item.is_table() && f(*item.as_table()); });
}

void InlineTable::sort_values_by(auto&& f)
{
    m_items.sort_by(
        [&](const Key& k1, const Item& v1, const Key& k2, const Item& v2) -> i32
        {
            if (v1.is_value() && v2.is_value())
            {
                return f(k1, *v1.as_value(), k2, *v2.as_value());
            }
            return i32(v1.is_value()) - i32(v2.is_value());
        });
    m_items.iter_mut().for_each(
        [&](auto& entry)
        {
            if (auto table = entry.template get<1>().as_inline_table_mut(); table && table->is_dotted())
            {
                table->sort_values_by(f);
            }
        });
}

void InlineTable::into_each(auto&& f) &&
{
    mem::move(m_items).into_each(
        [&](Key key, Item item)
        {
            if (auto val = item.as_value_mut())
            {
                f(mem::move(key).into_string(), mem::move(*val));
            }
        });
}

void InlineTable::retain(auto&& f)
{
    m_items.retain(
        [&](const Key& key, Item& item) -> bool { return item.is_value() && f(key.get(), *item.as_value_mut()); });
}

void Table::sort_values_by(auto&& f)
{
    m_items.sort_by(f);
    m_items.iter_mut().for_each(
        [&](auto& entry)
        {
            if (auto table = entry.template get<1>().as_table_mut(); table && table->is_dotted())
            {
                table->sort_values_by(f);
            }
        });
}

void Table::into_each(auto&& f) &&
{
    mem::move(m_items).into_each([&](Key key, Item item) { f(mem::move(key).into_string(), mem::move(item)); });
}

void Table::retain(auto&& f)
{
    m_items.retain([&](const Key& key, Item& item) -> bool { return f(key.get(), item); });
}

}  // namespace ib::toml_edit
