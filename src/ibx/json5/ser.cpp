// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' src/ser.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "json5/ser.hpp"

#include "json5/char.hpp"

namespace ib::json5
{

using QuoteStyle = Options::QuoteStyle;

static auto is_identifier(Str key) -> bool
{
    for (auto pos = usize{0}; pos < key.len();)
    {
        const auto c = detail::decode(key, pos);
        if (pos == 0 ? !json5::is_json5_identifier_start(c.ch) : !json5::is_json5_identifier(c.ch))
        {
            return false;
        }
        pos += c.len;
    }
    return !key.is_empty();
}

// MARK: Serializer

auto Serializer::with_options(Options options) -> Serializer
{
    auto res = Serializer{};
    res.m_options = options;
    return res;
}

auto Serializer::finish() && -> Result<String>
{
    if (m_error)
    {
        return m_error.unwrap_unchecked();
    }
    return mem::move(m_buf);
}

void Serializer::fail(Error error)
{
    if (!m_error)
    {
        m_error = Option<Error>{mem::move(error)};
    }
}

void Serializer::write(Str text)
{
    if (!m_error)
    {
        m_buf.push_str(text);
    }
}

void Serializer::write_int(serde::Int val)
{
    if (val.abs > ~u64{0})
    {
        // a division of 128 bits would need a function of the runtime
        return this->write(string::format("{}", val).as_str());
    }
    // the digits of an u64 and a sign
    char buf[21];
    auto pos = sizeof(buf);
    auto abs = u64(val.abs);
    do
    {
        buf[--pos] = char('0' + int(abs % 10));
        abs /= 10;
    } while (abs != 0);
    if (val.neg)
    {
        buf[--pos] = '-';
    }
    this->write(Str{buf + pos, sizeof(buf) - pos});
}

void Serializer::write_flt(f32 val)
{
    __builtin_isfinite(val) ? this->write(flt::Shortest{val}.as_str()) : this->write_flt(f64{val});
}

void Serializer::write_flt(f64 val)
{
    if (__builtin_isfinite(val))
    {
        return this->write(flt::Shortest{val}.as_str());
    }
    const auto is_neg = __builtin_bit_cast(u64, val) >> 63 != 0;
    __builtin_isnan(val) ? this->write(is_neg ? "-NaN" : "NaN") : this->write(is_neg ? "-Infinity" : "Infinity");
}

void Serializer::write_line()
{
    if (m_options.indent == 0 || m_error)
    {
        return;
    }
    constexpr auto SPACES = Str{"                                "};
    m_buf.push_str("\n");
    for (auto n = m_depth * m_options.indent; n != 0;)
    {
        const auto len = n < SPACES.len() ? n : SPACES.len();
        m_buf.push_str(SPACES[{0, len}]);
        n -= len;
    }
}

void Serializer::write_quote()
{
    this->write(m_options.quote_style == QuoteStyle::AlwaysSingle ? "'" : "\"");
}

void Serializer::write_key(Str key)
{
    if (m_options.key_style == Options::KeyStyle::Auto && json5::is_identifier(key))
    {
        return this->write(key);
    }
    this->serialize_str(key);
}

void Serializer::open(char bracket)
{
    this->write(Str{&bracket, 1});
    m_depth += 1;
}

void Serializer::next_element(bool is_first)
{
    if (!is_first)
    {
        this->write(",");
    }
    this->write_line();
}

void Serializer::colon()
{
    this->write(m_options.indent == 0 ? ":" : ": ");
}

void Serializer::close(char bracket, bool is_empty)
{
    m_depth -= 1;
    if (!is_empty)
    {
        this->write(m_options.trailing_commas ? "," : "");
        this->write_line();
    }
    this->write(Str{&bracket, 1});
}

void Serializer::open_variant(Str variant)
{
    this->open('{');
    this->next_element(true);
    this->write_key(variant);
    this->colon();
}

void Serializer::serialize_char(char32_t val)
{
    u8 buf[4];
    this->serialize_str(Str::from_utf8(chr::encode_utf8(buf, val)));
}

void Serializer::serialize_str(Str val)
{
    if (m_error)
    {
        return;
    }
    const auto is_single = m_options.quote_style == QuoteStyle::Auto
                               ? val.contains('"') && !val.contains('\'')
                               : m_options.quote_style == QuoteStyle::AlwaysSingle;
    const auto delimiter = is_single ? '\'' : '"';
    const auto quote = Str{&delimiter, 1};

    m_buf.reserve(val.len() + 2);
    m_buf.push_str(quote);
    auto start = usize{0};
    for (auto pos = usize{0}; pos < val.len();)
    {
        // only U+2028 and U+2029 are escaped among the ones that are not ASCII, they start with this byte
        const auto c = val.ptr()[pos];
        if (c != delimiter && c != '\\' && c != '\n' && c != '\r' && c != '\xE2')
        {
            pos += 1;
            continue;
        }
        const auto ch = detail::decode(val, pos);
        if (const auto escaped = json5::escape(char32_t(delimiter), ch.ch))
        {
            m_buf.push_str(val[{start, pos}]);
            m_buf.push_str(*escaped);
            start = pos + ch.len;
        }
        pos += ch.len;
    }
    m_buf.push_str(val[{start, val.len()}]);
    m_buf.push_str(quote);
}

void Serializer::serialize_bytes(Slice<const u8> val)
{
    constexpr auto DIGITS = Str{"0123456789abcdef"};
    this->write_quote();
    for (const auto b : val)
    {
        const char digits[] = {DIGITS[b >> 4], DIGITS[b & 15]};
        this->write(Str{digits, 2});
    }
    this->write_quote();
}

auto Serializer::serialize_seq() -> SerializeSeq
{
    return SerializeSeq{*this, false};
}

auto Serializer::serialize_obj() -> SerializeObj
{
    return SerializeObj{*this, false};
}

auto Serializer::serialize_tuple_variant(Str variant) -> SerializeSeq
{
    this->open_variant(variant);
    return SerializeSeq{*this, true};
}

auto Serializer::serialize_struct_variant(Str variant) -> SerializeObj
{
    this->open_variant(variant);
    return SerializeObj{*this, true};
}

// MARK: arrays and objects

Serializer::SerializeSeq::SerializeSeq(Serializer& ser, bool is_variant) : m_ser{ser}, m_is_variant{is_variant}
{
    m_ser.open('[');
}

Serializer::SerializeSeq::~SerializeSeq()
{
    m_ser.close(']', m_is_empty);
    if (m_is_variant)
    {
        m_ser.close('}', false);
    }
}

Serializer::SerializeObj::SerializeObj(Serializer& ser, bool is_variant) : m_ser{ser}, m_is_variant{is_variant}
{
    m_ser.open('{');
}

Serializer::SerializeObj::~SerializeObj()
{
    m_ser.close('}', m_is_empty);
    if (m_is_variant)
    {
        m_ser.close('}', false);
    }
}

// MARK: MapKey

void Serializer::MapKey::serialize_bool(bool val)
{
    m_ser.write_key(val ? "true" : "false");
}

void Serializer::MapKey::serialize_char(char32_t val)
{
    u8 buf[4];
    m_ser.write_key(Str::from_utf8(chr::encode_utf8(buf, val)));
}

void Serializer::MapKey::serialize_unit()
{
    m_ser.write_key("null");
}

auto Serializer::MapKey::fail() -> Invalid
{
    m_ser.fail(Error::new_(ErrorCode::InvalidKey));
    return {};
}

}  // namespace ib::json5
