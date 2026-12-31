// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/array.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/item.hpp"

namespace ib::toml_edit
{

Array::Array() = default;
Array::~Array() = default;
Array::Array(Array&& other) = default;
Array& Array::operator=(Array&& other) = default;

auto Array::Iter::len() const -> usize
{
    return usize(m_end - m_ptr);
}

auto Array::Iter::next() -> Option<const Value&>
{
    return m_ptr == m_end ? Option<const Value&>{} : (m_ptr++)->as_value();
}

auto Array::IterMut::len() const -> usize
{
    return usize(m_end - m_ptr);
}

auto Array::IterMut::next() -> Option<Value&>
{
    return m_ptr == m_end ? Option<Value&>{} : (m_ptr++)->as_value_mut();
}

auto Array::clone() const -> Array
{
    auto res = Array{};
    res.m_trailing = m_trailing.clone();
    res.m_trailing_comma = m_trailing_comma;
    res.m_decor = m_decor.clone();
    res.m_span = m_span;
    res.m_values.reserve(m_values.len());
    for (const auto& item : m_values)
    {
        res.m_values.push(item.clone());
    }
    return res;
}

void Array::fmt()
{
    auto is_first = true;
    for (auto& item : m_values)
    {
        item.as_value_mut()->decor_mut() = Decor{is_first ? "" : " ", ""};
        is_first = false;
    }
    // everything is on the same line now
    m_trailing_comma = false;
    m_trailing = RawString{};
}

auto Array::iter() const -> Iter
{
    return Iter{m_values.as_ptr(), m_values.as_ptr() + m_values.len()};
}

auto Array::iter_mut() -> IterMut
{
    return IterMut{m_values.as_mut_ptr(), m_values.as_mut_ptr() + m_values.len()};
}

auto Array::len() const -> usize
{
    return m_values.len();
}

auto Array::is_empty() const -> bool
{
    return m_values.is_empty();
}

void Array::clear()
{
    m_values.clear();
}

auto Array::get(usize idx) const -> Option<const Value&>
{
    return idx < m_values.len() ? m_values[idx].as_value() : Option<const Value&>{};
}

auto Array::get_mut(usize idx) -> Option<Value&>
{
    return idx < m_values.len() ? m_values[idx].as_value_mut() : Option<Value&>{};
}

void Array::push(Value val)
{
    m_values.push(Item{mem::move(val)});
}

void Array::insert(usize idx, Value val)
{
    m_values.insert(idx, Item{mem::move(val)});
}

auto Array::replace(usize idx, Value val) -> Value
{
    ib::assert_(idx < m_values.len(), "Array::replace: index {} out of bounds (len = {})", idx, m_values.len());
    val.decor_mut() = m_values[idx].as_value()->decor().clone();
    return this->replace_formatted(idx, mem::move(val));
}

auto Array::replace_formatted(usize idx, Value val) -> Value
{
    return mem::replace(*m_values[idx].as_value_mut(), mem::move(val));
}

auto Array::remove(usize idx) -> Value
{
    auto item = m_values.remove(idx);
    return mem::move(*item.as_value_mut());
}

void Array::despan(const Arc<String>& input)
{
    m_span = Option<Range<usize>>{};
    m_decor.despan(input);
    m_trailing.despan(input);
    for (auto& item : m_values)
    {
        item.despan(input);
    }
}

}  // namespace ib::toml_edit
