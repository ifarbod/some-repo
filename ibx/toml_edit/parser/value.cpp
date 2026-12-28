// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/parser/value.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/parser/parser.hpp"

namespace ib::toml_edit::parser
{

namespace
{

template <typename T>
auto formatted(T val, Span span) -> Value
{
    auto res = Formatted<T>{mem::move(val)};
    res.set_repr_unchecked(Repr::new_unchecked(parser::to_raw(span)));
    return Value{mem::move(res)};
}

/// `inf`, not a number that is too large
auto is_infinity_literal(Str s) -> bool
{
    for (const auto c : s.as_bytes())
    {
        if (c >= '0' && c <= '9')
        {
            return false;
        }
    }
    return true;
}

}  // namespace

auto value(Input& input) -> Value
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
    return formatted(i64{0}, Span{0, 0});
}

auto on_scalar(const Event& event, Input& input) -> Value
{
    const auto span = event.span();
    auto decoded = CowStr{};
    const auto kind = input.source().get(event)->decode_scalar(decoded, input.errors());
    switch (kind.kind)
    {
        case toml_parser::ScalarKind::String:
            return formatted(mem::move(decoded).into_owned(), span);
        case toml_parser::ScalarKind::Boolean:
            return formatted(kind.boolean, span);
        case toml_parser::ScalarKind::DateTime:
        {
            auto val = Datetime::from_str(decoded.as_str());
            if (val.is_err())
            {
                input.report_error(ParseError{string::format("{}", val.unwrap_err_unchecked())}.with_unexpected(span));
                return formatted(Datetime{}, span);
            }
            return formatted(val.unwrap_unchecked(), span);
        }
        case toml_parser::ScalarKind::Float:
        {
            const auto val = flt::parse<f64>(decoded.as_str());
            if (!val)
            {
                input.report_error(ParseError{kind.invalid_description()}.with_unexpected(span));
                return formatted(f64{__builtin_nan("")}, span);
            }
            if (__builtin_isinf(*val) && !is_infinity_literal(decoded.as_str()))
            {
                input.report_error(ParseError{"floating-point number overflowed"}.with_unexpected(span));
            }
            return formatted(f64{*val}, span);
        }
        case toml_parser::ScalarKind::Integer:
        {
            // the decoder has validated it, only an overflow is left
            const auto val = str::from_str_radix(decoded.as_str(), toml_parser::value(kind.radix));
            if (!val)
            {
                input.report_error(ParseError{"integer number overflowed"}.with_unexpected(span));
            }
            return formatted(i64{Option<i64>{val}.unwrap_or(num::Int<i64>::MAX)}, span);
        }
    }
    __builtin_unreachable();
}

}  // namespace ib::toml_edit::parser
