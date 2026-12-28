// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/decoder/scalar.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_parser/decoder/decode.hpp"

namespace ib::toml_parser
{

auto to_str(IntegerRadix radix) -> Str
{
    switch (radix)
    {
        case IntegerRadix::Dec:
            return "Dec";
        case IntegerRadix::Hex:
            return "Hex";
        case IntegerRadix::Oct:
            return "Oct";
        case IntegerRadix::Bin:
            return "Bin";
    }
    return {};
}

auto description(IntegerRadix radix) -> Str
{
    switch (radix)
    {
        case IntegerRadix::Dec:
            return "integer";
        case IntegerRadix::Hex:
            return "hexadecimal";
        case IntegerRadix::Oct:
            return "octal";
        case IntegerRadix::Bin:
            return "binary";
    }
    return {};
}

auto invalid_description(IntegerRadix radix) -> Str
{
    switch (radix)
    {
        case IntegerRadix::Dec:
            return "invalid integer number";
        case IntegerRadix::Hex:
            return "invalid hexadecimal number";
        case IntegerRadix::Oct:
            return "invalid octal number";
        case IntegerRadix::Bin:
            return "invalid binary number";
    }
    return {};
}

auto value(IntegerRadix radix) -> u32
{
    switch (radix)
    {
        case IntegerRadix::Dec:
            return 10;
        case IntegerRadix::Hex:
            return 16;
        case IntegerRadix::Oct:
            return 8;
        case IntegerRadix::Bin:
            return 2;
    }
    return 10;
}

auto ScalarKind::description() const -> Str
{
    switch (kind)
    {
        case String:
            return "string";
        case Boolean:
            return "boolean";
        case DateTime:
            return "date-time";
        case Float:
            return "float";
        case Integer:
            return toml_parser::description(radix);
    }
    return {};
}

auto ScalarKind::invalid_description() const -> Str
{
    switch (kind)
    {
        case String:
            return "invalid string";
        case Boolean:
            return "invalid boolean";
        case DateTime:
            return "invalid date-time";
        case Float:
            return "invalid float";
        case Integer:
            return toml_parser::invalid_description(radix);
    }
    return {};
}

namespace detail
{

static constexpr auto DIGIT = ByteSet{}.with('0', '9');
static constexpr auto HEX_DIGIT = DIGIT.with('a', 'f').with('A', 'F');
static constexpr auto DIGIT_OR_SEP = DIGIT.with('_');
static constexpr auto FLOAT_START = ByteSet{}.with('.').with('e').with('E');

static constexpr Expected DIGITS[] = {Expected::description("digits")};
static constexpr Expected SYM_TRUE[] = {Expected::literal("true")};
static constexpr Expected SYM_FALSE[] = {Expected::literal("false")};
static constexpr Expected SYM_INF[] = {Expected::literal("inf")};
static constexpr Expected SYM_NAN[] = {Expected::literal("nan")};
static constexpr Expected HEX_PREFIX[] = {Expected::literal("0x")};
static constexpr Expected OCT_PREFIX[] = {Expected::literal("0o")};
static constexpr Expected BIN_PREFIX[] = {Expected::literal("0b")};
static constexpr Expected ML_LITERAL_QUOTE[] = {Expected::literal("'''")};
static constexpr Expected ML_BASIC_QUOTE[] = {Expected::literal("\"\"\"")};
static constexpr Expected LITERAL_QUOTE[] = {Expected::literal("'")};
static constexpr Expected BASIC_QUOTE[] = {Expected::literal("\"")};
static constexpr Expected LITERAL_STRING[] = {Expected::description("literal string")};

static constexpr auto FLOAT = ScalarKind::of(ScalarKind::Float);

struct ScalarDecoder
{
    const Raw& m_raw;
    Dyn<StringBuilder> m_output;
    Dyn<ErrorSink> m_error;

public:
    auto offset(Str part) const -> usize { return detail::offset_from(part, m_raw.as_str()); }

    void report(Str description, Slice<const Expected> expected, usize start, usize end)
    {
        m_error.report_error(ParseError{description}
                .with_context(Span{0, m_raw.len()})
                .with_expected(expected)
                .with_unexpected(Span{start, end}));
    }

