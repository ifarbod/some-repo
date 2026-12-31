// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/lib.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "serde_spanned.hpp"
#include "toml/de.hpp"
#include "toml/macros.hpp"
#include "toml/map.hpp"
#include "toml/ser.hpp"
#include "toml/table.hpp"
#include "toml/value.hpp"

/// reads and writes TOML: `from_str` and `to_string` for structures, `Table` and `Value` for any document.
/// see docs/TOML.md, and `toml_edit` for keeping the formatting of a document
namespace ib::toml
{

using de::Deserializer;
using de::from_slice;
using de::from_str;
using ser::Serializer;
using ser::to_string;
using ser::to_string_pretty;
using ser::to_vec;
using ser::to_writer;
using serde_spanned::Spanned;

}  // namespace ib::toml
