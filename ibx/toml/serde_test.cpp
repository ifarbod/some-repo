// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/tests/serde/main.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/serde_test/harness.hpp"

namespace ib::toml::test
{

static constexpr bool IS_EDIT = false;

using toml::from_str;
using toml::to_string;
using toml::to_string_pretty;

template <typename T>
static auto value_from_str(Str text) -> Result<T, de::Error>
{
    auto des = de::ValueDeserializer::parse(text);
    _TRY(des);
    return des.unwrap_unchecked().template deserialize<T>();
}

static auto to_string_value(const auto& val) -> Result<String, ser::Error>
{
    auto res = String{};
    auto ser = ser::ValueSerializer{res};
    ser.serialize_any(val);
    _TRY(ser.finish());
    return res;
}

}  // namespace ib::toml::test

#define IB_TOML_CRATE toml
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
