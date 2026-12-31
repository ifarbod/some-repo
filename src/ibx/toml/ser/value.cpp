// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/ser/value/array.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/ser/value.hpp"

namespace ib::toml::ser
{

void ValueSerializer::SerializeSeq::next()
{
    auto& dst = m_ser.m_dst;
    if (!m_ser.m_style.multiline_array)
    {
        dst.push_str(m_len == 0 ? "" : ", ");
    }
    else if (m_len != 0)
    {
        if (m_len == 1)
        {
            // only now it is known that the first one needs a line
            const auto first = String::from(dst.as_str()[{m_start, dst.len()}]);
            dst.truncate(m_start);
            dst.push_str("\n    ");
            dst.push_str(first.as_str());
        }
        dst.push_str(",\n    ");
    }
    ++m_len;
}

}  // namespace ib::toml::ser
