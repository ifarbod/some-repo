// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/inline_table.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/encode.hpp"

namespace ib::toml_edit
{

InlineTable::InlineTable() = default;
InlineTable::~InlineTable() = default;
InlineTable::InlineTable(InlineTable&& other) = default;
InlineTable& InlineTable::operator=(InlineTable&& other) = default;

auto InlineTable::Iter::len() const -> usize
{
    auto res = usize{0};
    for (auto iter = *this; iter.next();)
    {
        ++res;
    }
    return res;
}

auto InlineTable::Iter::next() -> Option<Tuple<Str, const Value&>>
{
    while (auto entry = m_inn.next())
    {
        if (const auto val = entry->get<1>().as_value())
        {
            return Tuple<Str, const Value&>{entry->get<0>().get(), *val};
        }
    }
    return {};
}

auto InlineTable::IterMut::next() -> Option<Tuple<KeyMut, Value&>>
{
    while (auto entry = m_items.get_index_mut(m_idx))
    {
        ++m_idx;
        if (auto val = entry->get<1>().as_value_mut())
        {
            return Tuple<KeyMut, Value&>{KeyMut{entry->get<0>()}, *val};
        }
    }
    return {};
}

auto InlineTable::clone() const -> InlineTable
{
    auto res = InlineTable{};
    res.m_trailing = m_trailing.clone();
    res.m_trailing_comma = m_trailing_comma;
    res.m_implicit = m_implicit;
    res.m_dotted = m_dotted;
    res.m_decor = m_decor.clone();
    res.m_span = m_span;
    res.m_items = m_items.clone();
    return res;
}

auto InlineTable::into_table() && -> Table
{
    auto res = Table{};
    detail::Access::items(res) = mem::move(m_items);
    res.fmt();
    return res;
}

auto InlineTable::get_values() const -> Vec<PathValue>
{
    auto res = Vec<PathValue>{};
    detail::for_each_value(
        *this, [&](const Vec<const Key*>& path, const Value& val) { res.push(PathValue{path.clone(), &val}); });
    return res;
}

void InlineTable::fmt()
{
    detail::clear_decor(m_items);
}

void InlineTable::sort_values()
{
    m_items.sort_keys();
    m_items.iter_mut().for_each(
        [&](auto& entry)
        {
            if (auto table = entry.template get<1>().as_inline_table_mut(); table && table->is_dotted())
            {
                table->sort_values();
            }
        });
}

auto InlineTable::key(Str key) const -> Option<const Key&>
{
    const auto entry = m_items.get_key_value(key);
    return entry ? Option<const Key&>{entry->get<0>()} : Option<const Key&>{};
}

auto InlineTable::key_mut(Str key) -> Option<KeyMut>
{
    return detail::key_mut(m_items, key);
}

auto InlineTable::iter() const -> Iter
{
    return Iter{m_items.iter()};
}

auto InlineTable::iter_mut() -> IterMut
{
    return IterMut{m_items};
}

auto InlineTable::len() const -> usize
{
    return this->iter().len();
}

auto InlineTable::is_empty() const -> bool
{
    return this->iter().next().is_none();
}

void InlineTable::clear()
{
    m_items.clear();
}

namespace
{

auto inline_entry(KeyValuePairs& items, Key key) -> InlineEntry
{
    auto entry = items.entry(mem::move(key));
    if (auto item = entry.get_mut(); item && !item->is_value())
    {
        // the entry gives access to a value
        item->make_value();
        if (item->is_none())
        {
            *item = Item{InlineTable{}};
        }
    }
    return InlineEntry{mem::move(entry)};
}

}  // namespace

auto InlineTable::entry(Str key) -> InlineEntry
{
    return inline_entry(m_items, Key{key});
}

auto InlineTable::entry_format(const Key& key) -> InlineEntry
{
    return inline_entry(m_items, key.clone());
}

auto InlineTable::get(Str key) const -> Option<const Value&>
{
    const auto item = m_items.get(key);
    return item ? item->as_value() : Option<const Value&>{};
}

auto InlineTable::get_mut(Str key) -> Option<Value&>
{
    auto item = m_items.get_mut(key);
    return item ? item->as_value_mut() : Option<Value&>{};
}

auto InlineTable::get_key_value(Str key) const -> Option<Tuple<const Key&, const Item&>>
{
    return detail::get_key_value(m_items, key);
}

auto InlineTable::get_key_value_mut(Str key) -> Option<Tuple<KeyMut, Item&>>
{
    return detail::get_key_value_mut(m_items, key);
}

auto InlineTable::contains_key(Str key) const -> bool
{
    return this->get(key).is_some();
}

auto InlineTable::get_or_insert(Str key, Value val) -> Value&
{
    auto entry = m_items.entry(Key{key});
    auto item = entry.or_insert(Item{mem::move(val)}).as_value_mut();
    ib::assert_(item.is_some(), "InlineTable::get_or_insert: the item is not a value");
    return *item;
}

auto InlineTable::insert(Str key, Value val) -> Option<Value>
{
    if (auto entry = detail::get_key_value_raw(m_items, key))
    {
        entry->get<0>().fmt();
        auto old = mem::replace(entry->get<1>(), Item{mem::move(val)});
        if (old.is_none())
        {
            return {};
        }
        return mem::move(old).into_value().unwrap();
    }
    m_items.insert(Key{key}, Item{mem::move(val)});
    return {};
}

void InlineTable::insert_entry(Key key, Value val)
{
    IB_DISCARD(m_items.insert(mem::move(key), Item{mem::move(val)}));
}

auto InlineTable::remove(Str key) -> Option<Value>
{
    auto entry = this->remove_entry(key);
    if (!entry)
    {
        return {};
    }
    return mem::move(entry->get<1>());
}

auto InlineTable::remove_entry(Str key) -> Option<Tuple<Key, Value>>
{
    auto entry = m_items.shift_remove_entry(key);
    if (!entry || entry->get<1>().is_none())
    {
        return {};
    }
    return Tuple<Key, Value>{mem::move(entry->get<0>()), mem::move(entry->get<1>()).into_value().unwrap()};
}

auto InlineTable::operator[](Str key) const -> const Value&
{
    return this->get(key).expect("index not found");
}

auto InlineTable::operator[](Str key) -> Value&
{
    return this->get_mut(key).expect("index not found");
}

void InlineTable::despan(const Arc<String>& input)
{
    m_span = Option<Range<usize>>{};
    m_decor.despan(input);
    m_trailing.despan(input);
    detail::despan(m_items, input);
}

// MARK: InlineEntry

auto InlineEntry::get() const -> Option<const Value&>
{
    const auto item = m_inn.get();
    return item ? item->as_value() : Option<const Value&>{};
}

auto InlineEntry::get_mut() -> Option<Value&>
{
    auto item = m_inn.get_mut();
    return item ? item->as_value_mut() : Option<Value&>{};
}

auto InlineEntry::insert(Value val) -> Option<Value>
{
    auto old = m_inn.insert(Item{mem::move(val)});
    if (!old)
    {
        return {};
    }
    return mem::move(*old->as_value_mut());
}

auto InlineEntry::remove() -> Value
{
    auto item = m_inn.remove();
    return mem::move(*item.as_value_mut());
}

}  // namespace ib::toml_edit
