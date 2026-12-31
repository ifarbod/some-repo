// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/visit.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/serde.hpp"
#include "toml_edit/document.hpp"

/// walks a document.
///
/// a visitor is a class with some of the functions `visit_document`, `visit_item`, `visit_table`,
/// `visit_inline_table`, `visit_table_like`, `visit_table_like_kv`, `visit_array`, `visit_array_of_tables`,
/// `visit_value`, `visit_boolean`, `visit_datetime`, `visit_float`, `visit_integer` and `visit_string`, that take the
/// node. `visit_table_like_kv` takes the key in front of it, as a `Str`.
///
/// the functions that are here have the same names, and do what happens without one: they visit what is in the node. a
/// function of a visitor calls the one of its name to go on:
///
/// ```cpp
/// struct Counter
/// {
///     usize strings = 0;
///
///     void visit_string(const Formatted<String>&) { ++strings; }
///
///     void visit_table(const Table& table)
///     {
///         if (!table.contains_key("skip"))
///         {
///             visit::visit_table(*this, table);
///         }
///     }
/// };
///
/// auto counter = Counter{};
/// visit::visit_document(counter, doc);
/// ```
namespace ib::toml_edit::visit
{

void visit_document(auto& v, const DocumentMut& node);
void visit_item(auto& v, const Item& node);
void visit_table(auto& v, const Table& node);
void visit_inline_table(auto& v, const InlineTable& node);
void visit_table_like(auto& v, TableLikeRef node);
void visit_table_like_kv(auto& v, Str key, const Item& node);
void visit_array(auto& v, const Array& node);
void visit_array_of_tables(auto& v, const ArrayOfTables& node);
void visit_value(auto& v, const Value& node);

namespace detail
{

// calls the function of the visitor, or the default one

#define IB_TOML_VISIT(NAME, T)                    \
    void NAME(auto& v, const T& node)             \
    {                                             \
        if constexpr (requires { v.NAME(node); }) \
        {                                         \
            v.NAME(node);                         \
        }                                         \
        else                                      \
        {                                         \
            visit::NAME(v, node);                 \
        }                                         \
    }

IB_TOML_VISIT(visit_item, Item)
IB_TOML_VISIT(visit_table, Table)
IB_TOML_VISIT(visit_inline_table, InlineTable)
IB_TOML_VISIT(visit_table_like, TableLikeRef)
IB_TOML_VISIT(visit_array, Array)
IB_TOML_VISIT(visit_array_of_tables, ArrayOfTables)
IB_TOML_VISIT(visit_value, Value)

#undef IB_TOML_VISIT

void visit_scalar(auto& v, const auto& node)
{
    using T = typename serde::detail::RemoveCvref<decltype(node.value())>::Out;
    if constexpr (trait::same_<T, bool>)
    {
        if constexpr (requires { v.visit_boolean(node); })
        {
            v.visit_boolean(node);
        }
    }
    else if constexpr (trait::same_<T, i64>)
    {
        if constexpr (requires { v.visit_integer(node); })
        {
            v.visit_integer(node);
        }
    }
    else if constexpr (trait::same_<T, f64>)
    {
        if constexpr (requires { v.visit_float(node); })
        {
            v.visit_float(node);
        }
    }
    else if constexpr (trait::same_<T, String>)
    {
        if constexpr (requires { v.visit_string(node); })
        {
            v.visit_string(node);
        }
    }
    else
    {
        if constexpr (requires { v.visit_datetime(node); })
        {
            v.visit_datetime(node);
        }
    }
}

}  // namespace detail

/// starts a walk, but does not call the `visit_document` of the visitor
void visit_document(auto& v, const DocumentMut& node)
{
    detail::visit_table(v, node.as_table());
}

void visit_item(auto& v, const Item& node)
{
    if (const auto val = node.as_value())
    {
        detail::visit_value(v, *val);
    }
    else if (const auto table = node.as_table())
    {
        detail::visit_table(v, *table);
    }
    else if (const auto tables = node.as_array_of_tables())
    {
        detail::visit_array_of_tables(v, *tables);
    }
}

void visit_table(auto& v, const Table& node)
{
    detail::visit_table_like(v, TableLikeRef{node});
}

void visit_inline_table(auto& v, const InlineTable& node)
{
    detail::visit_table_like(v, TableLikeRef{node});
}

void visit_table_like(auto& v, TableLikeRef node)
{
    for (auto iter = node.iter(); const auto entry = iter.next();)
    {
        if constexpr (requires { v.visit_table_like_kv(entry->get<0>(), entry->get<1>()); })
        {
            v.visit_table_like_kv(entry->get<0>(), entry->get<1>());
        }
        else
        {
            visit::visit_table_like_kv(v, entry->get<0>(), entry->get<1>());
        }
    }
}

void visit_table_like_kv(auto& v, Str, const Item& node)
{
    detail::visit_item(v, node);
}

void visit_array(auto& v, const Array& node)
{
    for (auto iter = node.iter(); const auto val = iter.next();)
    {
        detail::visit_value(v, *val);
    }
}

void visit_array_of_tables(auto& v, const ArrayOfTables& node)
{
    for (auto iter = node.iter(); const auto table = iter.next();)
    {
        detail::visit_table(v, *table);
    }
}

void visit_value(auto& v, const Value& node)
{
    if (const auto array = node.as_array())
    {
        detail::visit_array(v, *array);
    }
    else if (const auto table = node.as_inline_table())
    {
        detail::visit_inline_table(v, *table);
    }
    else
    {
        node.visit(
            [&](const auto& val)
            {
                if constexpr (requires { val.value(); })
                {
                    detail::visit_scalar(v, val);
                }
            });
    }
}

}  // namespace ib::toml_edit::visit
