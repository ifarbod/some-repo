// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/{item,index}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/item.hpp"

namespace ib::toml_edit
{

Item::~Item() = default;
Item::Item(Item&& other) = default;
Item& Item::operator=(Item&& other) = default;

auto Item::from_str(Str s, const ParseOptions& opts) -> Result<Item, TomlError>
{
    auto res = toml_edit::Value::from_str(s, opts);
    _TRY(res);
    return Item{res.unwrap_unchecked()};
}

auto Item::clone() const -> Item
{
    switch (this->kind())
    {
        case Kind::None:
            break;
        case Kind::Value:
            return Item{this->as_value()->clone()};
        case Kind::Table:
            return Item{this->as_table()->clone()};
        case Kind::ArrayOfTables:
            return Item{this->as_array_of_tables()->clone()};
    }
    return Item{};
}

auto Item::type_name() const -> Str
{
    switch (this->kind())
    {
        case Kind::None:
            return "none";
        case Kind::Value:
            return this->as_value()->type_name();
        case Kind::Table:
            return "table";
        case Kind::ArrayOfTables:
            return "array of tables";
    }
    return {};
}

auto Item::as_str() const -> Option<Str>
{
    const auto val = this->as_value();
    return val ? val->as_str() : Option<Str>{};
}

auto Item::as_integer() const -> Option<i64>
{
    const auto val = this->as_value();
    return val ? val->as_integer() : Option<i64>{};
}

auto Item::as_float() const -> Option<f64>
{
    const auto val = this->as_value();
    return val ? val->as_float() : Option<f64>{};
}

auto Item::as_bool() const -> Option<bool>
{
    const auto val = this->as_value();
    return val ? val->as_bool() : Option<bool>{};
}

auto Item::as_datetime() const -> Option<const Datetime&>
{
    const auto val = this->as_value();
    return val ? val->as_datetime() : Option<const Datetime&>{};
}

auto Item::as_array() const -> Option<const Array&>
{
    const auto val = this->as_value();
    return val ? val->as_array() : Option<const Array&>{};
}

auto Item::as_array_mut() -> Option<Array&>
{
    auto val = this->as_value_mut();
    return val ? val->as_array_mut() : Option<Array&>{};
}

auto Item::as_inline_table() const -> Option<const InlineTable&>
{
    const auto val = this->as_value();
    return val ? val->as_inline_table() : Option<const InlineTable&>{};
}

auto Item::as_inline_table_mut() -> Option<InlineTable&>
{
    auto val = this->as_value_mut();
    return val ? val->as_inline_table_mut() : Option<InlineTable&>{};
}

auto Item::as_table_like() const -> Option<TableLikeRef>
{
    if (const auto table = this->as_table())
    {
        return TableLikeRef{*table};
    }
    if (const auto table = this->as_inline_table())
    {
        return TableLikeRef{*table};
    }
    return {};
}

auto Item::as_table_like_mut() -> Option<TableLikeMut>
{
    if (auto table = this->as_table_mut())
    {
        return TableLikeMut{*table};
    }
    if (auto table = this->as_inline_table_mut())
    {
        return TableLikeMut{*table};
    }
    return {};
}

auto Item::into_value() && -> Result<toml_edit::Value, Item>
{
    if (auto val = this->as_value_mut())
    {
        return mem::move(*val);
    }
    if (auto table = this->as_table_mut())
    {
        return toml_edit::Value{mem::move(*table).into_inline_table()};
    }
    if (auto tables = this->as_array_of_tables_mut())
    {
        return toml_edit::Value{mem::move(*tables).into_array()};
    }
    return mem::move(*this);
}

auto Item::into_table() && -> Result<toml_edit::Table, Item>
{
    if (auto table = this->as_table_mut())
    {
        return mem::move(*table);
    }
    if (auto table = this->as_inline_table_mut())
    {
        return mem::move(*table).into_table();
    }
    return mem::move(*this);
}

auto Item::into_array_of_tables() && -> Result<toml_edit::ArrayOfTables, Item>
{
    if (auto tables = this->as_array_of_tables_mut())
    {
        return mem::move(*tables);
    }
    if (auto array = this->as_array_mut();
        array && !array->is_empty() && array->iter().all([](const auto& val) { return val.is_inline_table(); }))
    {
        auto res = toml_edit::ArrayOfTables{};
        auto& items = detail::Access::values(res);
        items = mem::move(detail::Access::values(*array));
        for (auto& item : items)
        {
            item.make_item();
        }
        return res;
    }
    return mem::move(*this);
}

void Item::make_value()
{
    if (this->is_none() || this->is_value())
    {
        return;
    }
    *this = Item{mem::take(*this).into_value().unwrap()};
}

void Item::make_item()
{
    if (this->is_inline_table())
    {
        *this = Item{mem::take(*this).into_table().unwrap()};
    }
    else if (this->is_array())
    {
        auto res = mem::take(*this).into_array_of_tables();
        if (res.is_ok())
        {
            *this = Item{res.unwrap_unchecked()};
        }
        else
        {
            *this = res.unwrap_err_unchecked();
        }
    }
}

auto Item::or_insert(Item item) -> Item&
{
    if (this->is_none())
    {
        *this = mem::move(item);
    }
    return *this;
}

auto Item::span() const -> Option<Range<usize>>
{
    auto res = Option<Range<usize>>{};
    m_inn.map(
        [&](const auto& val)
        {
            if constexpr (requires { val.span(); })
            {
                res = val.span();
            }
        });
    return res;
}

void Item::despan(const Arc<String>& input)
{
    m_inn.map_mut(
        [&](auto& val)
        {
            if constexpr (requires { val.despan(input); })
            {
                val.despan(input);
            }
        });
}

// MARK: index

auto Item::get(Str key) const -> Option<const Item&>
{
    if (const auto table = this->as_table())
    {
        return table->get(key);
    }
    if (const auto table = this->as_inline_table())
    {
        const auto item = detail::Access::items(*table).get(key);
        return item && !item->is_none() ? item : Option<const Item&>{};
    }
    return {};
}

auto Item::get_mut(Str key) -> Option<Item&>
{
    if (this->is_none())
    {
        *this = Item{InlineTable{}};
    }
    if (auto table = this->as_table_mut())
    {
        return Option<Item&>{(*table)[key]};
    }
    if (auto table = this->as_inline_table_mut())
    {
        auto& items = detail::Access::items(*table);
        if (auto item = items.get_mut(key))
        {
            return item;
        }
        return Option<Item&>{items.entry(Key{key}).or_insert(Item{})};
    }
    return {};
}

auto Item::get_index(usize idx) const -> Option<const Item&>
{
    const auto get_item = [&](const Vec<Item>& items)
    { return idx < items.len() ? Option<const Item&>{items[idx]} : Option<const Item&>{}; };
    if (const auto tables = this->as_array_of_tables())
    {
        return get_item(detail::Access::values(*tables));
    }
    if (const auto array = this->as_array())
    {
        return get_item(detail::Access::values(*array));
    }
    return {};
}

auto Item::get_index_mut(usize idx) -> Option<Item&>
{
    const auto get_item = [&](Vec<Item>& items)
    { return idx < items.len() ? Option<Item&>{items[idx]} : Option<Item&>{}; };
    if (auto tables = this->as_array_of_tables_mut())
    {
        return get_item(detail::Access::values(*tables));
    }
    if (auto array = this->as_array_mut())
    {
        return get_item(detail::Access::values(*array));
    }
    return {};
}

auto Item::operator[](Str key) const -> const Item&
{
    return this->get(key).expect("index not found");
}

auto Item::operator[](Str key) -> Item&
{
    return this->get_mut(key).expect("index not found");
}

}  // namespace ib::toml_edit
