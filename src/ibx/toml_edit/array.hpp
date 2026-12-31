// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/array.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_edit/repr.hpp"

namespace ib::toml_edit
{

class Item;
class Value;

namespace detail
{
struct Access;
}  // namespace detail

/// an array of values: `[1, 2, 3]`
class Array
{
    friend struct detail::Access;

    // what is in front of the `]`, behind the last comma
    RawString m_trailing;
    bool m_trailing_comma = false;
    Decor m_decor;
    Option<Range<usize>> m_span;
    // they are all values
    Vec<Item> m_values;

public:
    struct Iter : iter::Iterator<const Value&>
    {
        const toml_edit::Item* m_ptr;
        const toml_edit::Item* m_end;

        Iter(const toml_edit::Item* ptr, const toml_edit::Item* end) : m_ptr{ptr}, m_end{end} {}

        auto len() const -> usize;
        auto next() -> Option<const Value&>;
    };

    struct IterMut : iter::Iterator<Value&>
    {
        toml_edit::Item* m_ptr;
        toml_edit::Item* m_end;

        IterMut(toml_edit::Item* ptr, toml_edit::Item* end) : m_ptr{ptr}, m_end{end} {}

        auto len() const -> usize;
        auto next() -> Option<Value&>;
    };

public:
    Array();
    ~Array();
    Array(Array&& other);
    Array& operator=(Array&& other);

    /// an array of everything that a range has, which has to convert to `Value`
    static auto from_iter(auto&& vals) -> Array
    {
        auto res = Array{};
        for (auto&& val : vals)
        {
            res.push(static_cast<decltype(val)>(val));
        }
        return res;
    }

    static auto of(auto&&... vals) -> Array
    {
        auto res = Array{};
        (res.push(static_cast<decltype(vals)>(vals)), ...);
        return res;
    }

    auto clone() const -> Array;

public:
    /// puts all the values on one line, separated by a comma and a space
    void fmt();

    auto trailing_comma() const -> bool { return m_trailing_comma; }

    void set_trailing_comma(bool yes) { m_trailing_comma = yes; }

    auto trailing() const IB_LIFETIMEBOUND -> const RawString& { return m_trailing; }

    void set_trailing(RawString trailing) { m_trailing = mem::move(trailing); }

    auto decor() const IB_LIFETIMEBOUND -> const Decor& { return m_decor; }

    auto decor_mut() IB_LIFETIMEBOUND -> Decor& { return m_decor; }

    /// where it is in a read-only `Document`
    auto span() const -> Option<Range<usize>> { return m_span; }

public:
    auto iter() const -> Iter;
    auto iter_mut() -> IterMut;

    auto len() const -> usize;
    auto is_empty() const -> bool;
    void clear();

    auto get(usize idx) const -> Option<const Value&>;
    auto get_mut(usize idx) -> Option<Value&>;

    /// appends a value, that keeps its decor. it gets a default one if it has none
    void push(Value val);

    void insert(usize idx, Value val);

    /// replaces a value, the new one takes over its decor
    auto replace(usize idx, Value val) -> Value;

    /// replaces a value, the new one keeps its own decor
    auto replace_formatted(usize idx, Value val) -> Value;

    auto remove(usize idx) -> Value;

    /// keeps the values for which `f(const Value&)` is true
    void retain(auto&& f);

    /// stable sort, `f(const Value&, const Value&)` returns a negative number if the first one is less
    void sort_by(auto&& f);

    /// stable sort by what `f(const Value&)` returns
    void sort_by_key(auto&& f)
    {
        this->sort_by(
            [&](const auto& a, const auto& b) -> i32
            {
                const auto x = f(a);
                const auto y = f(b);
                return x < y ? -1 : (y < x ? 1 : 0);
            });
    }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        auto out = String{};
        this->encode(out, "", "");
        f.write_str(out.as_str());
    }

public:
    void despan(const Arc<String>& input);
    void encode(String& out, Str default_prefix, Str default_suffix) const;
};

}  // namespace ib::toml_edit