    void report_alloc(usize start, usize end)
    {
        m_error.report_error(ParseError{ALLOCATION_ERROR}.with_unexpected(Span{start, end}));
    }

    auto unquoted_scalar() -> ScalarKind;

private:
    auto sign_prefix(Str value) -> ScalarKind;
    auto signed_symbol(Str value, Str symbol, Slice<const Expected> expected) -> ScalarKind;
    auto zero_prefix(Str value, bool is_signed) -> ScalarKind;
    auto datetime_or_float_or_integer(Str value) -> ScalarKind;
    auto float_or_integer(Str stream, ScalarKind kind) -> ScalarKind;

    auto as_symbol(Str symbol, ScalarKind kind) -> ScalarKind;
    auto symbol(Str symbol, ScalarKind kind, Slice<const Expected> expected) -> ScalarKind;
    auto invalid() -> ScalarKind;

    auto ensure_float(Str value) -> bool;
    auto ensure_dec_uint(Str& value, bool zero_prefix, Str invalid_description) -> bool;
    auto ensure_no_leading_zero(Str value) -> bool;
    auto ensure_radixed_value(Str value, IntegerRadix radix) -> bool;
};

auto ScalarDecoder::unquoted_scalar() -> ScalarKind
{
    const auto s = m_raw.as_str();
    if (s.is_empty())
    {
        return this->invalid();
    }
    const auto first = s[0];
    if (!DIGIT.contains(first) && s.contains(' '))
    {
        // only datetimes can have a space
        return this->invalid();
    }

    switch (first)
    {
        case '+':
        case '-':
            return this->sign_prefix(detail::skip(s, 1));
        case '0':
            return this->zero_prefix(s, false);
        // `_` is most likely a typo in a number
        case '_':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
            return this->datetime_or_float_or_integer(s);
        // this is most likely a typo in a number too
        case '.':
            return this->ensure_float(s) ? this->float_or_integer(s, FLOAT) : FLOAT;
        case 't':
        case 'T':
            return this->symbol("true", ScalarKind::of(true), SYM_TRUE);
        case 'f':
        case 'F':
            return this->symbol("false", ScalarKind::of(false), SYM_FALSE);
        case 'i':
        case 'I':
            return this->symbol("inf", FLOAT, SYM_INF);
        case 'n':
        case 'N':
            return this->symbol("nan", FLOAT, SYM_NAN);
        default:
            return this->invalid();
    }
}

auto ScalarDecoder::sign_prefix(Str value) -> ScalarKind
{
    // a loop, not a recursion: there may be many
    while (value[0] == '+' || value[0] == '-')
    {
        const auto start = this->offset(value);
        this->report("redundant numeric sign", {}, start, start + 1);
        value = detail::skip(value, 1);
    }
    if (value.is_empty())
    {
        return this->invalid();
    }

    const auto first = value[0];
    if (first == '0')
    {
        return this->zero_prefix(value, true);
    }
    if (first == '_' || DIGIT.contains(first))
    {
        return this->datetime_or_float_or_integer(value);
    }
    switch (first)
    {
        case '.':
        {
            const auto stream = m_raw.as_str();
            return this->ensure_float(stream) ? this->float_or_integer(stream, FLOAT) : FLOAT;
        }
        case 'i':
        case 'I':
            return this->signed_symbol(value, "inf", SYM_INF);
        case 'n':
        case 'N':
            return this->signed_symbol(value, "nan", SYM_NAN);
        default:
            return this->invalid();
    }
}

auto ScalarDecoder::signed_symbol(Str value, Str symbol, Slice<const Expected> expected) -> ScalarKind
{
    if (value != symbol)
    {
        const auto start = this->offset(value);
        this->report(FLOAT.invalid_description(), expected, start, start + value.len());
        return this->as_symbol(symbol, FLOAT);
    }
    return this->as_symbol(m_raw.as_str(), FLOAT);
}

auto ScalarDecoder::zero_prefix(Str value, bool is_signed) -> ScalarKind
{
    if (value.len() == 1)
    {
        return this->float_or_integer(m_raw.as_str(), ScalarKind::of(IntegerRadix::Dec));
    }

    auto radix = IntegerRadix::Dec;
    auto prefix = Slice<const Expected>{};
    switch (value[1])
    {
        case 'x':
        case 'X':
            radix = IntegerRadix::Hex;
            prefix = HEX_PREFIX;
            break;
        case 'o':
        case 'O':
            radix = IntegerRadix::Oct;
            prefix = OCT_PREFIX;
            break;
        case 'b':
        case 'B':
            radix = IntegerRadix::Bin;
            prefix = BIN_PREFIX;
            break;
        case 'd':
        case 'D':
            break;
        default:
            return this->datetime_or_float_or_integer(value);
    }

    if (value.contains(' '))
    {
        // only datetimes can have a space
        return this->invalid();
    }
    if (is_signed)
    {
        this->report("integers with a radix cannot be signed", {}, 0, 1);
    }
    if (radix == IntegerRadix::Dec)
    {
        this->report("redundant integer number prefix", {}, 0, 2);
    }
    else if (chr::is_upcase(value[1]))
    {
        const auto start = this->offset(value);
        this->report("radix must be lowercase", prefix, start, start + 2);
    }

    const auto kind = ScalarKind::of(radix);
    const auto stream = detail::skip(value, 2);
    return this->ensure_radixed_value(stream, radix) ? this->float_or_integer(stream, kind) : kind;
}

auto ScalarDecoder::datetime_or_float_or_integer(Str value) -> ScalarKind
{
    const auto stream = m_raw.as_str();
    const auto integer = ScalarKind::of(IntegerRadix::Dec);
    const auto rest = detail::skip(value, DIGIT.prefix_len(value));

    if (rest[0] == '-' || rest[0] == ':')
    {
        return this->as_symbol(stream, ScalarKind::of(ScalarKind::DateTime));
    }
    if (rest.contains(' '))
    {
        return this->invalid();
    }
    if (FLOAT_START.until_len(rest) != rest.len())
    {
        return this->ensure_float(value) ? this->float_or_integer(stream, FLOAT) : FLOAT;
    }
    if (rest.is_empty() || rest[0] == '_')
    {
        return this->ensure_no_leading_zero(value) ? this->float_or_integer(stream, integer) : integer;
    }
    return this->invalid();
}

auto ScalarDecoder::ensure_float(Str value) -> bool
{
    auto is_valid = this->ensure_dec_uint(value, false, "invalid mantissa");

    if (value[0] == '.')
    {
        value = detail::skip(value, 1);
        is_valid &= this->ensure_dec_uint(value, true, "invalid fraction");
    }

    if (value[0] == 'e' || value[0] == 'E')
    {
        value = detail::skip(value, 1);
        if (value[0] == '+' || value[0] == '-')
        {
            value = detail::skip(value, 1);
        }
        is_valid &= this->ensure_dec_uint(value, true, "invalid exponent");
    }

    if (!value.is_empty())
    {
        this->report(FLOAT.invalid_description(), {}, this->offset(value), m_raw.len());
        is_valid = false;
    }
    return is_valid;
}

auto ScalarDecoder::ensure_dec_uint(Str& value, bool zero_prefix, Str invalid_description) -> bool
{
    const auto digits = detail::take(value, DIGIT_OR_SEP.prefix_len(value));
    auto digit_count = usize{0};
    for (auto i = usize{0}; i < digits.len(); ++i)
    {
        digit_count += digits[i] == '_' ? 0U : 1U;
    }

    const auto start = this->offset(digits);
    if (digit_count == 0)
    {
        this->report(invalid_description, DIGITS, start, start);
        return false;
    }
    if (digit_count > 1 && digits[0] == '0' && !zero_prefix)
    {
        this->report("unexpected leading zero", {}, start, start + 1);
        return false;
    }
    return true;
}

auto ScalarDecoder::ensure_no_leading_zero(Str value) -> bool
{
    if (value[0] == '0')
    {
        const auto start = this->offset(value);
        this->report("unexpected leading zero", {}, start, start + 1);
        return false;
    }
    return true;
}

auto ScalarDecoder::ensure_radixed_value(Str value, IntegerRadix radix) -> bool
{
    auto is_valid = true;

    if (value[0] == '+' || value[0] == '-')
    {
        // the first one of the whole value, which may be another one
        const auto raw = m_raw.as_str();
        auto pos = usize{0};
        while (raw[pos] != '+' && raw[pos] != '-')
        {
            ++pos;
        }
        this->report("unexpected sign", {}, pos, pos + 1);
        is_valid = false;
        value = detail::skip(value, 1);
    }

    const auto is_digit = [&](char c)
    {
        switch (radix)
        {
            case IntegerRadix::Dec:
                return DIGIT.contains(c);
            case IntegerRadix::Hex:
                return HEX_DIGIT.contains(c);
            case IntegerRadix::Oct:
                return '0' <= c && c <= '7';
            case IntegerRadix::Bin:
                return c == '0' || c == '1';
        }
        return false;
    };
    for (auto i = usize{0}; i < value.len(); ++i)
    {
        const auto c = value[i];
        const auto is_continuation = (u8(c) & 0xC0U) == 0x80U;
        if (is_digit(c) || c == '_' || is_continuation)
        {
            continue;
        }
        const auto pos = this->offset(value) + i;
        m_error.report_error(ParseError{toml_parser::invalid_description(radix)}
                .with_context(Span{0, m_raw.len()})
                .with_unexpected(Span{pos, pos}));
        is_valid = false;
    }
    return is_valid;
}

/// pushes `stream` without the underscores
auto ScalarDecoder::float_or_integer(Str stream, ScalarKind kind) -> ScalarKind
{
    m_output.clear();

    const auto& digits = kind == FLOAT ? DIGIT : HEX_DIGIT;
    const auto base = this->offset(stream);
    auto start = usize{0};
    while (start < stream.len())
    {
        auto end = start;
        while (end < stream.len() && stream[end] != '_')
        {
            ++end;
        }
        const auto part = Str{stream.ptr() + start, end - start};

        if (end < stream.len())
        {
            const auto is_valid_before = end > start ? digits.contains(stream[end - 1]) : start != 0;
            const auto is_valid_after = end + 1 < stream.len() && digits.contains(stream[end + 1]);
            if (!is_valid_before || !is_valid_after)
            {
                this->report("`_` may only go between digits", {}, base + end, base + end + 1);
            }
        }

        if (!part.is_empty() && !m_output.push_str(part))
        {
            this->report_alloc(base + start, base + end);
        }
        start = end + 1;
    }
    return kind;
}

auto ScalarDecoder::as_symbol(Str symbol, ScalarKind kind) -> ScalarKind
{
    m_output.clear();
    if (!m_output.push_str(symbol))
    {
        this->report_alloc(0, m_raw.len());
    }
    return kind;
}

auto ScalarDecoder::symbol(Str symbol, ScalarKind kind, Slice<const Expected> expected) -> ScalarKind
{
    if (m_raw.as_str() != symbol)
    {
        this->report(kind.invalid_description(), expected, 0, m_raw.len());
    }
    return this->as_symbol(symbol, kind);
}

auto ScalarDecoder::invalid() -> ScalarKind
{
    static constexpr auto MISSING_QUOTE = "missing opening quote";
    const auto s = m_raw.as_str();
    if (detail::ends_with(s, "'''"))
    {
        this->report(MISSING_QUOTE, ML_LITERAL_QUOTE, 0, 0);
    }
    else if (detail::ends_with(s, "\"\"\""))
    {
        this->report(MISSING_QUOTE, ML_BASIC_QUOTE, 0, 0);
    }
    else if (detail::ends_with(s, "'"))
    {
        this->report(MISSING_QUOTE, LITERAL_QUOTE, 0, 0);
    }
    else if (detail::ends_with(s, "\""))
    {
        this->report(MISSING_QUOTE, BASIC_QUOTE, 0, 0);
    }
    else
    {
        this->report("string values must be quoted", LITERAL_STRING, 0, s.len());
    }
    return this->as_symbol(s, ScalarKind::of(ScalarKind::String));
}

auto decode_unquoted_scalar(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error) -> ScalarKind
{
    return ScalarDecoder{raw, output, error}.unquoted_scalar();
}

}  // namespace detail

}  // namespace ib::toml_parser
