// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/error.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_parser/diagnostic.hpp"

namespace ib::toml::de
{

/// a document that cannot be parsed, or has other values than expected
using Error = toml_parser::Diagnostic;

using toml_parser::ParseOptions;

}  // namespace ib::toml::de
