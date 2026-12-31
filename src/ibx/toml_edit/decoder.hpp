// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/tests/{decoder,encoder}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit.hpp"
#include "toml_parser/decoded.hpp"

/// converts between documents and the values of the toml-test suite
namespace ib::toml_edit::test
{

using toml_parser::testdata::Decoded;

inline auto to_decoded(const Value& val) -> Decoded
{
    switch (val.kind())
    {
        case Value::Kind::String:
            return Decoded::scalar("string", String::from(*val.as_str()));
        case Value::Kind::Integer:
            return Decoded::integer(*val.as_integer());
        case Value::Kind::Float:
            return Decoded::floating(*val.as_float());
        case Value::Kind::Boolean:
            return Decoded::boolean(*val.as_bool());
        case Value::Kind::Datetime:
            return Decoded::datetime(*val.as_datetime());
        case Value::Kind::Array:
        {
            auto res = Decoded::array();
            val.as_array()->iter().for_each([&](const auto& x) { res.items.push(test::to_decoded(x)); });
            return res;
        }
        case Value::Kind::InlineTable:
        {
            auto res = Decoded{};
            val.as_inline_table()->iter().for_each([&](const auto& x)
                { res.entries.insert(String::from(x.template get<0>()), test::to_decoded(x.template get<1>())); });
            return res;
        }
    }
    return {};
}

inline auto to_decoded(const Table& table) -> Decoded;

inline auto to_decoded(const Item& item) -> Decoded
{
    if (const auto table = item.as_table())
    {
        return test::to_decoded(*table);
    }
    if (const auto tables = item.as_array_of_tables())
    {
        auto res = Decoded::array();
        tables->iter().for_each([&](const auto& x) { res.items.push(test::to_decoded(x)); });
        return res;
    }
    return test::to_decoded(item.as_value().unwrap());
}

inline auto to_decoded(const Table& table) -> Decoded
{
    auto res = Decoded{};
    table.iter().for_each([&](const auto& x)
        { res.entries.insert(String::from(x.template get<0>()), test::to_decoded(x.template get<1>())); });
    return res;
}

inline auto from_decoded(const Decoded& decoded) -> Value
{
    if (decoded.kind == Decoded::Kind::Array)
    {
        auto res = Array{};
        for (const auto& item : decoded.items)
        {
            res.push(test::from_decoded(item));
        }
        return res;
    }
    if (decoded.kind == Decoded::Kind::Table)
    {
        auto res = InlineTable{};
        decoded.entries.iter().for_each(
            [&](const auto& x) { res.insert(x.template get<0>().as_str(), test::from_decoded(x.template get<1>())); });
        return res;
    }

    const auto text = decoded.value.as_str();
    if (decoded.type == "string")
    {
        return text;
    }
    if (decoded.type == "integer")
    {
        return str::from_str_radix(text, 10).unwrap();
    }
    if (decoded.type == "float")
    {
        return flt::parse<f64>(text).unwrap();
    }
    if (decoded.type == "bool")
    {
        return text == "true";
    }
    return Datetime::from_str(text).unwrap();
}

}  // namespace ib::toml_edit::test
