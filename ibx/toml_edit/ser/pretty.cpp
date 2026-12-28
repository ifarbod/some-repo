// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/ser/pretty.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/ser/pretty.hpp"

namespace ib::toml_edit::ser
{

void Pretty::visit_item_mut(Item& node)
{
    if (!m_in_value)
    {
        node.make_item();
    }
    visit_mut::visit_item_mut(*this, node);
}

void Pretty::visit_table_mut(Table& node)
{
    node.decor_mut().clear();

    // an empty table may have a meaning, so it is always written
    if (!node.is_empty())
    {
        node.set_implicit(true);
    }
    visit_mut::visit_table_mut(*this, node);
}

void Pretty::visit_value_mut(Value& node)
{
    node.decor_mut().clear();

    const auto old_in_value = mem::replace(m_in_value, true);
    visit_mut::visit_value_mut(*this, node);
    m_in_value = old_in_value;
}

void Pretty::visit_array_mut(Array& node)
{
    visit_mut::visit_array_mut(*this, node);

    if (node.len() <= 1)
    {
        node.set_trailing("");
        node.set_trailing_comma(false);
        return;
    }
    node.iter_mut().for_each([](Value& item) { item.decor_mut().set_prefix("\n    "); });
    node.set_trailing("\n");
    node.set_trailing_comma(true);
}

}  // namespace ib::toml_edit::ser
