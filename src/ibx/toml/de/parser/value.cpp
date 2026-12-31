// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/parser/value.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/de/parser/parser.hpp"

namespace ib::toml::de::parser
{

auto value(Input& input) -> Spanned<DeValue>
{
    if (const auto event = input.next())
    {
        if (event->kind() == EventKind::InlineTableOpen)
        {
            return parser::on_inline_table(*event, input);
        }
        if (event->kind() == EventKind::ArrayOpen)
        {
            return parser::on_array(*event, input);
        }
        if (event->kind() == EventKind::Scalar)
        {
            return parser::on_scalar(*event, input);
        }
    }
    // there was an error
    return {};
}

auto on_scalar(const Event& event, Input& input) -> Spanned<DeValue>
{
    const auto span = parser::to_range(event.span());
    auto decoded = DeString{};
    const auto kind = input.source().get(event)->decode_scalar(decoded, input.errors());
    switch (kind.kind)
    {
        case toml_parser::ScalarKind::String:
            return {span, DeValue{mem::move(decoded)}};
        case toml_parser::ScalarKind::Boolean:
            return {span, DeValue{kind.boolean}};
        case toml_parser::ScalarKind::DateTime:
        {
            auto val = Datetime::from_str(decoded.as_str());
            if (val.is_err())
            {
                input.report_error(
                    ParseError{string::format("{}", val.unwrap_err_unchecked())}.with_unexpected(event.span()));
                return {span, DeValue{Datetime{}}};
            }
            return {span, DeValue{val.unwrap_unchecked()}};
        }
        // an overflow is an error of the deserializer
        case toml_parser::ScalarKind::Float:
            return {span, DeValue{DeFloat{mem::move(decoded)}}};
        case toml_parser::ScalarKind::Integer:
            break;
    }
    return {span, DeValue{DeInteger{mem::move(decoded), toml_parser::value(kind.radix)}}};
}

}  // namespace ib::toml::de::parser
