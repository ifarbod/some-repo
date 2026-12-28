// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/ser/{array,key,map,value}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/ser_tree.hpp"
#include "toml_edit/document.hpp"
#include "toml_edit/ser/error.hpp"

namespace ib::toml_edit::ser
{

/// creates the values of a `serde::TreeSerializer`: it is the serializer of upstream's values, arrays, maps and keys
struct ValueBuilder
{
    using Value = toml_edit::Value;
    using Error = ser::Error;
    using Map = InlineTable;
    static constexpr bool KEYS_ARE_STRINGS = false;

public:
    static auto from_bool(bool val) -> Value { return val; }

    static auto from_int(i64 val) -> Value { return val; }

    static auto from_float(f64 val) -> Value { return val; }

    static auto from_str(Str val) -> Value { return val; }

    static auto from_datetime(const Datetime& val) -> Value { return Datetime(val); }

    static auto from_seq(Vec<Value> items) -> Value
    {
        auto res = Array{};
        for (auto& item : items)
        {
            res.push(mem::move(item));
        }
        return res;
    }

    static auto from_map(Map map) -> Value { return map; }

    static void insert(Map& map, String key, Value val) { map.insert(key.as_str(), mem::move(val)); }

    static auto custom_error(String msg) -> Error { return Error::custom(mem::move(msg)); }

    static auto unsupported_type(Str name) -> Error { return Error::unsupported_type(name); }

    static auto unsupported_none() -> Error { return Error::unsupported_none(); }

    static auto key_not_string() -> Error { return Error::key_not_string(); }

    static auto u64_out_of_range() -> Error { return Error::out_of_range("u64"); }
};

using ValueSerializer = serde::TreeSerializer<ValueBuilder>;

auto to_value(const auto& val) -> Result<Value, Error>
{
    auto ser = ValueSerializer{};
    ser.serialize_any(val);
    return mem::move(ser).finish();
}

}  // namespace ib::toml_edit::ser
