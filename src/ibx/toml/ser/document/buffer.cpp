// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/ser/document/buffer.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/ser/document/buffer.hpp"

namespace ib::toml::ser
{

void Buffer::clear()
{
    m_output = String{};
    m_insertions.clear();
    m_next_pos = 0;
}

auto Buffer::to_string() const -> String
{
    auto len = m_output.len();
    m_insertions.iter().for_each([&](const auto& x) { len += x.template get<1>().len() + 1; });
    auto res = String{};
    res.as_mut_vec().reserve(len);

    auto start = usize{0};
    auto is_leading = false;
    m_insertions.iter().for_each(
        [&](const auto& x)
        {
            res.push_str(is_leading ? "\n" : "");
            res.push_str(m_output.as_str()[{start, x.template get<0>().offset}]);
            res.push_str(x.template get<1>().as_str());
            start = x.template get<0>().offset;
            is_leading = start == 0;
        });
    res.push_str(is_leading && !m_output.is_empty() ? "\n" : "");
    res.push_str(m_output.as_str()[{start, m_output.len()}]);
    return res;
}

auto Buffer::new_table(String encoded_key) -> DocTable
{
    auto res = DocTable{};
    res.encoded_key = mem::move(encoded_key);
    res.pos = m_next_pos++;
    return res;
}

auto Buffer::child_key(DocTable& parent, Str key) -> String
{
    auto res = parent.encoded_key.clone();
    res.push_str(res.is_empty() ? "" : ".");
    res.push_str(key);

    if (parent.insert_at == DocTable::NOT_SET)
    {
        // an element of an array needs its own header, even if it only contains tables
        if (parent.is_array && !parent.is_started)
        {
            this->ensure_body(parent);
        }
        parent.insert_at = m_output.len();
    }
    return res;
}

auto Buffer::element_table(Str encoded_key) -> DocTable
{
    auto res = this->new_table(String::from(encoded_key));
    res.is_array = true;
    return res;
}

auto Buffer::ensure_body(DocTable& table) -> String&
{
    const auto is_late = table.insert_at != DocTable::NOT_SET;
    const auto offset = is_late ? table.insert_at : m_output.len();
    auto& dst = is_late ? m_insertions.entry(Insertion{offset, table.pos}).or_insert(String{}) : m_output;
    if (table.is_started)
    {
        return dst;
    }

    table.is_started = true;
    dst.push_str(offset != 0 ? "\n" : "");
    if (!table.encoded_key.is_empty())
    {
        dst.push_str(table.is_array ? "[[" : "[");
        dst.push_str(table.encoded_key.as_str());
        dst.push_str(table.is_array ? "]]\n" : "]\n");
    }
    return dst;
}

void Buffer::push(DocTable& table)
{
    // an empty table has to be mentioned, unless a table in it is
    if (!table.is_started && table.insert_at == DocTable::NOT_SET && !table.encoded_key.is_empty())
    {
        this->ensure_body(table);
    }
}

}  // namespace ib::toml::ser
