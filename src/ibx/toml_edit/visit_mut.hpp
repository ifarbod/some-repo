// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/visit_mut.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/serde.hpp"
#include "toml_edit/document.hpp"

/// walks a document, and changes it.
///
/// a visitor is like the one of `visit`: its functions have a `_mut` at the end of their names, and take a node that
/// can be changed. the key of `visit_table_like_kv_mut` is a `KeyMut`, and tables of both kinds are a `TableLikeMut`
namespace ib::toml_edit::visit_mut
{

void visit_document_mut(auto& v, DocumentMut& node);
void visit_item_mut(auto& v, Item& node);
void visit_table_mut(auto& v, Table& node);
void visit_inline_table_mut(auto& v, InlineTable& node);
void visit_table_like_mut(auto& v, TableLikeMut node);
void visit_table_like_kv_mut(auto& v, KeyMut key, Item& node);
void visit_array_mut(auto& v, Array& node);
void visit_array_of_tables_mut(auto& v, ArrayOfTables& node);
void visit_value_mut(auto& v, Value& node);

namespace detail
{

// calls the function of the visitor, or the default one

#define IB_TOML_VISIT_MUT(NAME, T)                \
    void NAME(auto& v, T& node)                   \
    {                                             \
        if constexpr (requires { v.NAME(node); }) \
        {                                         \
            v.NAME(node);                         \
        }                                         \
        else                                      \
        {                                         \
            visit_mut::NAME(v, node);             \
        }                                         \
    }

IB_TOML_VISIT_MUT(visit_item_mut, Item)
IB_TOML_VISIT_MUT(visit_table_mut, Table)
IB_TOML_VISIT_MUT(visit_inline_table_mut, InlineTable)
IB_TOML_VISIT_MUT(visit_array_mut, Array)
IB_TOML_VISIT_MUT(visit_array_of_tables_mut, ArrayOfTables)
IB_TOML_VISIT_MUT(visit_value_mut, Value)

#undef IB_TOML_VISIT_MUT

void visit_table_like_mut(auto& v, TableLikeMut node)
{
    if constexpr (requires { v.visit_table_like_mut(node); })
    {
        v.visit_table_like_mut(node);
    }
    else
    {
        visit_mut::visit_table_like_mut(v, node);
    }
}

void visit_scalar(auto& v, auto& node)
{
    using T = typename serde::detail::RemoveCvref<decltype(node.value())>::Out;
    if constexpr (trait::same_<T, bool>)
    {
        if constexpr (requires { v.visit_boolean_mut(node); })
        {
            v.visit_boolean_mut(node);
        }
    }
    else if constexpr (trait::same_<T, i64>)
    {
        if constexpr (requires { v.visit_integer_mut(node); })
        {
            v.visit_integer_mut(node);
        }
    }
    else if constexpr (trait::same_<T, f64>)
    {
        if constexpr (requires { v.visit_float_mut(node); })
        {
            v.visit_float_mut(node);
        }
    }
    else if constexpr (trait::same_<T, String>)
    {
        if constexpr (requires { v.visit_string_mut(node); })
        {
            v.visit_string_mut(node);
        }
    }
    else
    {
        if constexpr (requires { v.visit_datetime_mut(node); })
        {
            v.visit_datetime_mut(node);
        }
    }
}

}  // namespace detail

/// starts a walk, but does not call the `visit_document_mut` of the visitor
void visit_document_mut(auto& v, DocumentMut& node)
{
    detail::visit_table_mut(v, node.as_table_mut());
}

void visit_item_mut(auto& v, Item& node)
{
    if (auto val = node.as_value_mut())
    {
        detail::visit_value_mut(v, *val);
    }
    else if (auto table = node.as_table_mut())
    {
        detail::visit_table_mut(v, *table);
    }
    else if (auto tables = node.as_array_of_tables_mut())
    {
        detail::visit_array_of_tables_mut(v, *tables);
    }
}

void visit_table_mut(auto& v, Table& node)
{
    detail::visit_table_like_mut(v, TableLikeMut{node});
}

void visit_inline_table_mut(auto& v, InlineTable& node)
{
    detail::visit_table_like_mut(v, TableLikeMut{node});
}

void visit_table_like_mut(auto& v, TableLikeMut node)
{
    for (auto iter = node.iter_mut(); auto entry = iter.next();)
    {
        if constexpr (requires { v.visit_table_like_kv_mut(entry->get<0>(), entry->get<1>()); })
        {
            v.visit_table_like_kv_mut(entry->get<0>(), entry->get<1>());
        }
        else
        {
            visit_mut::visit_table_like_kv_mut(v, entry->get<0>(), entry->get<1>());
        }
    }
}

void visit_table_like_kv_mut(auto& v, KeyMut, Item& node)
{
    detail::visit_item_mut(v, node);
}

void visit_array_mut(auto& v, Array& node)
{
    for (auto iter = node.iter_mut(); auto val = iter.next();)
    {
        detail::visit_value_mut(v, *val);
    }
}

void visit_array_of_tables_mut(auto& v, ArrayOfTables& node)
{
    for (auto iter = node.iter_mut(); auto table = iter.next();)
    {
        detail::visit_table_mut(v, *table);
    }
}

void visit_value_mut(auto& v, Value& node)
{
    if (auto array = node.as_array_mut())
    {
        detail::visit_array_mut(v, *array);
    }
    else if (auto table = node.as_inline_table_mut())
    {
        detail::visit_inline_table_mut(v, *table);
    }
    else
    {
        node.visit_mut(
            [&](auto& val)
            {
                if constexpr (requires { val.value(); })
                {
                    detail::visit_scalar(v, val);
                }
            });
    }
}

}  // namespace ib::toml_edit::visit_mut
