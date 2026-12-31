// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/parser/detable.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml/de/error.hpp"
#include "toml/de/parser/dearray.hpp"
#include "toml_parser/decoder.hpp"

namespace ib::toml::de
{

/// a string that is a part of the input, unless it has escapes
using DeString = toml_parser::CowStr;

/// the entries of a table, with where they are. see `DeValue::parse` for the functions that create one
using DeTable = Map<Spanned<DeString>, Spanned<DeValue>>;

/// what is left of a document with errors
struct RecoveredTable;

/// parses a document. the values refer to the input
auto parse_table(Str input, const ParseOptions& opts = {}) -> Result<Spanned<DeTable>, Error>;

/// parses as much as possible, and returns every error
auto parse_table_recoverable(Str input, const ParseOptions& opts = {}) -> RecoveredTable;

/// copies what is a part of the input
void make_owned(DeTable& table);

}  // namespace ib::toml::de
