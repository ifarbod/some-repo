// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/document.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/document.hpp"

#include "toml_edit/parser/parser.hpp"

namespace ib::toml_edit
{

DocumentMut::DocumentMut() : DocumentMut{Table{}}
{
    this->as_table_mut().set_position(isize{0});
}

DocumentMut::DocumentMut(Table root) : m_root{mem::move(root)} {}

auto DocumentMut::from_str(Str s, const ParseOptions& opts) -> Result<DocumentMut, TomlError>
{
    auto res = Document<Str>::parse(s, opts);
    _TRY(res);
    return res.unwrap_unchecked().into_mut();
}

auto detail::parse_document(Str raw, const ParseOptions& opts) -> Result<ParsedDocument, TomlError>
{
    const auto source = toml_parser::Source{raw};
    auto sink = TomlSink{source, true};
    auto doc = parser::parse_document(source, sink, opts);
    if (!sink.errors().is_empty())
    {
        return sink.errors().remove(0);
    }
    return doc;
}

}  // namespace ib::toml_edit
