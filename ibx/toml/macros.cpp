// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/macros.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/macros.hpp"

namespace ib::toml
{

static auto traverse(Value& root, Slice<const Str> path) -> Value&
{
    auto cur = &root;
    for (const auto& key : path)
    {
        // the last element of an array of tables
        if (auto array = cur->as_array_mut())
        {
            ib::assert_(!array->is_empty(), "insert_toml: the array is empty");
            cur = &(*array)[array->len() - 1];
        }
        if (!cur->is_table())
        {
            *cur = Table{};
        }
        cur = &cur->as_table_mut()->entry(String::from(key)).or_insert(Value{Table{}});
    }
    return *cur;
}

void insert_toml(Value& root, Slice<const Str> path, Value value)
{
    traverse(root, path) = mem::move(value);
}

void push_toml(Value& root, Slice<const Str> path)
{
    auto& target = traverse(root, path);
    if (!target.is_array())
    {
        target = Array{};
    }
    target.as_array_mut()->push(Table{});
}

}  // namespace ib::toml
