// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' tests/{de,ser}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/serde/json.hpp"
#include "ib/test/test.hpp"
#include "json5.hpp"

/// what the tests of reading and writing share
namespace ib::json5::test
{

using collections::BTreeMap;
using collections::IndexMap;

/// `struct TYPE;`
#define IB_JSON5_UNIT(TYPE)                                     \
    void serialize(auto& ser) const                             \
    {                                                           \
        ser.serialize_unit_struct(#TYPE);                       \
    }                                                           \
    template <typename D>                                       \
    static auto deserialize(D& des) -> D::template Result<TYPE> \
    {                                                           \
        _TRY(des.deserialize_unit_struct(#TYPE));               \
        return TYPE{};                                          \
    }

/// `struct TYPE(INNER);`, also for the structs that are written as a tuple. `val` is its value
#define IB_JSON5_NEWTYPE(TYPE, ...)                                 \
    __VA_ARGS__ val{};                                              \
    void serialize(auto& ser) const                                 \
    {                                                               \
        ser.serialize_any(val);                                     \
    }                                                               \
    template <typename D>                                           \
    static auto deserialize(D& des) -> D::template Result<TYPE>     \
    {                                                               \
        auto val_res = des.template deserialize_any<__VA_ARGS__>(); \
        _TRY(val_res);                                              \
        return TYPE{val_res.unwrap_unchecked()};                    \
    }

/// a struct with the fields `A` and `B`, that have the names `A_NAME` and `B_NAME`
#define IB_JSON5_FIELDS(TYPE, A, A_NAME, B, B_NAME)                                                    \
    void serialize(auto& ser) const                                                                    \
    {                                                                                                  \
        auto obj = ser.serialize_obj();                                                                \
        obj.serialize_entry(A_NAME, A);                                                                \
        obj.serialize_entry(B_NAME, B);                                                                \
    }                                                                                                  \
    template <typename D>                                                                              \
    static auto deserialize(D& des) -> D::template Result<TYPE>                                        \
    {                                                                                                  \
        auto res = TYPE{};                                                                             \
        _TRY(serde::deserialize_struct(                                                                \
            des, serde::StructInfo{#TYPE}, serde::field(A_NAME, res.A), serde::field(B_NAME, res.B))); \
        return res;                                                                                    \
    }

/// like the one of the crate serde_bytes
struct ByteBuf
{
    Vec<u8> val{};

public:
    static auto from(Str s) -> ByteBuf { return {Vec<u8>::from(s.as_bytes())}; }

    auto as_str() const -> Str { return Str::from_utf8(val.as_slice()); }

    auto operator==(const ByteBuf& other) const -> bool { return this->as_str() == other.as_str(); }
    auto operator<=>(const ByteBuf& other) const -> i32 { return this->as_str() <=> other.as_str(); }

    void hash(auto& state) const { this->as_str().hash(state); }

    void serialize(auto& ser) const { ser.serialize_bytes(val.as_slice()); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<ByteBuf>
    {
        auto res = des.deserialize_bytes();
        _TRY(res);
        return ByteBuf{res.unwrap_unchecked()};
    }
};

/// `enum KeyEnum { A, B, C(()) }`
struct KeyEnum
{
    usize index = 0;

    static constexpr Str VARIANTS[] = {"A", "B", "C"};

public:
    auto operator==(const KeyEnum& other) const -> bool { return index == other.index; }
    auto operator<=>(const KeyEnum& other) const -> i32 { return i32(index) - i32(other.index); }

    void hash(auto& state) const { VARIANTS[index].hash(state); }

    void serialize(auto& ser) const
    {
        index == 2 ? ser.serialize_newtype_variant("C", Unit{}) : ser.serialize_unit_variant(VARIANTS[index]);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<KeyEnum>
    {
        auto access_res = des.deserialize_enum("E", VARIANTS);
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        const auto res = KeyEnum{access.index()};
        if (res.index == 2)
        {
            _TRY(access.template newtype_variant<Unit>());
        }
        else
        {
            _TRY(access.unit_variant());
        }
        return res;
    }
};

struct Image
{
    usize width = 0;
    usize height = 0;
    Str aspect_ratio{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("width", width);
        obj.serialize_entry("height", height);
        obj.serialize_entry("aspect-ratio", aspect_ratio);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Image>
    {
        auto res = Image{};
        _TRY(serde::deserialize_struct(des, serde::StructInfo{"Image"}, serde::field("width", res.width),
            serde::field("height", res.height), serde::field("aspect-ratio", res.aspect_ratio)));
        return res;
    }
};

// Examples from https://serde.rs/json.html

struct W
{
    i32 a = 0;
    i32 b = 0;
    IB_JSON5_FIELDS(W, a, "a", b, "b")
};

struct X
{
    IB_JSON5_NEWTYPE(X, Tuple<i32, i32>)
};

struct Y
{
    IB_JSON5_NEWTYPE(Y, i32)
};

struct Z
{
    IB_JSON5_UNIT(Z)
};

/// `enum E { W { a: i32, b: i32 }, X(i32, i32), Y(i32), Z }`
struct E
{
    usize index = 0;
    i32 a = 0;
    i32 b = 0;

    static constexpr Str VARIANTS[] = {"W", "X", "Y", "Z"};

public:
    void serialize(auto& ser) const
    {
        switch (index)
        {
            case 0:
            {
                auto obj = ser.serialize_struct_variant("W");
                obj.serialize_entry("a", a);
                obj.serialize_entry("b", b);
                return;
            }
            case 1:
            {
                auto seq = ser.serialize_tuple_variant("X");
                seq.serialize_element(a);
                seq.serialize_element(b);
                return;
            }
            case 2:
                return ser.serialize_newtype_variant("Y", a);
            default:
                return ser.serialize_unit_variant("Z");
        }
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<E>
    {
        auto access_res = des.deserialize_enum("E", VARIANTS);
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        auto res = E{access.index()};
        switch (res.index)
        {
            case 0:
                _TRY(access.struct_variant({"E::W"}, serde::field("a", res.a), serde::field("b", res.b)));
                break;
            case 1:
            {
                auto val = access.template tuple_variant<i32, i32>();
                _TRY(val);
                tie(res.a, res.b) = val.unwrap_unchecked();
                break;
            }
            case 2:
            {
                auto val = access.template newtype_variant<i32>();
                _TRY(val);
                res.a = val.unwrap_unchecked();
                break;
            }
            default:
                _TRY(access.unit_variant());
                break;
        }
        return res;
    }
};

/// the deserialized value is the expected one, as the text of `ib::serde::json`: that does not depend on what is tested
template <typename T>
void check_ok(Str text, Str expected, panic::SourceLoc loc = panic::SourceLoc::current())
{
    const auto res = json5::from_str<T>(text);
    ib::assert_eq(
        res.is_ok() ? serde::json::to_string(*res.as_ok()) : string::format("{}", *res.as_err()), expected, loc);
}

template <typename T>
void check_err(Str text, const Error& expected, panic::SourceLoc loc = panic::SourceLoc::current())
{
    const auto res = json5::from_str<T>(text);
    ib::assert_eq(res.is_ok() ? String::from("it is valid") : string::format("{}", *res.as_err()),
        string::format("{}", expected), loc);
    ib::assert_eq(*res.as_err() == expected, true, loc);
}

/// the output, or the error
auto show(Result<String> res) -> String;

}  // namespace ib::json5::test
