// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/raw_string.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"
#include "ib/sync/arc.hpp"

namespace ib::toml_edit
{

/// raw TOML text: whitespace, comments, or the way a value is written.
///
/// it is a piece of a buffer that is shared with the rest of the document, so it costs no allocation, and a clone only
/// counts a reference. a piece that is kept, keeps the text of the whole document alive.
///
/// a read-only `Document` has the text, so its pieces are only ranges, see `span`
class RawString
{
    static constexpr usize EMPTY = ~usize{0};

    // none for an empty string, and for a range
    Arc<String> m_buf{};
    usize m_start = EMPTY;
    usize m_end = EMPTY;

public:
    RawString() = default;
    RawString(const char* s) : RawString{Str{s}} {}
    RawString(Str s);
    RawString(String s);

    static auto with_span(Range<usize> span) -> RawString;

    /// none for a piece of a read-only `Document`
    auto as_str() const -> Option<Str>;

    /// where it is in a read-only `Document`
    auto span() const -> Option<Range<usize>>;

    auto clone() const -> RawString;

    auto operator==(const RawString& other) const -> bool;

    // trait: fmt::Debug
    void fmt(auto& f) const
    {
        const auto text = this->as_str();
        const auto range = this->span();
        if (range)
        {
            f.write_fmt("{}..{}", range->m_start, range->m_end);
        }
        else
        {
            f.write_str(text->is_empty() ? Str{"empty"} : *text);
        }
    }

public:
    /// turns a range into the text that is there
    void despan(const Arc<String>& input);

    /// appends the text without its carriage returns, or `default_text` for a range
    void encode_with_default(String& out, Str default_text) const;

private:
    auto is_empty() const -> bool { return m_start == EMPTY; }

    auto is_span() const -> bool { return m_buf.as_ptr() == nullptr && !this->is_empty(); }
};

}  // namespace ib::toml_edit
