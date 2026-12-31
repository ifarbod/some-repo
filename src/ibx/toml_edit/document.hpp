// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/document.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/item.hpp"

namespace ib::toml_edit
{

/// a document that can be edited. what is not touched is written the way it was
class DocumentMut
{
    Item m_root;
    RawString m_trailing;

public:
    DocumentMut();
    DocumentMut(Table root);
    DocumentMut(Item root, RawString trailing) : m_root{mem::move(root)}, m_trailing{mem::move(trailing)} {}

    static auto from_str(Str s, const ParseOptions& opts = {}) -> Result<DocumentMut, TomlError>;

    auto clone() const -> DocumentMut { return DocumentMut{m_root.clone(), m_trailing.clone()}; }

public:
    auto as_item() const IB_LIFETIMEBOUND -> const Item& { return m_root; }

    auto as_item_mut() IB_LIFETIMEBOUND -> Item& { return m_root; }

    auto into_item() && -> Item { return mem::move(m_root); }

    auto as_table() const IB_LIFETIMEBOUND -> const Table& { return m_root.as_table().unwrap(); }

    auto as_table_mut() IB_LIFETIMEBOUND -> Table& { return m_root.as_table_mut().unwrap(); }

    auto into_table() && -> Table { return mem::move(m_root).into_table().unwrap(); }

    auto iter() const -> Table::Iter { return this->as_table().iter(); }

    /// what is behind the last value
    auto trailing() const IB_LIFETIMEBOUND -> const RawString& { return m_trailing; }

    void set_trailing(RawString trailing) { m_trailing = mem::move(trailing); }

    // trait: Deref<Table>
    auto operator*() const -> const Table& { return this->as_table(); }

    auto operator*() -> Table& { return this->as_table_mut(); }

    auto operator->() const -> const Table* { return &this->as_table(); }

    auto operator->() -> Table* { return &this->as_table_mut(); }

    auto operator[](Str key) const -> const Item& { return m_root[key]; }

    auto operator[](Str key) -> Item& { return m_root[key]; }

    auto to_string() const -> String;

    // trait: fmt::Display
    void fmt(auto& f) const { f.write_str(this->to_string().as_str()); }
};

namespace detail
{

struct ParsedDocument
{
    Item root;
    RawString trailing;
};

auto parse_document(Str raw, const ParseOptions& opts) -> Result<ParsedDocument, TomlError>;

}  // namespace detail

/// a read-only document that knows where everything is in its source, see `span`.
///
/// `S` is a `Str` to borrow the source, or a `String` to own it
template <typename S = Str>
class Document
{
    Item m_root;
    RawString m_trailing;
    S m_raw;

public:
    Document() : m_root{Table{}}, m_raw{} { m_root.as_table_mut()->set_position(isize{0}); }

    static auto parse(S raw, const ParseOptions& opts = {}) -> Result<Document, TomlError>
    {
        auto res = detail::parse_document(raw.as_str(), opts);
        _TRY(res);
        auto doc = res.unwrap_unchecked();
        return Document{mem::move(doc.root), mem::move(doc.trailing), mem::move(raw)};
    }

    static auto from_str(Str raw) -> Result<Document, TomlError>
    {
        if constexpr (trait::same_<S, Str>)
        {
            return Document::parse(raw);
        }
        else
        {
            return Document::parse(S::from(raw));
        }
    }

    auto clone() const -> Document
    {
        return Document{m_root.clone(), m_trailing.clone(), collections::detail::clone(m_raw)};
    }

    /// a document that can be edited. it has a copy of the source, unless this one owned it
    auto into_mut() && -> DocumentMut
    {
        auto input = Arc<String>{};
        if constexpr (trait::same_<S, String>)
        {
            input = Arc<String>::new_(mem::move(m_raw));
        }
        else
        {
            input = Arc<String>::new_(String::from(m_raw.as_str()));
        }
        m_root.despan(input);
        m_trailing.despan(input);
        return DocumentMut{mem::move(m_root), mem::move(m_trailing)};
    }

public:
    auto as_item() const IB_LIFETIMEBOUND -> const Item& { return m_root; }

    auto into_item() && -> Item { return mem::move(m_root); }

    auto as_table() const IB_LIFETIMEBOUND -> const Table& { return m_root.as_table().unwrap(); }

    auto into_table() && -> Table { return mem::move(m_root).into_table().unwrap(); }

    auto iter() const -> Table::Iter { return this->as_table().iter(); }

    auto trailing() const IB_LIFETIMEBOUND -> const RawString& { return m_trailing; }

    auto raw() const IB_LIFETIMEBOUND -> Str { return m_raw.as_str(); }

    auto raw_source() const IB_LIFETIMEBOUND -> const S& { return m_raw; }

    // trait: Deref<Table>
    auto operator*() const -> const Table& { return this->as_table(); }

    auto operator->() const -> const Table* { return &this->as_table(); }

    auto operator[](Str key) const -> const Item& { return this->as_table()[key]; }

private:
    Document(Item root, RawString trailing, S raw)
        : m_root{mem::move(root)}, m_trailing{mem::move(trailing)}, m_raw{mem::move(raw)}
    {
    }
};

/// the former name of `Document`
template <typename S = Str>
using ImDocument = Document<S>;

}  // namespace ib::toml_edit
