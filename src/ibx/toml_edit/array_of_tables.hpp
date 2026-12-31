// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/array_of_tables.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/table.hpp"

namespace ib::toml_edit
{

/// the tables that have a header like `[[a]]`
class ArrayOfTables
{
    friend struct detail::Access;

    Option<Range<usize>> m_span;
    // they are all tables
    Vec<Item> m_values;

public:
    struct Iter : iter::Iterator<const Table&>
    {
        const toml_edit::Item* m_ptr;
        const toml_edit::Item* m_end;

        Iter(const toml_edit::Item* ptr, const toml_edit::Item* end) : m_ptr{ptr}, m_end{end} {}

        auto len() const -> usize;
        auto next() -> Option<const Table&>;
    };

    struct IterMut : iter::Iterator<Table&>
    {
        toml_edit::Item* m_ptr;
        toml_edit::Item* m_end;

        IterMut(toml_edit::Item* ptr, toml_edit::Item* end) : m_ptr{ptr}, m_end{end} {}

        auto len() const -> usize;
        auto next() -> Option<Table&>;
    };

public:
    ArrayOfTables();
    ~ArrayOfTables();
    ArrayOfTables(ArrayOfTables&& other);
    ArrayOfTables& operator=(ArrayOfTables&& other);

    /// takes the tables out of a vector
    static auto from_iter(Vec<Table> tables) -> ArrayOfTables;

    auto clone() const -> ArrayOfTables;

    auto into_array() && -> Array;

    /// from the first header to the last one in a read-only `Document`
    auto span() const -> Option<Range<usize>> { return m_span; }

public:
    auto iter() const -> Iter;
    auto iter_mut() -> IterMut;

    auto len() const -> usize;
    auto is_empty() const -> bool;
    void clear();

    auto get(usize idx) const -> Option<const Table&>;
    auto get_mut(usize idx) -> Option<Table&>;

    void push(Table table);
    void insert(usize idx, Table table);
    auto replace(usize idx, Table table) -> Table;
    auto remove(usize idx) -> Table;

    /// keeps the tables for which `f(const Table&)` is true
    void retain(auto&& f);

    // trait: fmt::Display, like an array: there is no header
    void fmt(auto& f) const
    {
        const auto array = this->clone().into_array();
        array.fmt(f);
    }

public:
    void despan(const Arc<String>& input);
};

}  // namespace ib::toml_edit
