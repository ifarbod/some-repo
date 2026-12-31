// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/table.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/encode.hpp"

namespace ib::toml_edit
{

Table::Table() = default;
Table::~Table() = default;
Table::Table(Table&& other) = default;
Table& Table::operator=(Table&& other) = default;

auto Table::Iter::len() const -> usize
{
    auto res = usize{0};
    for (auto iter = *this; iter.next();)
    {
        ++res;
    }
    return res;
}

auto Table::Iter::next() -> Option<Tuple<Str, const toml_edit::Item&>>
{
    while (auto entry = m_inn.next())
    {
        if (m_with_none || !entry->get<1>().is_none())
        {
            return Tuple<Str, const toml_edit::Item&>{entry->get<0>().get(), entry->get<1>()};
        }
    }
    return {};
}

auto Table::IterMut::next() -> Option<Tuple<KeyMut, toml_edit::Item&>>
{
    while (auto entry = m_items.get_index_mut(m_idx))
    {
        ++m_idx;
        if (m_with_none || !entry->get<1>().is_none())
        {
            return Tuple<KeyMut, toml_edit::Item&>{KeyMut{entry->get<0>()}, entry->get<1>()};
        }
    }
    return {};
}

auto Table::clone() const -> Table
{
    auto res = Table{};
    res.m_decor = m_decor.clone();
    res.m_implicit = m_implicit;
    res.m_dotted = m_dotted;
    res.m_position = m_position;
    res.m_span = m_span;
    res.m_items = m_items.clone();
    return res;
}

auto Table::into_inline_table() && -> InlineTable
{
    m_items.iter_mut().for_each([](auto& entry) { entry.template get<1>().make_value(); });
    auto res = InlineTable{};
    detail::Access::items(res) = mem::move(m_items);
    res.fmt();
    return res;
}

auto Table::get_values() const -> Vec<PathValue>
{
    auto res = Vec<PathValue>{};
    detail::for_each_value(
        *this, [&](const Vec<const Key*>& path, const Value& val) { res.push(PathValue{path.clone(), &val}); });
    return res;
}

void Table::fmt()
{
    detail::clear_decor(m_items);
}

void Table::sort_values()
{
    m_items.sort_keys();
    m_items.iter_mut().for_each(
        [&](auto& entry)
        {
            if (auto table = entry.template get<1>().as_table_mut(); table && table->is_dotted())
            {
                table->sort_values();
            }
        });
}

auto Table::key(Str key) const -> Option<const Key&>
{
    const auto entry = m_items.get_key_value(key);
    return entry ? Option<const Key&>{entry->get<0>()} : Option<const Key&>{};
}

auto Table::key_mut(Str key) -> Option<KeyMut>
{
    return detail::key_mut(m_items, key);
}

auto Table::iter() const -> Iter
{
    return Iter{m_items.iter(), false};
}

auto Table::iter_mut() -> IterMut
{
    return IterMut{m_items, false};
}

auto Table::len() const -> usize
{
    return this->iter().len();
}

auto Table::is_empty() const -> bool
{
    return this->iter().next().is_none();
}

void Table::clear()
{
    m_items.clear();
}

auto Table::entry(Str key) -> Entry
{
    return Entry{m_items.entry(Key{key})};
}

auto Table::entry_format(const Key& key) -> Entry
{
    return Entry{m_items.entry(key.clone())};
}

auto Table::get(Str key) const -> Option<const Item&>
{
    const auto item = m_items.get(key);
    return item && !item->is_none() ? item : Option<const Item&>{};
}

auto Table::get_mut(Str key) -> Option<Item&>
{
    auto item = m_items.get_mut(key);
    return item && !item->is_none() ? item : Option<Item&>{};
}

auto Table::get_key_value(Str key) const -> Option<Tuple<const Key&, const Item&>>
{
    return detail::get_key_value(m_items, key);
}

auto Table::get_key_value_mut(Str key) -> Option<Tuple<KeyMut, Item&>>
{
    return detail::get_key_value_mut(m_items, key);
}

auto Table::contains_key(Str key) const -> bool
{
    return this->get(key).is_some();
}

auto Table::contains_table(Str key) const -> bool
{
    const auto item = m_items.get(key);
    return item && item->is_table();
}

auto Table::contains_value(Str key) const -> bool
{
    const auto item = m_items.get(key);
    return item && item->is_value();
}

auto Table::contains_array_of_tables(Str key) const -> bool
{
    const auto item = m_items.get(key);
    return item && item->is_array_of_tables();
}

auto Table::insert(Str key, Item item) -> Option<Item>
{
    if (auto entry = detail::get_key_value_raw(m_items, key))
    {
        entry->get<0>().fmt();
        return mem::replace(entry->get<1>(), mem::move(item));
    }
    return m_items.insert(Key{key}, mem::move(item));
}

auto Table::insert_formatted(const Key& key, Item item) -> Option<Item>
{
    if (auto entry = detail::get_key_value_raw(m_items, key.get()))
    {
        entry->get<0>() = key.clone();
        return mem::replace(entry->get<1>(), mem::move(item));
    }
    return m_items.insert(key.clone(), mem::move(item));
}

void Table::insert_entry(Key key, Item item)
{
    IB_DISCARD(m_items.insert(mem::move(key), mem::move(item)));
}

auto Table::remove(Str key) -> Option<Item>
{
    return m_items.shift_remove(key);
}

auto Table::remove_entry(Str key) -> Option<Tuple<Key, Item>>
{
    return m_items.shift_remove_entry(key);
}

auto Table::operator[](Str key) const -> const Item&
{
    return this->get(key).expect("index not found");
}

auto Table::operator[](Str key) -> Item&
{
    if (auto item = m_items.get_mut(key))
    {
        return *item;
    }
    return this->entry(key).or_insert(Item{});
}

void Table::despan(const Arc<String>& input)
{
    m_span = Option<Range<usize>>{};
    m_decor.despan(input);
    detail::despan(m_items, input);
}

// MARK: TableLike

auto TableLikeRef::iter() const -> Table::Iter
{
    using detail::Access;
    return m_table ? static_cast<const Table&>(*m_table).iter()
                   : Table::Iter{Access::items(static_cast<const InlineTable&>(*m_inline)).iter(), true};
}

auto TableLikeRef::len() const -> usize
{
    return m_table ? m_table->len() : m_inline->len();
}

auto TableLikeRef::is_empty() const -> bool
{
    return m_table ? m_table->is_empty() : m_inline->is_empty();
}

auto TableLikeRef::get(Str key) const -> Option<const Item&>
{
    return m_table ? static_cast<const Table&>(*m_table).get(key)
                   : detail::Access::items(static_cast<const InlineTable&>(*m_inline)).get(key);
}

auto TableLikeRef::get_key_value(Str key) const -> Option<Tuple<const Key&, const Item&>>
{
    return m_table ? static_cast<const Table&>(*m_table).get_key_value(key)
                   : static_cast<const InlineTable&>(*m_inline).get_key_value(key);
}

auto TableLikeRef::contains_key(Str key) const -> bool
{
    return m_table ? m_table->contains_key(key) : m_inline->contains_key(key);
}

auto TableLikeRef::get_values() const -> Vec<PathValue>
{
    return m_table ? m_table->get_values() : m_inline->get_values();
}

auto TableLikeRef::is_dotted() const -> bool
{
    return m_table ? m_table->is_dotted() : m_inline->is_dotted();
}

auto TableLikeRef::key(Str key) const -> Option<const Key&>
{
    return m_table ? m_table->key(key) : m_inline->key(key);
}

auto TableLikeMut::iter_mut() const -> Table::IterMut
{
    return m_table ? m_table->iter_mut() : Table::IterMut{detail::Access::items(*m_inline), true};
}

void TableLikeMut::clear() const
{
    m_table ? m_table->clear() : m_inline->clear();
}

auto TableLikeMut::entry(Str key) const -> Entry
{
    return m_table ? m_table->entry(key) : Entry{detail::Access::items(*m_inline).entry(Key{key})};
}

auto TableLikeMut::entry_format(const Key& key) const -> Entry
{
    // an inline table drops the format, like upstream
    return m_table ? m_table->entry_format(key) : this->entry(key.get());
}

auto TableLikeMut::get_mut(Str key) const -> Option<Item&>
{
    return m_table ? m_table->get_mut(key) : detail::Access::items(*m_inline).get_mut(key);
}

auto TableLikeMut::get_key_value_mut(Str key) const -> Option<Tuple<KeyMut, Item&>>
{
    return m_table ? m_table->get_key_value_mut(key) : m_inline->get_key_value_mut(key);
}

auto TableLikeMut::insert(Str key, Item item) const -> Option<Item>
{
    if (m_table)
    {
        return m_table->insert(key, mem::move(item));
    }
    auto old = m_inline->insert(key, mem::move(item).into_value().unwrap());
    if (!old)
    {
        return {};
    }
    return Item{mem::move(*old)};
}

auto TableLikeMut::remove(Str key) const -> Option<Item>
{
    if (m_table)
    {
        return m_table->remove(key);
    }
    auto old = m_inline->remove(key);
    if (!old)
    {
        return {};
    }
    return Item{mem::move(*old)};
}

void TableLikeMut::fmt() const
{
    m_table ? m_table->fmt() : m_inline->fmt();
}

void TableLikeMut::sort_values() const
{
    m_table ? m_table->sort_values() : m_inline->sort_values();
}

void TableLikeMut::set_dotted(bool yes) const
{
    m_table ? m_table->set_dotted(yes) : m_inline->set_dotted(yes);
}

auto TableLikeMut::key_mut(Str key) const -> Option<KeyMut>
{
    return m_table ? m_table->key_mut(key) : m_inline->key_mut(key);
}

}  // namespace ib::toml_edit
