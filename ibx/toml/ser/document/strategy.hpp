// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/ser/document/strategy.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/serde.hpp"

namespace ib::toml::ser::detail
{

/// how something is written in a table
enum class Strategy : u8
{
    Value,
    Table,
    ArrayOfTables,
    Skip,
    Unknown,
};

/// finds out what a value is, without writing it
class WalkValue
{
    Strategy m_strategy = Strategy::Unknown;

public:
    static constexpr auto is_human_readable() -> bool { return true; }

    static auto strategy_of(const auto& val) -> Strategy
    {
        auto walk = WalkValue{};
        walk.serialize_any(val);
        return walk.m_strategy;
    }

    struct Ignore
    {
        void serialize_element(const auto&) {}
        void serialize_entry(const auto&, const auto&) {}
    };

    /// an array of tables if every element is a table, and there is one
    class IB_GSL_POINTER SerializeSeq
    {
        WalkValue& m_walk;
        bool m_is_empty = true;
        bool m_has_value = false;

    public:
        explicit SerializeSeq(WalkValue& walk IB_LIFETIMEBOUND) : m_walk{walk} {}

        ~SerializeSeq() { m_walk.m_strategy = m_is_empty || m_has_value ? Strategy::Value : Strategy::ArrayOfTables; }

        SerializeSeq(const SerializeSeq&) = IB_DECL_DELETE("the serializer owns the sequence");
        void operator=(const SerializeSeq&) = IB_DECL_DELETE("the serializer owns the sequence");

        void serialize_element(const auto& val)
        {
            m_is_empty = false;
            m_has_value = m_has_value || WalkValue::strategy_of(val) != Strategy::Table;
        }
    };

    void serialize_any(const auto& val) { serde::serialize_value(*this, val); }

    void serialize_bool(bool) { m_strategy = Strategy::Value; }
    void serialize_num(auto) { m_strategy = Strategy::Value; }
    void serialize_wide_int(auto) { m_strategy = Strategy::Value; }
    void serialize_char(char32_t) { m_strategy = Strategy::Value; }
    void serialize_str(Str) { m_strategy = Strategy::Value; }
    void serialize_bytes(Slice<const u8>) { m_strategy = Strategy::Value; }
    void serialize_none() { m_strategy = Strategy::Skip; }
    void serialize_some(const auto& val) { this->serialize_any(val); }
    void serialize_unit() { m_strategy = Strategy::Value; }
    void serialize_unit_struct(Str) { m_strategy = Strategy::Value; }
    void serialize_datetime(const auto&) { m_strategy = Strategy::Value; }
    void serialize_error(Str) { m_strategy = Strategy::Unknown; }
    void serialize_unit_variant(Str) { m_strategy = Strategy::Value; }
    void serialize_newtype_variant(Str, const auto&) { m_strategy = Strategy::Table; }

    auto serialize_seq() -> SerializeSeq { return SerializeSeq{*this}; }

    auto serialize_obj() -> Ignore
    {
        m_strategy = Strategy::Table;
        return {};
    }

    auto serialize_tuple_variant(Str) -> Ignore { return this->serialize_obj(); }

    auto serialize_struct_variant(Str) -> Ignore { return this->serialize_obj(); }
};

}  // namespace ib::toml::ser::detail
