// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/parser/{dearray,detable,devalue}.rs to the ib standard library (no
// STL). See docs/THIRD_PARTY.md.

#include "toml/de/parser/devalue.hpp"

#include "toml/de/parser/parser.hpp"

namespace ib::toml::de
{

// MARK: DeArray

void DeArray::push(Spanned<DeValue> val)
{
    m_items.push(mem::move(val));
}

auto DeArray::get(usize idx) const -> Option<const Spanned<DeValue>&>
{
    return idx < m_items.len() ? Option<const Spanned<DeValue>&>{m_items[idx]} : Option<const Spanned<DeValue>&>{};
}

auto DeArray::get_mut(usize idx) -> Option<Spanned<DeValue>&>
{
    return idx < m_items.len() ? Option<Spanned<DeValue>&>{m_items[idx]} : Option<Spanned<DeValue>&>{};
}

auto DeArray::operator[](usize idx) const -> const Spanned<DeValue>&
{
    return m_items[idx];
}

auto DeArray::as_slice() const -> Slice<const Spanned<DeValue>>
{
    return m_items.as_slice();
}

auto DeArray::as_mut_slice() -> Slice<Spanned<DeValue>>
{
    return m_items.as_mut_slice();
}

auto DeArray::begin() const -> const Spanned<DeValue>*
{
    return m_items.as_ptr();
}

auto DeArray::end() const -> const Spanned<DeValue>*
{
    return m_items.as_ptr() + m_items.len();
}

auto DeArray::clone() const -> DeArray
{
    auto res = DeArray{};
    res.m_items = m_items.clone();
    res.m_is_array_of_tables = m_is_array_of_tables;
    return res;
}

// MARK: DeTable

auto parse_table(Str input, const ParseOptions& opts) -> Result<Spanned<DeTable>, Error>
{
    auto sink = toml_parser::DiagnosticSink{toml_parser::Source{input}, true};
    auto res = parser::parse_document(toml_parser::Source{input}, sink, opts);
    if (!sink.errors().is_empty())
    {
        return mem::move(sink.errors()[0]);
    }
    return res;
}

auto parse_table_recoverable(Str input, const ParseOptions& opts) -> RecoveredTable
{
    auto sink = toml_parser::DiagnosticSink{toml_parser::Source{input}, false};
    auto res = parser::parse_document(toml_parser::Source{input}, sink, opts);
    return {mem::move(res), mem::move(sink.errors())};
}

void make_owned(DeTable& table)
{
    toml::detail::Access::each_mut(table,
        [](Spanned<DeString>& key, Spanned<DeValue>& val)
        {
            auto owned = mem::move(*key).into_owned();
            *key = DeString{mem::move(owned)};
            val->make_owned();
        });
}

// MARK: DeInteger, DeFloat

auto DeInteger::to_int() const -> Option<serde::Int>
{
    const auto text = m_inn.as_str();
    auto res = serde::Int{};
    auto pos = usize{0};
    if (text.starts_with('-') || text.starts_with('+'))
    {
        res.neg = text[0] == '-';
        pos = 1;
    }
    if (pos == text.len())
    {
        return {};
    }

    constexpr auto BITS = u32(sizeof(res.abs) * 8);
    const auto bits_of_radix = m_radix == 2 ? 1U : (m_radix == 8 ? 3U : 4U);
    for (; pos < text.len(); ++pos)
    {
        const auto c = u8(text[pos]);
        // anything else is not a digit in any radix
        const auto digit =
            chr::is_number(char(c)) ? u32(c - '0') : (chr::is_alpha(char(c)) ? u32((c | 0x20) - 'a') + 10U : 0xFFU);
        if (digit >= m_radix)
        {
            return {};
        }
        // a multiplication by 10 is two shifts and an addition, which finds an overflow without a division
        const auto is_dec = m_radix == 10;
        const auto shift = is_dec ? 3U : bits_of_radix;
        if (res.abs >> (BITS - shift) != 0)
        {
            return {};
        }
        const auto shifted = serde::u128(res.abs << shift);
        const auto tens = serde::u128(shifted + (is_dec ? res.abs << 1 : 0));
        const auto next = serde::u128(tens + digit);
        if (tens < shifted || next < tens)
        {
            return {};
        }
        res.abs = next;
    }

    // the range of the largest signed integer
    if (res.neg && res.abs > serde::u128{1} << (BITS - 1))
    {
        return {};
    }
    res.neg = res.neg && res.abs != 0;
    return res;
}

auto DeFloat::to_f64() const -> Option<f64>
{
    const auto text = m_inn.as_str();
    const auto res = flt::parse<f64>(text);
    if (!res || (__builtin_isinf(*res) && !text.contains("inf")))
    {
        return {};
    }
    return f64{*res};
}

// MARK: DeValue

DeValue::~DeValue() = default;
DeValue::DeValue(DeValue&& other) = default;
DeValue& DeValue::operator=(DeValue&& other) = default;

auto DeValue::parse(Str input, const ParseOptions& opts) -> Result<Spanned<DeValue>, Error>
{
    auto sink = toml_parser::DiagnosticSink{toml_parser::Source{input}, true};
    auto res = parser::parse_value(toml_parser::Source{input}, sink, opts);
    if (!sink.errors().is_empty())
    {
        return mem::move(sink.errors()[0]);
    }
    return res;
}

auto DeValue::parse_recoverable(Str input, const ParseOptions& opts) -> Recovered
{
    auto sink = toml_parser::DiagnosticSink{toml_parser::Source{input}, false};
    auto res = parser::parse_value(toml_parser::Source{input}, sink, opts);
    return {mem::move(res), mem::move(sink.errors())};
}

void DeValue::make_owned()
{
    if (auto text = m_inn.as_mut<DeString>())
    {
        auto owned = mem::move(*text).into_owned();
        *text = DeString{mem::move(owned)};
    }
    else if (auto integer = m_inn.as_mut<DeInteger>())
    {
        integer->make_owned();
    }
    else if (auto floating = m_inn.as_mut<DeFloat>())
    {
        floating->make_owned();
    }
    else if (auto array = m_inn.as_mut<DeArray>())
    {
        for (auto& item : array->as_mut_slice())
        {
            item->make_owned();
        }
    }
    else if (auto table = m_inn.as_mut<DeTable>())
    {
        de::make_owned(*table);
    }
}

auto DeValue::clone() const -> DeValue
{
    auto res = DeValue{};
    m_inn.map([&](const auto& val) { res = DeValue{collections::detail::clone(val)}; });
    return res;
}

auto DeValue::type_str() const -> Str
{
    switch (this->kind())
    {
        case Kind::String:
            return "string";
        case Kind::Integer:
            return "integer";
        case Kind::Float:
            return "float";
        case Kind::Boolean:
            return "boolean";
        case Kind::Datetime:
            return "datetime";
        case Kind::Array:
            return "array";
        case Kind::Table:
            break;
    }
    return "table";
}

auto DeValue::as_bool() const -> Option<bool>
{
    const auto val = m_inn.as<bool>();
    return val ? Option<bool>{*val} : Option<bool>{};
}

auto DeValue::as_str() const -> Option<Str>
{
    const auto val = m_inn.as<DeString>();
    return val ? Option<Str>{val->as_str()} : Option<Str>{};
}

auto DeValue::as_borrowed_str() const -> Option<Str>
{
    const auto val = m_inn.as<DeString>();
    return val && val->is_borrowed() ? Option<Str>{val->as_str()} : Option<Str>{};
}

auto DeValue::get(Str key) const -> Option<const Spanned<DeValue>&>
{
    const auto table = this->as_table();
    return table ? table->get(key) : Option<const Spanned<DeValue>&>{};
}

auto DeValue::get_index(usize idx) const -> Option<const Spanned<DeValue>&>
{
    const auto array = this->as_array();
    return array ? array->get(idx) : Option<const Spanned<DeValue>&>{};
}

auto DeValue::found(Option<const Spanned<DeValue>&> val) -> const Spanned<DeValue>&
{
    ib::assert_(val.is_some(), "DeValue: index not found");
    return *val;
}

}  // namespace ib::toml::de
