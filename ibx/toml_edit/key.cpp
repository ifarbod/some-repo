// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/key.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/key.hpp"

#include "toml_edit/parser/parser.hpp"
#include "toml_writer.hpp"

namespace ib::toml_edit
{

auto Key::parse(Str repr, const ParseOptions& opts) -> Result<Vec<Key>, TomlError>
{
    const auto source = toml_parser::Source{repr};
    auto sink = TomlSink{source, true};
    auto keys = parser::parse_key_path(source, sink, opts);
    if (!sink.errors().is_empty())
    {
        return sink.errors().remove(0);
    }
    const auto input = Arc<String>::new_(String::from(repr));
    for (auto& key : keys)
    {
        key.despan(input);
    }
    return keys;
}

auto Key::from_str(Str repr) -> Result<Key, TomlError>
{
    const auto source = toml_parser::Source{repr};
    auto sink = TomlSink{source, true};
    auto key = parser::parse_key(source, sink, {});
    if (!sink.errors().is_empty())
    {
        return sink.errors().remove(0);
    }
    key.despan(Arc<String>::new_(String::from(repr)));
    return key;
}

auto Key::with_repr_unchecked(Repr repr) && -> Key
{
    m_repr = Option<Repr>{mem::move(repr)};
    return mem::move(*this);
}

auto Key::with_leaf_decor(Decor decor) && -> Key
{
    m_leaf_decor = mem::move(decor);
    return mem::move(*this);
}

auto Key::with_dotted_decor(Decor decor) && -> Key
{
    m_dotted_decor = mem::move(decor);
    return mem::move(*this);
}

auto Key::default_repr() const -> Repr
{
    return Repr::new_unchecked(toml_writer::to_toml_key(this->get()));
}

auto Key::display_repr() const -> CowStr
{
    return detail::display_repr(m_repr, [&] { return this->default_repr(); });
}

void Key::fmt()
{
    m_repr = Option<Repr>{};
    m_leaf_decor.clear();
    m_dotted_decor.clear();
}

auto Key::clone() const -> Key
{
    auto res = Key{m_key.clone()};
    if (m_repr)
    {
        res.m_repr = Option<Repr>{m_repr->clone()};
    }
    res.m_leaf_decor = m_leaf_decor.clone();
    res.m_dotted_decor = m_dotted_decor.clone();
    return res;
}

void Key::despan(const Arc<String>& input)
{
    m_leaf_decor.despan(input);
    m_dotted_decor.despan(input);
    if (m_repr)
    {
        m_repr->despan(input);
    }
}

}  // namespace ib::toml_edit
