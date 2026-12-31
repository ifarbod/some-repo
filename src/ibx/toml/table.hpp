// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/table.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml/value.hpp"

namespace ib::toml::detail
{

/// tells whether something is serialized as a table. the variants of an enum with more than one value are not, the
/// name of the variant would be the only key
class TableSerializer
{
    Option<ser::Error> m_error{};

public:
    static constexpr auto is_human_readable() -> bool { return true; }

    static auto check(const auto& val) -> Option<ser::Error>
    {
        auto ser = TableSerializer{};
        ser.serialize_any(val);
        return mem::take(ser.m_error);
    }

    struct Ignore
    {
        void serialize_element(const auto&) {}
        void serialize_entry(const auto&, const auto&) {}
    };

    void serialize_any(const auto& val) { serde::serialize_value(*this, val); }

    void serialize_bool(bool) { this->unsupported(); }
    void serialize_num(auto) { this->unsupported(); }
    void serialize_wide_int(auto) { this->unsupported(); }
    void serialize_char(char32_t) { this->unsupported(); }
    void serialize_str(Str) { this->unsupported(); }
    void serialize_bytes(Slice<const u8>) { this->unsupported(); }
    void serialize_none() { m_error = Option<ser::Error>{ser::Error::unsupported_none()}; }
    void serialize_some(const auto& val) { this->serialize_any(val); }
    void serialize_unit() { this->unsupported(); }
    void serialize_unit_struct(Str) { this->unsupported(); }
    void serialize_datetime(const auto&) { this->unsupported(); }
    void serialize_error(Str msg) { m_error = Option<ser::Error>{ser::Error::custom(String::from(msg))}; }
    void serialize_unit_variant(Str) { this->unsupported(); }
    void serialize_newtype_variant(Str, const auto&) {}

    auto serialize_seq() -> Ignore
    {
        this->unsupported();
        return {};
    }

    auto serialize_obj() -> Ignore { return {}; }

    auto serialize_tuple_variant(Str) -> Ignore { return this->serialize_seq(); }

    auto serialize_struct_variant(Str) -> Ignore { return this->serialize_seq(); }

private:
    void unsupported() { m_error = Option<ser::Error>{ser::Error::unsupported_type("")}; }
};

/// the functions that only a `Map<String, Value>` has
template <>
struct TableOps<Value>
{
    static auto from_str(Str s) -> Result<Table, de::Error>;

    static auto to_string(const Table& table) -> String;

    static auto try_from(const auto& val) -> Result<Table, ser::Error>
    {
        if (auto error = TableSerializer::check(val))
        {
            return error.unwrap_unchecked();
        }
        auto res = Value::try_from(val);
        _TRY(res);
        auto value = res.unwrap_unchecked();
        return mem::move(*value.as_table_mut());
    }

    template <typename T>
    static auto try_into(const Table& table) -> Result<T, de::Error>
    {
        return serde::NodeDeserializer{ValueNode{table}}.template deserialize_any<T>();
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Table>
    {
        if constexpr (requires { des.node(); })
        {
            if (des.node().kind() == serde::Kind::Map)
            {
                auto table = Table{};
                if (auto error = Value::read_map(des.node(), table))
                {
                    return error.unwrap_unchecked();
                }
                return table;
            }
        }
        auto access_res = des.deserialize_dict();
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        auto res = Table{};
        auto duplicate = Option<String>{};
        _TRY(access.template for_each<Value>(
            [&](Str key, Value val)
            {
                if (!duplicate && res.insert(String::from(key), mem::move(val)))
                {
                    duplicate = Option<String>{String::from(key)};
                }
            }));
        if (duplicate)
        {
            return D::custom_error(string::format("duplicate key: `{}`", *duplicate).as_str());
        }
        return res;
    }
};

}  // namespace ib::toml::detail
