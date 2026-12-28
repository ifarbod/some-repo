// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_writer/src/write.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"

namespace ib::toml_writer
{

/// writes the elements of a TOML document to a sink, which is anything with `write_str(Str)`: a `String`, a
/// `fmt::Buf` over a buffer of the caller, a `fmt::Formatter`.
///
/// a sink that can fail has to keep its error, there is none to return
template <typename W>
class IB_GSL_POINTER TomlWrite
{
    W& m_out;

public:
    explicit TomlWrite(W& out IB_LIFETIMEBOUND) : m_out{out} {}

    void write_str(Str s) { m_out.write_str(s); }

    void open_table_header() { m_out.write_str("["); }

    void close_table_header() { m_out.write_str("]"); }

    void open_array_of_tables_header() { m_out.write_str("[["); }

    void close_array_of_tables_header() { m_out.write_str("]]"); }

    void open_inline_table() { m_out.write_str("{"); }

    void close_inline_table() { m_out.write_str("}"); }

    void open_array() { m_out.write_str("["); }

    void close_array() { m_out.write_str("]"); }

    void key_sep() { m_out.write_str("."); }

    void keyval_sep() { m_out.write_str("="); }

    /// writes an encoded key, see `TomlKeyBuilder` for one that is encoded in another way
    void key(const auto& key);

    /// writes an encoded value, see `TomlStringBuilder` and `TomlIntegerFormat` for one that is encoded in another
    /// way.
    ///
    /// the sign of a nan is kept, for the sake of format preserving editing. it is indeterminate in most cases: discard
    /// it when serializing, or the output is not repeatable
    void value(const auto& value);

    void val_sep() { m_out.write_str(","); }

    void space() { m_out.write_str(" "); }

    void open_comment() { m_out.write_str("#"); }

    void newline() { m_out.write_str("\n"); }
};

}  // namespace ib::toml_writer
