// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/de/mod.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/de/value.hpp"

/// deserializes documents into structures, see docs/TOML.md
namespace ib::toml_edit::de
{

/// deserializes a document. `S` owns the source, or is a `Str` that refers to it
template <typename S = Str>
class Deserializer
{
    Item m_root;
    Option<S> m_raw{};

public:
    using Error = de::Error;

    explicit Deserializer(DocumentMut doc) : m_root{mem::move(doc).into_item()} {}

    explicit Deserializer(Document<S> doc) : m_raw{Option<S>{collections::detail::clone(doc.raw_source())}}
    {
        m_root = mem::move(doc).into_item();
    }

    static auto parse(S raw, const ParseOptions& opts = {}) -> Result<Deserializer, Error>
    {
        auto res = Document<S>::parse(mem::move(raw), opts);
        _TRY(res);
        return Deserializer{res.unwrap_unchecked()};
    }

    template <typename T>
    auto deserialize() const -> Result<T, Error>
    {
        auto res = serde::NodeDeserializer{ItemNode{m_root}}.template deserialize_any<T>();
        if (res.is_err())
        {
            auto error = res.unwrap_err_unchecked();
            error.set_input(m_raw ? Option<Str>{m_raw->as_str()} : Option<Str>{});
            return error;
        }
        return res;
    }
};

/// deserializes a document
template <typename T>
auto from_str(Str s, const ParseOptions& opts = {}) -> Result<T, Error>
{
    auto des = Deserializer<Str>::parse(s, opts);
    _TRY(des);
    return des.unwrap_unchecked().template deserialize<T>();
}

/// deserializes a document, that has to be UTF-8
template <typename T>
auto from_slice(Slice<const u8> bytes, const ParseOptions& opts = {}) -> Result<T, Error>
{
    if (const auto error = str::validate_utf8(bytes))
    {
        return Error::custom(string::format("{}", *error));
    }
    return de::from_str<T>(Str::from_utf8(bytes), opts);
}

template <typename T>
auto from_document(DocumentMut doc) -> Result<T, Error>
{
    return Deserializer<Str>{mem::move(doc)}.template deserialize<T>();
}

template <typename T, typename S>
auto from_document(Document<S> doc) -> Result<T, Error>
{
    return Deserializer<S>{mem::move(doc)}.template deserialize<T>();
}

}  // namespace ib::toml_edit::de
