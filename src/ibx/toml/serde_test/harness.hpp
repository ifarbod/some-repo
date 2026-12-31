// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/tests/serde/main.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/json.hpp"
#include "ib/test/test.hpp"
#include "toml.hpp"

/// what the tests of the serde support need. `toml` and `toml_edit` have the same ones, so that the cases are in `.inc`
/// files, which are included with `IB_TOML_CRATE` defined as the namespace that is tested. its `test` has
///
///   constexpr bool IS_EDIT
///   auto from_str<T>(Str) -> Result<T, _>
///   auto value_from_str<T>(Str) -> Result<T, _>
///   auto to_string(const auto&) -> Result<String, _>
///   auto to_string_pretty(const auto&) -> Result<String, _>
///   auto to_string_value(const auto&) -> Result<String, _>

#define IB_EACH_1(M, A) M(A)
#define IB_EACH_2(M, A, ...) M(A) IB_EACH_1(M, __VA_ARGS__)
#define IB_EACH_3(M, A, ...) M(A) IB_EACH_2(M, __VA_ARGS__)
#define IB_EACH_4(M, A, ...) M(A) IB_EACH_3(M, __VA_ARGS__)
#define IB_EACH_N(A1, A2, A3, A4, NAME, ...) NAME
#define IB_EACH(M, ...) IB_EACH_N(__VA_ARGS__, IB_EACH_4, IB_EACH_3, IB_EACH_2, IB_EACH_1, )(M, __VA_ARGS__)

#define IB_SER_FIELD(X) ser_obj_.serialize_entry(#X, X);
#define IB_DE_FIELD(X) , ib::serde::field(#X, res.X)
#define IB_DE_DEFAULT_FIELD(X) , ib::serde::field(#X, res.X).with_default()

