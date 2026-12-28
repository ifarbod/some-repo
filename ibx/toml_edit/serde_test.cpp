// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/tests/serde/main.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/serde_test/harness.hpp"
#include "toml_edit.hpp"

namespace ib::toml_edit::test
{

static constexpr bool IS_EDIT = true;

using de::from_str;
using ser::to_string;
using ser::to_string_pretty;

template <typename T>
static auto value_from_str(Str text) -> Result<T, de::Error>
{
    return de::ValueDeserializer::from_str(text).unwrap().template deserialize<T>();
}

static auto to_string_value(const auto& val) -> Result<String, ser::Error>
{
    auto res = ser::to_value(val);
    _TRY(res);
    return string::format("{}", res.unwrap_unchecked());
}

}  // namespace ib::toml_edit::test

#define IB_TOML_CRATE toml_edit
// clang-format off
#include "toml/serde_test/checks.inc"
#include "toml/serde_test/de_enum.inc"
#include "toml/serde_test/de_errors.inc"
#include "toml/serde_test/keys.inc"
#include "toml/serde_test/ser_enum.inc"
#include "toml/serde_test/ser_tables_last.inc"
#include "toml/serde_test/ser_to_string.inc"
#include "toml/serde_test/ser_to_string_pretty.inc"
#include "toml/serde_test/spanned.inc"
#include "toml/serde_test/general.inc"
// clang-format on
