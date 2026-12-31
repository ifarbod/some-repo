// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/tests/{decoder,encoder}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml.hpp"
#include "toml_parser/decoded.hpp"

/// converts between tables and the values of the toml-test suite
namespace ib::toml::test
{

using toml_parser::testdata::Decoded;

inline auto to_decoded(const Table& table) -> Decoded;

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
            for (const auto& x : *val.as_array())
            {
                res.items.push(test::to_decoded(x));
            }
            return res;
        }
        case Value::Kind::Table:
            break;
    }
    return test::to_decoded(*val.as_table());
}

inline auto to_decoded(const Table& table) -> Decoded
{
    auto res = Decoded{};
    table.iter().for_each(
        [&](const auto& x) { res.entries.insert(x.template get<0>().clone(), test::to_decoded(x.template get<1>())); });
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
        auto res = Table{};
        decoded.entries.iter().for_each(
            [&](const auto& x) { res.insert(x.template get<0>().clone(), test::from_decoded(x.template get<1>())); });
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

}  // namespace ib::toml::test