#define IB_SERDE_FIELDS_AS(TYPE, DENY, DE_FIELD, ...)                                                              \
    void serialize(auto& ser) const                                                                                \
    {                                                                                                              \
        auto ser_obj_ = ser.serialize_obj();                                                                       \
        IB_EACH(IB_SER_FIELD, __VA_ARGS__)                                                                         \
    }                                                                                                              \
    template <typename D>                                                                                          \
    static auto deserialize(D& des) -> D::template Result<TYPE>                                                    \
    {                                                                                                              \
        auto res = TYPE{};                                                                                         \
        auto fields_res =                                                                                          \
            ib::serde::deserialize_struct(des, ib::serde::StructInfo{#TYPE, DENY} IB_EACH(DE_FIELD, __VA_ARGS__)); \
        _TRY(fields_res);                                                                                          \
        return res;                                                                                                \
    }

/// `#[derive(Serialize, Deserialize)]` for a struct
#define IB_SERDE_FIELDS(TYPE, ...) IB_SERDE_FIELDS_AS(TYPE, false, IB_DE_FIELD, __VA_ARGS__)
/// with `#[serde(deny_unknown_fields)]`
#define IB_SERDE_FIELDS_DENY(TYPE, ...) IB_SERDE_FIELDS_AS(TYPE, true, IB_DE_FIELD, __VA_ARGS__)
/// with `#[serde(default)]` for every field
#define IB_SERDE_FIELDS_DEFAULT(TYPE, ...) IB_SERDE_FIELDS_AS(TYPE, false, IB_DE_DEFAULT_FIELD, __VA_ARGS__)

/// the same for a struct without fields
#define IB_SERDE_EMPTY(TYPE)                                                                \
    void serialize(auto& ser) const                                                         \
    {                                                                                       \
        (void)ser.serialize_obj();                                                          \
    }                                                                                       \
    template <typename D>                                                                   \
    static auto deserialize(D& des) -> D::template Result<TYPE>                             \
    {                                                                                       \
        auto fields_res = ib::serde::deserialize_struct(des, ib::serde::StructInfo{#TYPE}); \
        _TRY(fields_res);                                                                   \
        return TYPE{};                                                                      \
    }

/// the same for a struct with one unnamed field `val`
#define IB_SERDE_NEWTYPE(TYPE, INNER)                           \
    void serialize(auto& ser) const                             \
    {                                                           \
        ser.serialize_any(val);                                 \
    }                                                           \
    template <typename D>                                       \
    static auto deserialize(D& des) -> D::template Result<TYPE> \
    {                                                           \
        auto val_res = des.template deserialize_any<INNER>();   \
        _TRY(val_res);                                          \
        return TYPE{val_res.unwrap_unchecked()};                \
    }

namespace ib::toml::serde_test
{

inline auto s(Str text) -> String
{
    return String::from(text);
}

template <typename T, typename... U>
auto vec_of(T first, U... rest) -> Vec<T>
{
    auto res = Vec<T>{};
    res.push(mem::move(first));
    (res.push(mem::move(rest)), ...);
    return res;
}

template <typename K, typename V>
auto map(K key, V val) -> collections::BTreeMap<K, V>
{
    auto res = collections::BTreeMap<K, V>{};
    res.insert(mem::move(key), mem::move(val));
    return res;
}

/// what is in a structure, to compare it. the types have no operators, and this does not depend on what is tested
auto show(const auto& val) -> String
{
    return serde::json::to_string(val);
}

inline auto show(Range<usize> val) -> String
{
    return string::format("{}..{}", val.m_start, val.m_end);
}

/// the deserialized value is the expected one, as JSON
void check_ok(auto res, Str expected)
{
    ib::assert_(
        res.is_ok(), "expected: {}, error: {}", expected, res.is_err() ? string::format("{}", *res.as_err()) : s(""));
    ib::assert_eq(serde_test::show(*res.as_ok()), expected);
}

void check_err(auto res, Str expected)
{
    ib::assert_(res.is_err(), "it is accepted, expected: {}", expected);
    ib::assert_eq(string::format("{}", *res.as_err()), expected);
}

/// like `unwrap_err`, for the types that cannot be formatted
auto error_of(auto res)
{
    ib::assert_(res.is_err(), "it is accepted");
    return res.unwrap_err_unchecked();
}

/// an enum with every kind of variant
struct TheEnum
{
    enum class Kind : u8
    {
        Plain,
        Tuple,
        NewType,
        Struct,
    };

    Kind kind = Kind::Plain;
    i64 value = 0;
    bool flag = false;
    String text{};

    static constexpr Str VARIANTS[] = {"Plain", "Tuple", "NewType", "Struct"};

public:
    static auto plain() -> TheEnum { return {}; }

    static auto tuple(i64 a, bool b) -> TheEnum { return {Kind::Tuple, a, b}; }

    static auto new_type(Str val) -> TheEnum { return {Kind::NewType, 0, false, String::from(val)}; }

    static auto struct_(i64 val) -> TheEnum { return {Kind::Struct, val}; }

    void serialize(auto& ser) const
    {
        switch (kind)
        {
            case Kind::Plain:
                return ser.serialize_unit_variant("Plain");
            case Kind::Tuple:
            {
                auto seq = ser.serialize_tuple_variant("Tuple");
                seq.serialize_element(value);
                seq.serialize_element(flag);
                return;
            }
            case Kind::NewType:
                return ser.serialize_newtype_variant("NewType", text);
            case Kind::Struct:
            {
                auto obj = ser.serialize_struct_variant("Struct");
                obj.serialize_entry("value", value);
                return;
            }
        }
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<TheEnum>
    {
        auto access_res = des.deserialize_enum("TheEnum", VARIANTS);
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        auto res = TheEnum{Kind(access.index())};
        switch (res.kind)
        {
            case Kind::Plain:
                _TRY(access.unit_variant());
                break;
            case Kind::Tuple:
            {
                auto val = access.template tuple_variant<i64, bool>();
                _TRY(val);
                const auto tuple = val.unwrap_unchecked();
                res.value = tuple.template get<0>();
                res.flag = tuple.template get<1>();
                break;
            }
            case Kind::NewType:
            {
                auto val = access.template newtype_variant<String>();
                _TRY(val);
                res.text = val.unwrap_unchecked();
                break;
            }
            case Kind::Struct:
                _TRY(access.struct_variant({"TheEnum"}, serde::field("value", res.value)));
                break;
        }
        return res;
    }
};

struct Val
{
    TheEnum val{};

public:
    IB_SERDE_FIELDS(Val, val)
};

struct Multi
{
    Vec<TheEnum> enums{};

public:
    IB_SERDE_FIELDS(Multi, enums)
};

}  // namespace ib::toml::serde_test
