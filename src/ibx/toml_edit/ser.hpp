// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/ser/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/ser/pretty.hpp"
#include "toml_edit/ser/value.hpp"

/// serializes structures into documents, see docs/TOML.md
namespace ib::toml_edit::ser
{

/// a document that can be edited or formatted
auto to_document(const auto& val) -> Result<DocumentMut, Error>
{
    auto res = ser::to_value(val);
    _TRY(res);
    auto table = Item{res.unwrap_unchecked()}.into_table();
    if (table.is_err())
    {
        return Error::unsupported_type("");
    }
    return DocumentMut{table.unwrap_unchecked()};
}

/// the values of the root table are written inline
auto to_string(const auto& val) -> Result<String, Error>
{
    auto res = ser::to_document(val);
    _TRY(res);
    return res.unwrap_unchecked().to_string();
}

auto to_vec(const auto& val) -> Result<Vec<u8>, Error>
{
    auto res = ser::to_string(val);
    _TRY(res);
    return mem::move(res.unwrap_unchecked().as_mut_vec());
}

/// like `to_string`, but tables have headers, and the elements of arrays have their own lines
auto to_string_pretty(const auto& val) -> Result<String, Error>
{
    auto res = ser::to_document(val);
    _TRY(res);
    auto doc = res.unwrap_unchecked();
    auto pretty = Pretty{};
    visit_mut::visit_document_mut(pretty, doc);
    return doc.to_string();
}

}  // namespace ib::toml_edit::ser
