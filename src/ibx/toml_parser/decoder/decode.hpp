// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/decoder/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_parser/source.hpp"

/// the functions behind `Raw`. the spans of the errors are relative to `raw`
namespace ib::toml_parser::detail
{

void decode_literal_string(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error);
void decode_ml_literal_string(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error);
void decode_basic_string(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error);
void decode_ml_basic_string(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error);
void decode_unquoted_key(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error);

auto decode_unquoted_scalar(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error) -> ScalarKind;

void decode_comment(const Raw& raw, Dyn<ErrorSink> error);
void decode_newline(const Raw& raw, Dyn<ErrorSink> error);

constexpr Str ALLOCATION_ERROR = "could not allocate for string";

}  // namespace ib::toml_parser::detail
