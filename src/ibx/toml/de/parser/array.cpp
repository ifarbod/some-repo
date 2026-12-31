// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/parser/array.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/de/parser/parser.hpp"

namespace ib::toml::de::parser
{

auto on_array(const Event& open_event, Input& input) -> Spanned<DeValue>
{
    auto result = DeArray{};
    auto close_span = open_event.span();
    auto val = Option<Spanned<DeValue>>{};
    const auto finish_value = [&]
    {
        if (val)
        {
            result.push(mem::take(val).unwrap());
        }
    };

    while (const auto event = input.next())
    {
        close_span = event->span();
        const auto kind = event->kind();
        if (kind == EventKind::InlineTableOpen)
        {
            val = Option<Spanned<DeValue>>{parser::on_inline_table(*event, input)};
        }
        else if (kind == EventKind::ArrayOpen)
        {
            val = Option<Spanned<DeValue>>{parser::on_array(*event, input)};
        }
        else if (kind == EventKind::Scalar)
        {
            val = Option<Spanned<DeValue>>{parser::on_scalar(*event, input)};
        }
        else if (kind == EventKind::ValueSep)
        {
            finish_value();
        }
        else if (kind == EventKind::ArrayClose)
        {
            finish_value();
            break;
        }
        else if (kind != EventKind::Error && kind != EventKind::Whitespace && kind != EventKind::Comment &&
                 kind != EventKind::Newline)
        {
            break;
        }
    }
    return {Range<usize>{open_event.span().start(), close_span.end()}, DeValue{mem::move(result)}};
}

}  // namespace ib::toml::de::parser
