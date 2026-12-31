// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/error.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_parser/diagnostic.hpp"

namespace ib::toml_edit
{

using toml_parser::ParseOptions;

/// an error of the parser or of a deserializer
using TomlError = toml_parser::Diagnostic;
using TomlSink = toml_parser::DiagnosticSink;

}  // namespace ib::toml_edit
