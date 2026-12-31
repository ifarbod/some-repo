// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "toml_edit.hpp"
#include "toml_parser/rust_debug.hpp"

/// what Rust's `{:#?}` prints for the types of toml_edit, for the snapshots of the upstream tests
namespace ib::toml_edit
{

using toml_parser::rust_debug::Printer;

inline void print_debug(Printer& p, const RawString& val)
{
    if (const auto span = val.span())
    {
        p.print(*span);
    }
    else if (val.as_str()->is_empty())
    {
        p.name("empty");
    }
    else
    {
        p.print(*val.as_str());
    }
}

inline void print_debug(Printer& p, const Repr& val)
{
    print_debug(p, val.as_raw());
}

inline void print_debug(Printer& p, const Decor& val)
{
    p.name("Decor");
    p.group(" {", "}",
        [&]
        {
            val.prefix() ? p.field("prefix", *val.prefix()) : p.field("prefix", Str{"default"});
            val.suffix() ? p.field("suffix", *val.suffix()) : p.field("suffix", Str{"default"});
        });
}

inline void print_debug(Printer& p, const Key& val)
{
    p.name("Key");
    p.group(" {", "}",
        [&]
        {
            p.field("key", val.get());
            p.field("repr", val.as_repr());
            p.field("leaf_decor", val.leaf_decor());
            p.field("dotted_decor", val.dotted_decor());
        });
}

template <typename T>
void print_debug(Printer& p, const Formatted<T>& val)
{
    p.name("Formatted");
    p.group(" {", "}",
        [&]
        {
            if constexpr (trait::same_<T, String>)
            {
                p.field("value", val.value().as_str());
            }
            else if constexpr (trait::same_<T, bool>)
            {
                p.field("value", val.value());
            }
            else if constexpr (trait::same_<T, i64>)
            {
                p.field("value", isize(val.value()));
            }
            else
            {
                ib::assert_(false, "print_debug: not used by a snapshot");
            }
            val.as_repr() ? p.field("repr", *val.as_repr()) : p.field("repr", Str{"default"});
            p.field("decor", val.decor());
        });
}

inline void print_debug(Printer& p, const Item& val);

inline void print_debug(Printer& p, const KeyValuePairs& items)
{
    if (items.is_empty())
    {
        return p.name("{}");
    }
    p.group("{", "}",
        [&]
        {
            items.iter().for_each(
                [&](const auto& entry) { p.entry(entry.template get<0>(), entry.template get<1>()); });
        });
}

inline void print_debug(Printer& p, const Array& val)
{
    p.name("Array");
    p.group(" {", "}",
        [&]
        {
            p.field("trailing", val.trailing());
            p.field("trailing_comma", val.trailing_comma());
            p.field("decor", val.decor());
            p.field("span", val.span());
            p.field("values", detail::Access::values(val));
        });
}

inline void print_debug(Printer& p, const InlineTable& val)
{
    p.name("InlineTable");
    p.group(" {", "}",
        [&]
        {
            p.field("trailing", val.trailing());
            p.field("trailing_comma", val.trailing_comma());
            p.field("implicit", val.is_implicit());
            p.field("decor", val.decor());
            p.field("span", val.span());
            p.field("dotted", val.is_dotted());
            p.field("items", detail::Access::items(val));
        });
}

inline void print_debug(Printer& p, const Value& val)
{
    static constexpr const char* NAMES[] = {
        "String", "Integer", "Float", "Boolean", "Datetime", "Array", "InlineTable"};
    p.name(NAMES[usize(val.kind())]);
    p.group("(", ")", [&] { val.visit([&](const auto& x) { p.item(x); }); });
}

inline void print_debug(Printer& p, const Table& val)
{
    p.name("Table");
    p.group(" {", "}",
        [&]
        {
            p.field("decor", val.decor());
            p.field("implicit", val.is_implicit());
            p.field("dotted", val.is_dotted());
            p.field("doc_position", val.position());
            p.field("span", val.span());
            p.field("items", detail::Access::items(val));
        });
}

inline void print_debug(Printer& p, const ArrayOfTables& val)
{
    p.name("ArrayOfTables");
    p.group(" {", "}",
        [&]
        {
            p.field("span", val.span());
            p.field("values", detail::Access::values(val));
        });
}

inline void print_debug(Printer& p, const Item& val)
{
    if (val.is_none())
    {
        return p.name("None");
    }
    static constexpr const char* NAMES[] = {"None", "Value", "Table", "ArrayOfTables"};
    p.name(NAMES[usize(val.kind())]);
    p.group("(", ")",
        [&]
        {
            if (const auto x = val.as_value())
            {
                p.item(*x);
            }
            else if (const auto table = val.as_table())
            {
                p.item(*table);
            }
            else
            {
                p.item(*val.as_array_of_tables());
            }
        });
}

inline void print_debug(Printer& p, const DocumentMut& val)
{
    p.name("DocumentMut");
    p.group(" {", "}",
        [&]
        {
            p.field("root", val.as_item());
            p.field("trailing", val.trailing());
        });
}

}  // namespace ib::toml_edit
