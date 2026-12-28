// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/array_of_tables.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/item.hpp"

namespace ib::toml_edit
{

ArrayOfTables::ArrayOfTables() = default;
ArrayOfTables::~ArrayOfTables() = default;
ArrayOfTables::ArrayOfTables(ArrayOfTables&& other) = default;
ArrayOfTables& ArrayOfTables::operator=(ArrayOfTables&& other) = default;

auto ArrayOfTables::Iter::len() const -> usize
{
    return usize(m_end - m_ptr);
}

auto ArrayOfTables::Iter::next() -> Option<const Table&>
{
    // an item can be changed to something else through `toml_edit::Item::operator[]`
    while (m_ptr != m_end)
    {
        if (const auto table = (m_ptr++)->as_table())
        {
            return table;
        }
    }
    return {};
}

auto ArrayOfTables::IterMut::len() const -> usize
{
    return usize(m_end - m_ptr);
}

auto ArrayOfTables::IterMut::next() -> Option<Table&>
{
    while (m_ptr != m_end)
    {
        if (auto table = (m_ptr++)->as_table_mut())
        {
            return table;
        }
    }
    return {};
}

auto ArrayOfTables::from_iter(Vec<Table> tables) -> ArrayOfTables
{
    auto res = ArrayOfTables{};
    for (auto& table : tables)
    {
        res.push(mem::move(table));
    }
    return res;
}

auto ArrayOfTables::clone() const -> ArrayOfTables
{
    auto res = ArrayOfTables{};
    res.m_span = m_span;
    res.m_values.reserve(m_values.len());
    for (const auto& item : m_values)
    {
        res.m_values.push(item.clone());
    }
    return res;
}

auto ArrayOfTables::into_array() && -> Array
{
    for (auto& item : m_values)
    {
        item.make_value();
    }
    auto res = Array{};
    detail::Access::values(res) = mem::move(m_values);
    res.fmt();
    return res;
}

auto ArrayOfTables::iter() const -> Iter
{
    return Iter{m_values.as_ptr(), m_values.as_ptr() + m_values.len()};
}

auto ArrayOfTables::iter_mut() -> IterMut
{
    return IterMut{m_values.as_mut_ptr(), m_values.as_mut_ptr() + m_values.len()};
}

auto ArrayOfTables::len() const -> usize
{
    return m_values.len();
}

auto ArrayOfTables::is_empty() const -> bool
{
    return m_values.is_empty();
}

void ArrayOfTables::clear()
{
    m_values.clear();
}

auto ArrayOfTables::get(usize idx) const -> Option<const Table&>
{
    return idx < m_values.len() ? m_values[idx].as_table() : Option<const Table&>{};
}

auto ArrayOfTables::get_mut(usize idx) -> Option<Table&>
{
    return idx < m_values.len() ? m_values[idx].as_table_mut() : Option<Table&>{};
}

void ArrayOfTables::push(Table table)
{
    m_values.push(Item{mem::move(table)});
}

void ArrayOfTables::insert(usize idx, Table table)
{
    m_values.insert(idx, Item{mem::move(table)});
}

auto ArrayOfTables::replace(usize idx, Table table) -> Table
{
    return mem::replace(m_values[idx].as_table_mut().unwrap(), mem::move(table));
}

auto ArrayOfTables::remove(usize idx) -> Table
{
    return m_values.remove(idx).into_table().unwrap();
}

void ArrayOfTables::despan(const Arc<String>& input)
{
    m_span = Option<Range<usize>>{};
    for (auto& item : m_values)
    {
        item.despan(input);
    }
}

}  // namespace ib::toml_edit
