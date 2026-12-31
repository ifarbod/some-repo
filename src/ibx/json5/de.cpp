// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from json5-rs' src/de.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "json5/de.hpp"

#include "json5/char.hpp"

namespace ib::json5
{

static constexpr u32 NOT_A_DIGIT = 16;

static constexpr auto hex_digit(char32_t c) -> u32
{
    if (U'0' <= c && c <= U'9')
    {
        return c - U'0';
    }
    const auto lower = c | 0x20;
    return U'a' <= lower && lower <= U'f' ? lower - U'a' + 10 : NOT_A_DIGIT;
}

static constexpr auto is_digit(char32_t c) -> bool
{
    return U'0' <= c && c <= U'9';
}

namespace detail
{

auto Wide::push_digit(u32 radix, u32 digit) -> bool
{
    constexpr auto LOW = u64{0xFFFF'FFFF};
    u64 limbs[4] = {lo & LOW, lo >> 32, hi & LOW, hi >> 32};
    auto carry = u64{digit};
    for (auto& limb : limbs)
    {
        carry += limb * radix;
        limb = carry & LOW;
        carry >>= 32;
    }
    lo = limbs[1] << 32 | limbs[0];
    hi = limbs[3] << 32 | limbs[2];
    return carry == 0;
}

template <trait::flt_ T>
auto Wide::to_flt() const -> T
{
    if ((hi | lo) == 0)
    {
        return T(0);
    }
    // rounded here, to the bits that a float has: the conversion of 64 bits to a `f32` rounds twice on some machines
    constexpr auto DROP = sizeof(T) == 4 ? 64 - 24 : 64 - 53;
    constexpr auto HALF = u64{1} << (DROP - 1);
    auto upper = hi;
    auto rest = lo;
    auto exp = 64;
    for (; upper >> 63 == 0; --exp)
    {
        upper = upper << 1 | rest >> 63;
        rest <<= 1;
    }
    const auto below = upper & (2 * HALF - 1);
    auto mant = upper >> DROP;
    if (below > HALF || (below == HALF && (rest != 0 || mant % 2 != 0)))
    {
        mant += 1;
    }

    auto res = T(mant);
    for (exp += DROP; exp > 0; --exp)
    {
        res *= T(2);
    }
    for (; exp < 0; ++exp)
    {
        res /= T(2);
    }
    return res;
}

template auto Wide::to_flt() const -> f32;
template auto Wide::to_flt() const -> f64;

void Wide::fmt(fmt::Formatter& f) const
{
    constexpr auto LOW = u64{0xFFFF'FFFF};
    char buf[40];
    auto pos = sizeof(buf);
    u64 limbs[4] = {hi >> 32, hi & LOW, lo >> 32, lo & LOW};
    do
    {
        auto rem = u64{0};
        for (auto& limb : limbs)
        {
            const auto cur = rem << 32 | limb;
            limb = cur / 10;
            rem = cur % 10;
        }
        buf[--pos] = char('0' + rem);
    } while ((limbs[0] | limbs[1] | limbs[2] | limbs[3]) != 0);
    f.write_str(Str{buf + pos, sizeof(buf) - pos});
}

auto Number::is_small() const -> bool
{
    return kind != Kind::Float && abs.hi == 0 && (kind == Kind::Unsigned || abs.lo <= u64{1} << 63);
}

auto Number::to_content() const -> Content
{
    return this->is_small() ? Content::from_int({abs.lo, this->is_neg()}) : Content::from_float(this->to_flt<f64>());
}

template <trait::flt_ T>
auto Number::to_flt() const -> T
{
    switch (kind)
    {
        case Kind::Unsigned:
            return abs.to_flt<T>();
        case Kind::Negative:
            return -abs.to_flt<T>();
        case Kind::Float:
            break;
    }
    return T(flt);
}

template auto Number::to_flt() const -> f32;
template auto Number::to_flt() const -> f64;

auto Number::int_error(Str name) const -> String
{
    if (kind == Kind::Float)
    {
        return serde::invalid_type(serde::Unexpected::floating(flt).as_str(), name);
    }
    const auto sign = Str{this->is_neg() ? "-" : ""};
    if (this->is_small())
    {
        return serde::invalid_value(string::format("integer `{}{}`", sign, abs).as_str(), name);
    }
    const auto wide = Str{this->is_neg() ? "i128" : "u128"};
    if (name == "i128" || name == "u128")
    {
        return serde::invalid_value(wide, name);
    }
    return serde::invalid_type(string::format("integer `{}{}` as {}", sign, abs, wide).as_str(), name);
}

}  // namespace detail

// MARK: errors

auto Deserializer::err_at(usize offset, ErrorCode code) const -> Error
{
    return Error::new_at(Position::from_offset(offset, m_input), code);
}

auto Deserializer::custom_err_at(usize offset, String msg) const -> Error
{
    return Error::custom_at(Position::from_offset(offset, m_input), mem::move(msg));
}

auto Deserializer::with_position(Error error, usize offset) const -> Error
{
    return error.position() ? mem::move(error) : mem::move(error).with_position(Position::from_offset(offset, m_input));
}

// MARK: the parser

auto Deserializer::peek() const -> char32_t
{
    if (m_pos == m_input.len())
    {
        return END;
    }
    const auto head = u8(m_input.ptr()[m_pos]);
    return head < 0x80 ? char32_t{head} : detail::decode(m_input, m_pos).ch;
}

auto Deserializer::next() -> char32_t
{
    if (m_pos == m_input.len())
    {
        return END;
    }
    const auto res = detail::decode(m_input, m_pos);
    m_pos += res.len;
    return res.ch;
}

void Deserializer::advance_if(char32_t c)
{
    if (this->peek() == c)
    {
        this->next();
    }
}

auto Deserializer::expect_char(char expected, ErrorCode eof, ErrorCode unexpected) -> Result<usize>
{
    const auto offset = m_pos;
    const auto c = this->next();
    if (c == END)
    {
        return Error::new_(eof);
    }
    if (c != char32_t(expected))
    {
        return this->err_at(offset, unexpected);
    }
    return usize{offset};
}

auto Deserializer::expect_str(Str expected, ErrorCode eof, ErrorCode unexpected) -> Result<>
{
    for (auto i = usize{0}; i < expected.len(); ++i)
    {
        _TRY(this->expect_char(expected[i], eof, unexpected));
    }
    return result::Ok{};
}

auto Deserializer::expect_collection_end(char close, ErrorCode eof, ErrorCode unexpected) -> Result<>
{
    _TRY(this->skip_whitespace());
    const auto offset = m_pos;
    const auto c = this->next();
    if (c == END)
    {
        return Error::new_(eof);
    }
    if (c == char32_t(close))
    {
        return result::Ok{};
    }
    if (c != U',')
    {
        return this->err_at(offset, unexpected);
    }
    _TRY(this->skip_whitespace());
    _TRY(this->expect_char(close, eof, unexpected));
    return result::Ok{};
}

auto Deserializer::next_element(bool is_first, char close, ErrorCode eof) -> Result<bool>
{
    _TRY(this->skip_whitespace());
    if (!is_first && this->peek() != char32_t(close))
    {
        _TRY(this->expect_char(',', eof, ErrorCode::ExpectedComma));
        _TRY(this->skip_whitespace());
    }
    if (this->peek() == char32_t(close))
    {
        m_pos += 1;
        return false;
    }
    return true;
}

// https://spec.json5.org/#white-space
auto Deserializer::skip_whitespace() -> Result<>
{
    while (m_pos < m_input.len())
    {
        const auto c = detail::decode(m_input, m_pos);
        if (json5::is_json5_whitespace(c.ch))
        {
            m_pos += c.len;
        }
        else if (c.ch == U'/')
        {
            m_pos += 1;
            _TRY(this->skip_comment());
        }
        else
        {
            break;
        }
    }
    return result::Ok{};
}

// https://spec.json5.org/#comments
auto Deserializer::skip_comment() -> Result<>
{
    const auto offset = m_pos;
    switch (this->next())
    {
        case END:
            return Error::new_(ErrorCode::EofParsingComment);
        case U'/':
            while (true)
            {
                const auto c = this->next();
                if (c == END || json5::is_json5_line_terminator(c))
                {
                    return result::Ok{};
                }
            }
        case U'*':
            for (; m_pos < m_input.len(); ++m_pos)
            {
                if (m_input[m_pos] == '*' && m_input[m_pos + 1] == '/')
                {
                    m_pos += 2;
                    return result::Ok{};
                }
            }
            return Error::new_(ErrorCode::EofParsingComment);
        default:
            return this->err_at(offset, ErrorCode::ExpectedComment);
    }
}

auto Deserializer::parse_null() -> Result<>
{
    _TRY(this->skip_whitespace());
    return this->expect_str("null", ErrorCode::EofParsingNull, ErrorCode::ExpectedNull);
}

auto Deserializer::parse_none() -> Result<Option<usize>>
{
    _TRY(this->skip_whitespace());
    const auto c = this->peek();
    if (c == END)
    {
        return Error::new_(ErrorCode::EofParsingValue);
    }
    if (c != U'n')
    {
        return Option<usize>{m_pos};
    }
    _TRY(this->parse_null());
    return Option<usize>{};
}

auto Deserializer::parse_bool() -> Result<bool>
{
    _TRY(this->skip_whitespace());
    const auto offset = m_pos;
    switch (this->next())
    {
        case END:
            return Error::new_(ErrorCode::EofParsingBool);
        case U't':
            _TRY(this->expect_str("rue", ErrorCode::EofParsingBool, ErrorCode::ExpectedBool));
            return true;
        case U'f':
            _TRY(this->expect_str("alse", ErrorCode::EofParsingBool, ErrorCode::ExpectedBool));
            return false;
        default:
            return this->err_at(offset, ErrorCode::ExpectedBool);
    }
}

static auto float_from(u64 bits, bool neg) -> detail::Number
{
    const auto all = bits | (neg ? u64{1} << 63 : 0);
    return detail::Number::from_float(__builtin_bit_cast(f64, all));
}

// https://spec.json5.org/#numbers
auto Deserializer::parse_number() -> Result<At<Number>>
{
    constexpr auto EOF_CODE = ErrorCode::EofParsingNumber;
    constexpr auto NAN_BITS = u64{0x7FF8'0000'0000'0000};
    constexpr auto INF_BITS = u64{0x7FF0'0000'0000'0000};

    _TRY(this->skip_whitespace());
    const auto start = m_pos;
    const auto sign = this->peek();
    const auto neg = sign == U'-';
    m_pos += neg || sign == U'+' ? 1 : 0;

    const auto offset = m_pos;
    const auto c = this->next();
    if (c == END)
    {
        return Error::new_(EOF_CODE);
    }
    if (c == U'I')
    {
        _TRY(this->expect_str("nfinity", EOF_CODE, ErrorCode::ExpectedNumber));
        return At<Number>{start, json5::float_from(INF_BITS, neg)};
    }
    if (c == U'N')
    {
        _TRY(this->expect_str("aN", EOF_CODE, ErrorCode::ExpectedNumber));
        return At<Number>{start, json5::float_from(NAN_BITS, neg)};
    }
    if (c == U'0')
    {
        const auto second = this->peek();
        if (second == U'x' || second == U'X')
        {
            m_pos += 1;
            auto res = this->parse_hex_number(neg, start);
            _TRY(res);
            return At<Number>{start, res.unwrap_unchecked()};
        }
        if (json5::is_digit(second))
        {
            return this->err_at(start, ErrorCode::LeadingZero);
        }
        if (second != U'.' && second != U'e' && second != U'E')
        {
            return At<Number>{start, neg ? json5::float_from(0, true) : Number{}};
        }
    }
    else if (c != U'.' && !json5::is_digit(c))
    {
        return this->err_at(offset, ErrorCode::ExpectedNumber);
    }

    m_pos = offset;
    auto res = this->parse_decimal_number(neg, start);
    _TRY(res);
    return At<Number>{start, res.unwrap_unchecked()};
}

/// like `flt::parse`, that has to have a digit in front of the point
static auto parse_float(Str text) -> Option<f64>
{
    const auto sign_len = text[0] == '-' || text[0] == '+' ? usize{1} : usize{0};
    if (text[sign_len] != '.' || !chr::is_number(text[sign_len + 1]))
    {
        return flt::parse<f64>(text);
    }
    auto buf = String::from(text[{0, sign_len}]);
    buf.push('0');
    buf.push_str(text[{sign_len, text.len()}]);
    return flt::parse<f64>(buf.as_str());
}

// takes every char that can be in a number, whether they are one is up to the conversion
auto Deserializer::parse_decimal_number(bool neg, usize start) -> Result<Number>
{
    auto num = Number{neg ? Number::Kind::Negative : Number::Kind::Unsigned, {}, 0};
    auto is_int = true;
    for (; m_pos < m_input.len(); ++m_pos)
    {
        const auto c = m_input.ptr()[m_pos];
        if (json5::is_digit(char32_t(u8(c))))
        {
            is_int = is_int && num.abs.push_digit(10, u32(c - '0'));
        }
        else if (c == '+' || c == '-' || c == '.' || c == 'e' || c == 'E')
        {
            is_int = false;
        }
        else
        {
            break;
        }
    }

    constexpr auto SIGN = u64{1} << 63;
    if (is_int && (!neg || num.abs.hi < SIGN || (num.abs.hi == SIGN && num.abs.lo == 0)))
    {
        return num;
    }
    const auto res = json5::parse_float(m_input[{start, m_pos}]);
    if (!res)
    {
        return this->custom_err_at(start, String::from("invalid float literal"));
    }
    return Number::from_float(*res);
}

auto Deserializer::parse_hex_number(bool neg, usize start) -> Result<Number>
{
    auto num = Number{neg ? Number::Kind::Negative : Number::Kind::Unsigned, {}, 0};
    const auto first = m_pos;
    for (; m_pos < m_input.len(); ++m_pos)
    {
        const auto digit = json5::hex_digit(char32_t(u8(m_input.ptr()[m_pos])));
        if (digit == NOT_A_DIGIT)
        {
            break;
        }
        if (!num.abs.push_digit(16, digit))
        {
            return this->err_at(m_pos, ErrorCode::OverflowParsingNumber);
        }
    }
    if (m_pos == first)
    {
        return m_pos == m_input.len() ? Error::new_(ErrorCode::EofParsingNumber)
                                      : this->err_at(m_pos, ErrorCode::ExpectedNumber);
    }

    if (neg && num.abs.hi == 0 && num.abs.lo == 0)
    {
        // negative zero can only be represented with a float
        return Number::from_float(-0.0);
    }
    constexpr auto SIGN = u64{1} << 63;
    if (neg && num.abs.hi >= SIGN && (num.abs.hi != SIGN || num.abs.lo != 0))
    {
        return this->custom_err_at(start, String::from("number too large to fit in target type"));
    }
    return num;
}

// https://spec.json5.org/#strings
auto Deserializer::parse_string() -> Result<At<Text>>
{
    _TRY(this->skip_whitespace());
    const auto offset = m_pos;
    const auto c = this->next();
    if (c == END)
    {
        return Error::new_(ErrorCode::EofParsingString);
    }
    if (c != U'"' && c != U'\'')
    {
        return this->err_at(offset, ErrorCode::ExpectedString);
    }
    auto res = this->parse_string_characters(char(c));
    _TRY(res);
    return At<Text>{offset, res.unwrap_unchecked()};
}

auto Deserializer::parse_string_characters(char delimiter) -> Result<Text>
{
    auto owned = String{};
    auto is_owned = false;
    // what is in front of it is in `owned`
    auto start = m_pos;
    while (m_pos < m_input.len())
    {
        const auto offset = m_pos;
        const auto c = m_input.ptr()[m_pos++];
        if (c == delimiter)
        {
            const auto rest = m_input[{start, offset}];
            if (!is_owned)
            {
                return Text{rest};
            }
            owned.push_str(rest);
            return Text{mem::move(owned)};
        }
        if (c == '\n' || c == '\r')
        {
            // LineTerminator is forbidden except U+2028 and U+2029 are explicitly allowed
            return this->err_at(offset, ErrorCode::LineTerminatorInString);
        }
        if (c == '\\')
        {
            owned.push_str(m_input[{start, offset}]);
            is_owned = true;
            auto res = this->parse_escape_sequence(offset);
            _TRY(res);
            if (const auto escaped = res.unwrap_unchecked())
            {
                owned.push(*escaped);
            }
            start = m_pos;
        }
    }
    return Error::new_(ErrorCode::EofParsingString);
}

// https://262.ecma-international.org/5.1/#sec-7.8.4
auto Deserializer::parse_escape_sequence(usize offset) -> Result<Option<char32_t>>
{
    const auto c = this->next();
    if (c == END)
    {
        return Error::new_(ErrorCode::EofParsingEscapeSequence);
    }
    if (json5::is_json5_line_terminator(c))
    {
        if (c == U'\r')
        {
            this->advance_if(U'\n');
        }
        return Option<char32_t>{};
    }
    if (U'1' <= c && c <= U'9')
    {
        return this->err_at(offset, ErrorCode::InvalidEscapeSequence);
    }
    switch (c)
    {
        case U'b':
            return Option<char32_t>{U'\b'};
        case U't':
            return Option<char32_t>{U'\t'};
        case U'n':
            return Option<char32_t>{U'\n'};
        case U'v':
            return Option<char32_t>{U'\v'};
        case U'f':
            return Option<char32_t>{U'\f'};
        case U'r':
            return Option<char32_t>{U'\r'};
        case U'0':
            if (json5::is_digit(this->peek()))
            {
                return this->err_at(offset, ErrorCode::InvalidEscapeSequence);
            }
            return Option<char32_t>{U'\0'};
        case U'x':
        {
            auto res = this->parse_escape_sequence_digits(offset, 2);
            _TRY(res);
            return Option<char32_t>{char32_t(res.unwrap_unchecked())};
        }
        case U'u':
        {
            auto res = this->parse_unicode_escape_sequence(offset);
            _TRY(res);
            return Option<char32_t>{res.unwrap_unchecked()};
        }
        default:
            return Option<char32_t>{c};
    }
}

auto Deserializer::parse_unicode_escape_sequence(usize offset) -> Result<char32_t>
{
    auto high_res = this->parse_escape_sequence_digits(offset, 4);
    _TRY(high_res);
    const auto high = high_res.unwrap_unchecked();
    if (high < 0xD800 || high > 0xDFFF)
    {
        return char32_t(high);
    }

    // "To escape an extended character that is not in the Basic Multilingual Plane, the character is represented as a
    // 12-character sequence, encoding the UTF-16 surrogate pair." – https://spec.json5.org/#escapes
    _TRY(this->expect_str("\\u", ErrorCode::EofParsingEscapeSequence, ErrorCode::InvalidEscapeSequence));
    auto low_res = this->parse_escape_sequence_digits(offset, 4);
    _TRY(low_res);
    const auto low = low_res.unwrap_unchecked();
    if (high > 0xDBFF || low < 0xDC00 || low > 0xDFFF)
    {
        return this->custom_err_at(offset, string::format("unpaired surrogate found: {x}", high));
    }
    return char32_t(0x10000 + ((high - 0xD800) << 10) + (low - 0xDC00));
}

auto Deserializer::parse_escape_sequence_digits(usize offset, u32 length) -> Result<u32>
{
    auto res = u32{0};
    for (auto i = 0U; i < length; ++i)
    {
        const auto c = this->next();
        if (c == END)
        {
            return Error::new_(ErrorCode::EofParsingEscapeSequence);
        }
        const auto digit = json5::hex_digit(c);
        if (digit == NOT_A_DIGIT)
        {
            return this->err_at(offset, ErrorCode::InvalidEscapeSequence);
        }
        res = res * 16 + digit;
    }
    return res;
}

// https://spec.json5.org/#objects
auto Deserializer::parse_key() -> Result<At<Text>>
{
    _TRY(this->skip_whitespace());
    const auto c = this->peek();
    if (c == END)
    {
        return Error::new_(ErrorCode::EofParsingObject);
    }
    if (c == U'"' || c == U'\'')
    {
        return this->parse_string();
    }
    const auto offset = m_pos;
    auto res = this->parse_identifier();
    _TRY(res);
    return At<Text>{offset, res.unwrap_unchecked()};
}

// https://262.ecma-international.org/5.1/#sec-7.6
auto Deserializer::parse_identifier() -> Result<Text>
{
    const auto first = m_pos;
    auto owned = String{};
    auto is_owned = false;
    // what is in front of it is in `owned`
    auto start = m_pos;
    while (true)
    {
        const auto offset = m_pos;
        auto c = this->next();
        if (c == END)
        {
            return Error::new_(ErrorCode::EofParsingIdentifier);
        }

        const auto is_escaped = c == U'\\';
        if (is_escaped)
        {
            owned.push_str(m_input[{start, offset}]);
            is_owned = true;
            _TRY(this->expect_char('u', ErrorCode::EofParsingIdentifier, ErrorCode::InvalidEscapeSequence));
            auto res = this->parse_unicode_escape_sequence(offset);
            _TRY(res);
            c = res.unwrap_unchecked();
            owned.push(c);
            start = m_pos;
        }

        if (offset == first ? json5::is_json5_identifier_start(c) : json5::is_json5_identifier(c))
        {
            continue;
        }
        if (is_escaped || offset == first)
        {
            return this->err_at(offset, ErrorCode::ExpectedIdentifier);
        }
        m_pos = offset;
        const auto rest = m_input[{start, offset}];
        if (!is_owned)
        {
            return Text{rest};
        }
        owned.push_str(rest);
        return Text{mem::move(owned)};
    }
}

// MARK: conversions of strings

auto Deserializer::decode_hex(const At<Text>& text) const -> Result<Vec<u8>>
{
    const auto digits = text.val.as_str();
    auto res = Vec<u8>{};
    res.reserve(digits.len() / 2);
    for (auto i = usize{0}; i < digits.len(); i += 2)
    {
        const auto high = json5::hex_digit(char32_t(u8(digits[i])));
        const auto low = json5::hex_digit(char32_t(u8(digits[i + 1])));
        if (high == NOT_A_DIGIT || low == NOT_A_DIGIT)
        {
            return this->err_at(text.offset, ErrorCode::InvalidBytes);
        }
        res.push(u8(high * 16 + low));
    }
    return res;
}

auto Deserializer::to_char(const At<Text>& text) const -> Result<char32_t>
{
    const auto res = serde::single_char(text.val.as_str());
    if (!res)
    {
        const auto unexpected = serde::Unexpected::string(text.val.as_str());
        return this->custom_err_at(text.offset, serde::invalid_value(unexpected.as_str(), "a character"));
    }
    return char32_t{*res};
}

auto Deserializer::to_borrowed(const At<Text>& text) const -> Result<Str>
{
    if (text.val.is_owned())
    {
        const auto unexpected = serde::Unexpected::string(text.val.as_str());
        return this->custom_err_at(text.offset, serde::invalid_type(unexpected.as_str(), "a borrowed string"));
    }
    return text.val.as_str();
}

// MARK: Deserializer

auto Deserializer::end() -> Result<>
{
    _TRY(this->skip_whitespace());
    if (m_pos < m_input.len())
    {
        return this->err_at(m_pos, ErrorCode::TrailingCharacters);
    }
    return result::Ok{};
}

auto Deserializer::deserialize_bool() -> Result<bool>
{
    return this->parse_bool();
}

auto Deserializer::deserialize_char() -> Result<char32_t>
{
    auto res = this->parse_string();
    _TRY(res);
    return this->to_char(res.unwrap_unchecked());
}

auto Deserializer::deserialize_string() -> Result<String>
{
    auto res = this->parse_string();
    _TRY(res);
    return res.unwrap_unchecked().val.into_string();
}

auto Deserializer::deserialize_str() -> Result<Str>
{
    auto res = this->parse_string();
    _TRY(res);
    return this->to_borrowed(res.unwrap_unchecked());
}

auto Deserializer::deserialize_bytes() -> Result<Vec<u8>>
{
    auto res = this->parse_string();
    _TRY(res);
    return this->decode_hex(res.unwrap_unchecked());
}

auto Deserializer::deserialize_unit() -> Result<>
{
    return this->parse_null();
}

auto Deserializer::skip_scalar(char& open) -> Result<>
{
    _TRY(this->skip_whitespace());
    const auto c = this->peek();
    switch (c)
    {
        case END:
            return Error::new_(ErrorCode::EofParsingValue);
        case U'n':
            return this->parse_null();
        case U't':
        case U'f':
            _TRY(this->parse_bool());
            return result::Ok{};
        case U'"':
        case U'\'':
            _TRY(this->parse_string());
            return result::Ok{};
        case U'+':
        case U'-':
        case U'.':
        case U'I':
        case U'N':
            _TRY(this->parse_number());
            return result::Ok{};
        case U'[':
        case U'{':
            m_pos += 1;
            open = c == U'[' ? ']' : '}';
            return result::Ok{};
        default:
            if (json5::is_digit(c))
            {
                _TRY(this->parse_number());
                return result::Ok{};
            }
            return this->err_at(m_pos, ErrorCode::ExpectedValue);
    }
}

auto Deserializer::skip_value(Vec<At<char>>& open) -> Result<>
{
    do
    {
        // a value
        auto close = '\0';
        _TRY(this->skip_scalar(close));
        const auto is_open = close != '\0';
        if (is_open)
        {
            open.push({m_pos - 1, close});
        }

        // what is after it, up to the next value
        auto is_first = is_open;
        while (!open.is_empty())
        {
            const auto is_map = open[open.len() - 1].val == '}';
            const auto eof = is_map ? ErrorCode::EofParsingObject : ErrorCode::EofParsingArray;
            auto more_res = this->next_element(is_first, is_map ? '}' : ']', eof);
            _TRY(more_res);
            if (more_res.unwrap_unchecked())
            {
                if (is_map)
                {
                    _TRY(this->parse_key());
                    _TRY(this->skip_whitespace());
                    _TRY(this->expect_char(':', eof, ErrorCode::ExpectedColon));
                }
                break;
            }
            open.pop();
            is_first = false;
        }
    } while (!open.is_empty());
    return result::Ok{};
}

auto Deserializer::deserialize_ignored() -> Result<serde::IgnoredAny>
{
    auto open = Vec<At<char>>{};
    auto res = this->skip_value(open);
    if (res.is_err())
    {
        auto error = res.unwrap_err_unchecked();
        return open.is_empty() ? mem::move(error) : this->with_position(mem::move(error), open[open.len() - 1].offset);
    }
    return serde::IgnoredAny{};
}

// `Content` is large: these are not a part of the functions that recurse, so that the stack has none for each level

IB_NOINLINE static auto push_item(Vec<Content>& items) -> Content&
{
    items.push(Content{});
    return items[items.len() - 1];
}

IB_NOINLINE static auto push_entry(Vec<Content::Entry>& entries, Str key) -> Content&
{
    entries.push({String::from(key), Content{}});
    return entries[entries.len() - 1].val;
}

IB_NOINLINE static void set_seq(Content& out, Vec<Content>& items)
{
    out = Content::from_seq(mem::move(items));
}

IB_NOINLINE static void set_map(Content& out, Vec<Content::Entry>& entries)
{
    out = Content::from_map(mem::move(entries));
}

IB_NOINLINE auto Deserializer::read_scalar(Content& out, char32_t c) -> Result<>
{
    switch (c)
    {
        case END:
            return Error::new_(ErrorCode::EofParsingValue);
        case U'n':
            out = Content{};
            return this->parse_null();
        case U't':
        case U'f':
        {
            auto res = this->parse_bool();
            _TRY(res);
            out = Content::from_bool(res.unwrap_unchecked());
            return result::Ok{};
        }
        case U'"':
        case U'\'':
        {
            auto res = this->deserialize_string();
            _TRY(res);
            out = Content::from_string(res.unwrap_unchecked());
            return result::Ok{};
        }
        default:
        {
            if (!json5::is_digit(c) && c != U'+' && c != U'-' && c != U'.' && c != U'I' && c != U'N')
            {
                return this->err_at(m_pos, ErrorCode::ExpectedValue);
            }
            auto res = this->parse_number();
            _TRY(res);
            out = res.unwrap_unchecked().val.to_content();
            return result::Ok{};
        }
    }
}

IB_NOINLINE auto Deserializer::read_items(Content& out) -> Result<>
{
    auto items = Vec<Content>{};
    auto access_res = this->deserialize_seq();
    _TRY(access_res);
    auto access = access_res.unwrap_unchecked();
    while (true)
    {
        auto more_res = access.has_next();
        _TRY(more_res);
        if (!more_res.unwrap_unchecked())
        {
            break;
        }
        _TRY(this->read_content(json5::push_item(items)));
    }
    _TRY(access.end());
    json5::set_seq(out, items);
    return result::Ok{};
}

/// the next key, and a place for its value. null if there are no more
IB_NOINLINE auto Deserializer::read_entry(MapAccess& access, Vec<Content::Entry>& entries) -> Result<Content*>
{
    auto key_res = access.next_name();
    _TRY(key_res);
    const auto key = key_res.unwrap_unchecked();
    if (!key)
    {
        return static_cast<Content*>(nullptr);
    }
    _TRY(access.expect_colon());
    return &json5::push_entry(entries, key->as_str());
}

IB_NOINLINE auto Deserializer::read_entries(Content& out) -> Result<>
{
    auto entries = Vec<Content::Entry>{};
    auto access_res = this->deserialize_dict();
    _TRY(access_res);
    auto access = access_res.unwrap_unchecked();
    while (true)
    {
        auto entry_res = this->read_entry(access, entries);
        _TRY(entry_res);
        const auto val = entry_res.unwrap_unchecked();
        if (val == nullptr)
        {
            break;
        }
        _TRY(this->read_content(*val));
    }
    _TRY(access.end());
    json5::set_map(out, entries);
    return result::Ok{};
}

auto Deserializer::read_content(Content& out) -> Result<>
{
    return this->visit(
        [&] -> Result<>
        {
            _TRY(this->skip_whitespace());
            const auto c = this->peek();
            return c == U'[' ? this->read_items(out) : c == U'{' ? this->read_entries(out) : this->read_scalar(out, c);
        });
}

auto Deserializer::deserialize_content() -> Result<Content>
{
    auto res = Content{};
    _TRY(this->read_content(res));
    return res;
}

auto Deserializer::deserialize_seq() -> Result<SeqAccess>
{
    _TRY(this->skip_whitespace());
    auto res = this->expect_char('[', ErrorCode::EofParsingArray, ErrorCode::ExpectedOpeningBracket);
    _TRY(res);
    return SeqAccess{*this, mem::replace(m_visiting, res.unwrap_unchecked())};
}

auto Deserializer::deserialize_dict() -> Result<MapAccess>
{
    _TRY(this->skip_whitespace());
    auto res = this->expect_char('{', ErrorCode::EofParsingObject, ErrorCode::ExpectedOpeningBrace);
    _TRY(res);
    const auto start = res.unwrap_unchecked();
    return MapAccess{*this, start, mem::replace(m_visiting, usize{start})};
}

auto Deserializer::deserialize_obj() -> Result<MapAccess>
{
    return this->deserialize_dict();
}

auto Deserializer::deserialize_struct(Str, Slice<const Str>) -> Result<MapAccess>
{
    return this->deserialize_dict();
}

auto Deserializer::deserialize_enum(Str name, Slice<const Str> variants) -> Result<EnumAccess>
{
    _TRY(this->skip_whitespace());
    const auto c = this->peek();
    if (c == END)
    {
        return Error::new_(ErrorCode::EofParsingValue);
    }
    const auto is_unit = c == U'"' || c == U'\'';
    if (!is_unit && c != U'{')
    {
        return this->err_at(m_pos, ErrorCode::ExpectedStringOrObject);
    }

    const auto outer = mem::replace(m_visiting, usize{m_pos});
    m_pos += is_unit ? 0 : 1;
    auto variant_res = is_unit ? this->parse_string() : this->parse_key();
    _TRY(variant_res);
    return this->find_variant(name, variants, variant_res.unwrap_unchecked(), is_unit, outer);
}

auto Deserializer::find_variant(Str name, Slice<const Str> variants, const At<Text>& variant, bool is_unit, usize outer)
    -> Result<EnumAccess>
{
    for (auto i = usize{0}; i < variants.len(); ++i)
    {
        if (variants[i] != variant.val.as_str())
        {
            continue;
        }
        if (!is_unit)
        {
            _TRY(this->skip_whitespace());
            _TRY(this->expect_char(':', ErrorCode::EofParsingObject, ErrorCode::ExpectedColon));
        }
        return EnumAccess{*this, i, outer, name, variants[i], is_unit};
    }
    return this->custom_err_at(variant.offset, serde::unknown_variant(variant.val.as_str(), variants));
}

// MARK: SeqAccess

auto Deserializer::SeqAccess::has_next() -> Result<bool>
{
    if (m_is_done)
    {
        return false;
    }
    auto res = m_des->next_element(m_is_first, ']', ErrorCode::EofParsingArray);
    m_is_first = false;
    m_is_done = res.is_ok() && !*res.as_ok();
    return res;
}

auto Deserializer::SeqAccess::end() -> Result<>
{
    m_des->m_visiting = m_outer;
    if (mem::replace(m_is_done, true))
    {
        return result::Ok{};
    }
    return m_des->expect_collection_end(']', ErrorCode::EofParsingArray, ErrorCode::ExpectedClosingBracket);
}

// MARK: MapAccess

auto Deserializer::MapAccess::has_next() -> Result<bool>
{
    if (m_is_done)
    {
        return false;
    }
    auto res = m_des->next_element(m_is_first, '}', ErrorCode::EofParsingObject);
    m_is_first = false;
    m_is_done = res.is_ok() && !*res.as_ok();
    m_key = m_des->m_pos;
    return res;
}

auto Deserializer::MapAccess::expect_colon() -> Result<>
{
    _TRY(m_des->skip_whitespace());
    _TRY(m_des->expect_char(':', ErrorCode::EofParsingObject, ErrorCode::ExpectedColon));
    return result::Ok{};
}

auto Deserializer::MapAccess::next_name() -> Result<Option<detail::Text>>
{
    auto more_res = this->has_next();
    _TRY(more_res);
    if (!more_res.unwrap_unchecked())
    {
        return Option<detail::Text>{};
    }
    auto res = m_des->parse_key();
    _TRY(res);
    return Option<detail::Text>{res.unwrap_unchecked().val};
}

auto Deserializer::MapAccess::end() -> Result<>
{
    m_des->m_visiting = m_outer;
    if (mem::replace(m_is_done, true))
    {
        return result::Ok{};
    }
    return m_des->expect_collection_end('}', ErrorCode::EofParsingObject, ErrorCode::ExpectedClosingBrace);
}

auto Deserializer::MapAccess::name_error(Str msg) const -> Error
{
    return m_des->custom_err_at(m_key, String::from(msg));
}

auto Deserializer::MapAccess::duplicate_field(Str name) const -> Error
{
    return m_des->custom_err_at(m_start, serde::duplicate_field(name));
}

auto Deserializer::MapAccess::missing_field(Str name) const -> Error
{
    return m_des->custom_err_at(m_start, serde::missing_field(name));
}

// MARK: EnumAccess

auto Deserializer::EnumAccess::unit_variant() -> Result<>
{
    if (!m_is_unit)
    {
        _TRY(m_des->parse_null());
    }
    return this->finish();
}

auto Deserializer::EnumAccess::expect_value(Str expected) const -> Result<>
{
    if (m_is_unit)
    {
        return Error::custom(serde::invalid_type("unit variant", expected));
    }
    return result::Ok{};
}

auto Deserializer::EnumAccess::invalid_length(usize len, usize expected) const -> Error
{
    const auto text = string::format(
        "tuple variant {}::{} with {} element{}", m_enum, m_variant, expected, expected == 1 ? Str{""} : Str{"s"});
    return Error::custom(serde::invalid_length(len, text.as_str()));
}

auto Deserializer::EnumAccess::finish() -> Result<>
{
    m_des->m_visiting = m_outer;
    if (m_is_unit)
    {
        return result::Ok{};
    }
    return m_des->expect_collection_end('}', ErrorCode::EofParsingObject, ErrorCode::ExpectedClosingBrace);
}

// MARK: KeyDeserializer

auto Deserializer::KeyDeserializer::deserialize_char() -> Result<char32_t>
{
    auto res = m_des->parse_key();
    _TRY(res);
    return m_des->to_char(res.unwrap_unchecked());
}

auto Deserializer::KeyDeserializer::deserialize_string() -> Result<String>
{
    auto res = m_des->parse_key();
    _TRY(res);
    return res.unwrap_unchecked().val.into_string();
}

auto Deserializer::KeyDeserializer::deserialize_str() -> Result<Str>
{
    auto res = m_des->parse_key();
    _TRY(res);
    return m_des->to_borrowed(res.unwrap_unchecked());
}

auto Deserializer::KeyDeserializer::deserialize_bytes() -> Result<Vec<u8>>
{
    auto res = m_des->parse_key();
    _TRY(res);
    return m_des->decode_hex(res.unwrap_unchecked());
}

auto Deserializer::KeyDeserializer::deserialize_ignored() -> Result<serde::IgnoredAny>
{
    _TRY(m_des->parse_key());
    return serde::IgnoredAny{};
}

auto Deserializer::KeyDeserializer::deserialize_content() -> Result<Content>
{
    auto res = this->deserialize_string();
    _TRY(res);
    return Content::from_string(res.unwrap_unchecked());
}

auto Deserializer::KeyDeserializer::deserialize_enum(Str name, Slice<const Str> variants) -> Result<EnumAccess>
{
    if (m_des->peek() == END)
    {
        return Error::new_(ErrorCode::EofParsingObject);
    }
    const auto outer = mem::replace(m_des->m_visiting, usize{m_des->m_pos});
    auto res = m_des->parse_key();
    _TRY(res);
    return m_des->find_variant(name, variants, res.unwrap_unchecked(), true, outer);
}

auto Deserializer::KeyDeserializer::deserialize_dict() -> Result<MapAccess>
{
    return this->invalid_type("a map");
}

auto Deserializer::KeyDeserializer::deserialize_obj() -> Result<MapAccess>
{
    return this->invalid_type("a map");
}

auto Deserializer::KeyDeserializer::deserialize_struct(Str name, Slice<const Str>) -> Result<MapAccess>
{
    return this->invalid_type(string::format("struct {}", name).as_str());
}

auto Deserializer::KeyDeserializer::invalid_type(Str expected) -> Error
{
    auto res = m_des->parse_key();
    if (res.is_err())
    {
        return res.unwrap_err_unchecked();
    }
    const auto key = res.unwrap_unchecked();
    const auto unexpected = serde::Unexpected::string(key.val.as_str());
    return m_des->custom_err_at(key.offset, serde::invalid_type(unexpected.as_str(), expected));
}

}  // namespace ib::json5
