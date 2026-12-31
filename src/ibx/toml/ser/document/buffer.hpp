// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/ser/document/buffer.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/collections.hpp"
#include "toml/ser/style.hpp"

namespace ib::toml::ser
{

namespace detail
{

/// a table of the document that is written
struct DocTable
{
    static constexpr usize NOT_SET = ~usize{0};

    String encoded_key{};
    usize pos = 0;
    // set when the first child starts. what is added to the table later belongs there
    usize insert_at = NOT_SET;
    bool is_started = false;
    bool is_array = false;
};

}  // namespace detail

/// the output of a `Serializer`. the values of a table are in front of the tables in it, in any order that they are
/// serialized in
class Buffer
{
    using DocTable = detail::DocTable;

    /// what belongs to an earlier position of the output. an implicit parent can have the position of its child
    struct Insertion
    {
        usize offset;
        usize pos;

    public:
        auto operator==(const Insertion& other) const -> bool { return offset == other.offset && pos == other.pos; }

        auto operator<(const Insertion& other) const -> bool
        {
            return offset != other.offset ? offset < other.offset : pos < other.pos;
        }
    };

    String m_output{};
    collections::BTreeMap<Insertion, String> m_insertions{};
    usize m_next_pos = 0;

public:
    void clear();

    /// the document
    auto to_string() const -> String;

    // trait: fmt::Display
    void fmt(auto& f) const { f.write_str(this->to_string().as_str()); }

public:
    // for the serializer, the keys are encoded

    auto root_table() -> DocTable { return this->new_table(String{}); }

    auto child_table(DocTable& parent, Str key) -> DocTable { return this->new_table(this->child_key(parent, key)); }

    /// the path of a child
    auto child_key(DocTable& parent, Str key) -> String;

    auto element_table(Str encoded_key) -> DocTable;

    /// where the values of the table go. its header is written now
    auto ensure_body(DocTable& table) -> String&;

    /// the table is complete
    void push(DocTable& table);

private:
    auto new_table(String encoded_key) -> DocTable;
};

}  // namespace ib::toml::ser
