// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/ser/pretty.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/visit_mut.hpp"

namespace ib::toml_edit::ser
{

/// writes tables with a header, and every element of an array on its own line
class Pretty
{
    bool m_in_value = false;

public:
    void visit_item_mut(Item& node);
    void visit_table_mut(Table& node);
    void visit_value_mut(Value& node);
    void visit_array_mut(Array& node);
};

}  // namespace ib::toml_edit::ser
