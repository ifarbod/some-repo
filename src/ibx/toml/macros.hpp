// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/macros.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml/value.hpp"

/// creates tables and arrays from what is in them, this is what the macro `toml!` of the Rust crate is for:
///
///   const auto manifest = toml::table(
///       "package", toml::table("name", "toml", "authors", toml::array("a", "b")),
///       "dependencies", toml::table("serde", "1.0"));
///
/// `Table::from_str` takes the same as TOML, `insert_toml` and `push_toml` add to a table by path
namespace ib::toml
{

namespace detail
{

void insert_all(Table&) = delete;

template <typename K, typename V, typename... T>
void insert_all(Table& table, K&& key, V&& val, T&&... rest)
{
    table.insert(String::from(Str{key}), Value{static_cast<V&&>(val)});
    if constexpr (sizeof...(T) != 0)
    {
        detail::insert_all(table, static_cast<T&&>(rest)...);
    }
}

}  // namespace detail

/// a table of keys and values, one after another
template <typename... T>
auto table(T&&... entries) -> Table
{
    static_assert(sizeof...(T) % 2 == 0, "toml::table: a key has no value");
    auto res = Table{};
    if constexpr (sizeof...(T) != 0)
    {
        detail::insert_all(res, static_cast<T&&>(entries)...);
    }
    return res;
}

/// an array of anything that is a value
template <typename... T>
auto array(T&&... items) -> Array
{
    auto res = Array{};
    (res.push(Value{static_cast<T&&>(items)}), ...);
    return res;
}

/// inserts a value at a path like `a.b.c`, whose keys are in a slice. the tables on the way are created, and the last
/// element is used if there is an array of tables
void insert_toml(Value& root, Slice<const Str> path, Value value);

/// appends an empty table to the array of tables at a path
void push_toml(Value& root, Slice<const Str> path);

}  // namespace ib::toml
