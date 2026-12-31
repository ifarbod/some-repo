// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/encode.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/encode.hpp"

#include "toml_writer.hpp"

namespace ib::toml_edit
{

namespace detail
{

auto to_repr(const String& val) -> Repr
{
    return Repr::new_unchecked(toml_writer::to_toml_value(val));
}

auto to_repr(i64 val) -> Repr
{
    return Repr::new_unchecked(toml_writer::to_toml_value(val));
}

auto to_repr(f64 val) -> Repr
{
    return Repr::new_unchecked(toml_writer::to_toml_value(val));
}

auto to_repr(bool val) -> Repr
{
    return Repr::new_unchecked(toml_writer::to_toml_value(val));
}

auto to_repr(const Datetime& val) -> Repr
{
    return Repr::new_unchecked(string::format("{}", val));
}

void clear_decor(KeyValuePairs& items)
{
    items.iter_mut().for_each(
        [&](auto& entry)
        {
            if (auto val = entry.template get<1>().as_value_mut())
            {
                auto key = detail::key_mut(items, entry.template get<0>().get());
                key->leaf_decor_mut().clear();
                key->dotted_decor_mut().clear();
                val->decor_mut().clear();
            }
        });
}

void despan(KeyValuePairs& items, const Arc<String>& input)
{
    for (auto i = usize{0}; i < items.len(); ++i)
    {
        auto entry = items.get_index_mut(i);
        entry->get<0>().despan(input);
        entry->get<1>().despan(input);
    }
}

auto get_key_value_raw(KeyValuePairs& items, Str key) -> Option<Tuple<Key&, Item&>>
{
    const auto idx = items.get_index_of(key);
    return idx ? items.get_index_mut(*idx) : Option<Tuple<Key&, Item&>>{};
}

auto get_key_value(const KeyValuePairs& items, Str key) -> Option<Tuple<const Key&, const Item&>>
{
    const auto entry = items.get_key_value(key);
    return entry && !entry->get<1>().is_none() ? entry : Option<Tuple<const Key&, const Item&>>{};
}

auto get_key_value_mut(KeyValuePairs& items, Str key) -> Option<Tuple<KeyMut, Item&>>
{
    auto entry = detail::get_key_value_raw(items, key);
    if (!entry || entry->get<1>().is_none())
    {
        return {};
    }
    return Tuple<KeyMut, Item&>{KeyMut{entry->get<0>()}, entry->get<1>()};
}

auto key_mut(KeyValuePairs& items, Str key) -> Option<KeyMut>
{
    auto entry = detail::get_key_value_raw(items, key);
    return entry ? Option<KeyMut>{KeyMut{entry->get<0>()}} : Option<KeyMut>{};
}

namespace
{

struct DefaultDecor
{
    Str prefix;
    Str suffix;
};

// `key1 = value1`
constexpr auto KEY_DECOR = DefaultDecor{"", " "};
constexpr auto VALUE_DECOR = DefaultDecor{" ", ""};
constexpr auto TABLE_DECOR = DefaultDecor{"\n", ""};
constexpr auto KEY_PATH_DECOR = DefaultDecor{"", ""};
// `{ key = value }`
constexpr auto INLINE_KEY_DECOR = DefaultDecor{" ", " "};
constexpr auto TRAILING_VALUE_DECOR = DefaultDecor{" ", " "};
// `[value1, value2]`
constexpr auto LEADING_VALUE_DECOR = DefaultDecor{"", ""};

void encode_key_path(String& out, const KeyPath& path, DefaultDecor default_decor, const Decor& leaf_decor)
{
    for (auto i = usize{0}; i < path.len(); ++i)
    {
        const auto& key = *path[i];
        if (i == 0)
        {
            leaf_decor.encode_prefix(out, default_decor.prefix);
        }
        else
        {
            out.push_str(".");
            key.dotted_decor().encode_prefix(out, KEY_PATH_DECOR.prefix);
        }

        out.push_str(key.display_repr().as_str());

        if (i + 1 == path.len())
        {
            leaf_decor.encode_suffix(out, default_decor.suffix);
        }
        else
        {
            key.dotted_decor().encode_suffix(out, KEY_PATH_DECOR.suffix);
        }
    }
}

void encode_body(String& out, const Table& table)
{
    detail::for_each_value(table,
        [&](const KeyPath& path, const Value& val)
        {
            encode_key_path(out, path, KEY_DECOR, (*path.last())->leaf_decor());
            out.push_str("=");
            val.encode(out, VALUE_DECOR.prefix, VALUE_DECOR.suffix);
            out.push_str("\n");
        });
}

auto has_values(const Table& table) -> bool
{
    auto res = false;
    detail::for_each_value(table, [&](const KeyPath&, const Value&) { res = true; });
    return res;
}

struct TableRef
{
    isize position;
    const Table* table;
    KeyPath path;
    bool is_array;
};

void collect_tables(const Table& table, KeyPath& path, bool is_array, isize& last_position, Vec<TableRef>& out)
{
    if (!table.is_dotted())
    {
        last_position = table.position().unwrap_or(last_position);
        out.push(TableRef{last_position, &table, path.clone(), is_array});
    }

    for (auto iter = Access::items(table).iter(); const auto entry = iter.next();)
    {
        path.push(&entry->get<0>());
        if (const auto inner = entry->get<1>().as_table())
        {
            collect_tables(*inner, path, false, last_position, out);
        }
        else if (const auto tables = entry->get<1>().as_array_of_tables())
        {
            for (auto inner_iter = tables->iter(); const auto element = inner_iter.next();)
            {
                collect_tables(*element, path, true, last_position, out);
            }
        }
        path.pop();
    }
}

void encode_table(String& out, const TableRef& ref, bool& is_first)
{
    const auto& table = *ref.table;
    // an implicit table without values is not written, so it goes away with the last table that is in it
    const auto is_visible = ref.is_array || !table.is_implicit() || has_values(table);
    if (ref.path.is_empty())
    {
        // the root has no header
        is_first = is_first && !has_values(table);
    }
    else if (is_visible)
    {
        const auto default_prefix = is_first ? Str{} : TABLE_DECOR.prefix;
        is_first = false;

        // a key that used to be in front of a value may have a comment, that does not fit between the brackets
        static const auto EMPTY = Decor{};
        const auto& leaf_decor = (*ref.path.last())->leaf_decor();
        const auto prefix = leaf_decor.prefix();
        const auto has_newline = prefix && prefix->as_str().unwrap_or(Str{}).contains('\n');
        if (has_newline)
        {
            leaf_decor.encode_prefix(out, KEY_PATH_DECOR.prefix);
        }

        table.decor().encode_prefix(out, default_prefix);
        out.push_str(ref.is_array ? "[[" : "[");
        encode_key_path(out, ref.path, KEY_PATH_DECOR, has_newline ? EMPTY : leaf_decor);
        out.push_str(ref.is_array ? "]]" : "]");
        table.decor().encode_suffix(out, TABLE_DECOR.suffix);
        out.push_str("\n");
    }
    encode_body(out, table);
}

}  // namespace

}  // namespace detail

void Array::encode(String& out, Str default_prefix, Str default_suffix) const
{
    using namespace detail;
    m_decor.encode_prefix(out, default_prefix);
    out.push_str("[");
    auto is_first = true;
    for (auto iter = this->iter(); const auto val = iter.next();)
    {
        const auto decor = is_first ? LEADING_VALUE_DECOR : VALUE_DECOR;
        out.push_str(is_first ? "" : ",");
        is_first = false;
        val->encode(out, decor.prefix, decor.suffix);
    }
    if (m_trailing_comma && !this->is_empty())
    {
        out.push_str(",");
    }
    m_trailing.encode_with_default(out, "");
    out.push_str("]");
    m_decor.encode_suffix(out, default_suffix);
}

void InlineTable::encode(String& out, Str default_prefix, Str default_suffix) const
{
    using namespace detail;
    m_decor.encode_prefix(out, default_prefix);
    out.push_str("{");

    auto len = usize{0};
    detail::for_each_value(*this, [&](const KeyPath&, const Value&) { ++len; });
    auto idx = usize{0};
    detail::for_each_value(*this,
        [&](const KeyPath& path, const Value& val)
        {
            out.push_str(idx == 0 ? "" : ",");
            const auto decor = ++idx == len ? TRAILING_VALUE_DECOR : VALUE_DECOR;
            encode_key_path(out, path, INLINE_KEY_DECOR, (*path.last())->leaf_decor());
            out.push_str("=");
            val.encode(out, decor.prefix, decor.suffix);
        });
    if (m_trailing_comma && !this->is_empty())
    {
        out.push_str(",");
    }

    m_trailing.encode_with_default(out, "");
    out.push_str("}");
    m_decor.encode_suffix(out, default_suffix);
}

void Table::encode(String& out) const
{
    detail::encode_body(out, *this);
}

auto DocumentMut::to_string() const -> String
{
    using namespace detail;
    const auto& root = this->as_table();
    auto tables = Vec<TableRef>{};
    auto path = KeyPath{};
    auto last_position = isize{0};
    collect_tables(root, path, false, last_position, tables);
    collections::detail::sort_by(tables,
        [](const TableRef& b, const TableRef& a) -> bool
        {
            // the root is always the first one
            if (a.path.is_empty() || b.path.is_empty())
            {
                return b.path.is_empty() && !a.path.is_empty();
            }
            return b.position < a.position;
        });

    auto out = String::with_capacity(128);
    root.decor().encode_prefix(out, "");
    auto is_first = true;
    for (const auto& table : tables)
    {
        encode_table(out, table, is_first);
    }
    root.decor().encode_suffix(out, "");
    m_trailing.encode_with_default(out, "");
    return out;
}

}  // namespace ib::toml_edit
