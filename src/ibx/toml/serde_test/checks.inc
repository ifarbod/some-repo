// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/tests/serde/main.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

// what depends on the crate that is tested, see harness.hpp

namespace ib::IB_TOML_CRATE::test
{

using namespace toml::serde_test;

/// the documents that the crates write are not the same
static auto pick(Str for_toml, Str for_edit) -> Str
{
    return IS_EDIT ? for_edit : for_toml;
}

/// `T` can be read from what is written, also with a table and JSON in between
template <typename T>
void check_value(const T& input, Str expected)
{
    const auto text = test::to_string_value(input).unwrap();
    ib::assert_eq(text, expected);
    check_ok(value_from_str<T>(text.as_str()), show(input).as_str());
    const auto json = show(value_from_str<toml::Value>(text.as_str()).unwrap());
    auto des = serde::json::Deserializer::from_str(json.as_str());
    check_ok(des.template deserialize_any<T>(), show(input).as_str());
}

template <typename T>
void check_document(const T& input, Str text)
{
    check_ok(from_str<T>(text), show(input).as_str());
    const auto json = show(from_str<toml::Table>(text).unwrap());
    auto des = serde::json::Deserializer::from_str(json.as_str());
    check_ok(des.template deserialize_any<T>(), show(input).as_str());
}

template <typename T>
void check_string(const T& input, Str expected)
{
    const auto text = test::to_string(input).unwrap();
    ib::assert_eq(text, expected);
    check_document(input, text.as_str());
}

template <typename T>
void check_pretty(const T& input, Str expected)
{
    const auto text = test::to_string_pretty(input).unwrap();
    ib::assert_eq(text, expected);
    check_document(input, text.as_str());
}

/// the structure is the same as the table, in both directions
template <typename T>
void equivalent(const T& literal, const toml::Table& table)
{
    const auto text = test::to_string(table).unwrap();
    const auto pretty = test::to_string_pretty(table).unwrap();
    ib::assert_eq(test::to_string(literal).unwrap(), text);
    ib::assert_eq(test::to_string_pretty(literal).unwrap(), pretty);

    const auto expected = show(literal);
    check_ok(from_str<T>(text.as_str()), expected.as_str());
    check_ok(from_str<T>(pretty.as_str()), expected.as_str());
    ib::assert_eq(from_str<toml::Table>(text.as_str()).unwrap(), table);
    ib::assert_eq(from_str<toml::Table>(pretty.as_str()).unwrap(), table);

    check_ok(table.template try_into<T>(), expected.as_str());
    check_ok(toml::Value{table.clone()}.template try_into<T>(), expected.as_str());
    ib::assert_eq(toml::Table::try_from(literal).unwrap(), table);
}

/// the table is not a `T`: the error of the document, and the one of the table
template <typename T>
void check_errors(const toml::Table& table, Str msg_parse, Str msg_decode)
{
    check_err(from_str<T>(test::to_string(table).unwrap().as_str()), msg_parse);
    ib::assert_(from_str<T>(test::to_string_pretty(table).unwrap().as_str()).is_err(), "it is accepted");
    check_err(table.template try_into<T>(), msg_decode);
}

}  // namespace ib::IB_TOML_CRATE::test
