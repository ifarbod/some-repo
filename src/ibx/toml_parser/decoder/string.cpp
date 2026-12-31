// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/decoder/string.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_parser/decoder/decode.hpp"

namespace ib::toml_parser::detail
{

static constexpr auto LITERAL_CHAR = ByteSet{}.with('\t').with(0x20, 0x26).with(0x28, 0x7E).with(0x80, 0xFF);
static constexpr auto ML_LITERAL_CHAR = LITERAL_CHAR.with('\'').with('\n');
static constexpr auto BASIC_UNESCAPED =
    ByteSet{}.with(' ').with('\t').with('!').with(0x23, 0x5B).with(0x5D, 0x7E).with(0x80, 0xFF);
static constexpr auto BASIC_VALID = BASIC_UNESCAPED.with('\\');
static constexpr auto MLB_UNESCAPED = BASIC_UNESCAPED.with('"').with('\n');
static constexpr auto MLB_VALID = MLB_UNESCAPED.with('\\').with('\r');
static constexpr auto WS_NEWLINE = WSCHAR.with('\n');
static constexpr auto HEXDIG = ByteSet{}.with('0', '9').with('A', 'F').with('a', 'f');
static constexpr auto UNQUOTED_CHAR = ByteSet{}.with('A', 'Z').with('a', 'z').with('0', '9').with('-').with('_');

static constexpr Expected SINGLE_QUOTE[] = {Expected::literal("'")};
static constexpr Expected DOUBLE_QUOTE[] = {Expected::literal("\"")};
static constexpr Expected NEWLINE[] = {Expected::literal("\n")};
static constexpr Expected LITERAL_CHARS[] = {Expected::description("non-single-quote visible characters")};
static constexpr Expected ML_LITERAL_CHARS[] = {Expected::description("non-single-quote characters")};
static constexpr Expected BASIC_CHARS[] = {
    Expected::description("non-double-quote visible characters"),
    Expected::literal("\\"),
};
static constexpr Expected ML_BASIC_CHARS[] = {Expected::literal("\\"), Expected::description("characters")};
static constexpr Expected HEX_VALUE[] = {Expected::description("unicode hexadecimal value")};
static constexpr Expected KEY_CHARS[] = {
    Expected::description("letters"),
    Expected::description("numbers"),
    Expected::literal("-"),
    Expected::literal("_"),
};
static constexpr Expected ESCAPES[] = {
    Expected::literal("b"),
    Expected::literal("e"),
    Expected::literal("f"),
    Expected::literal("n"),
    Expected::literal("r"),
    Expected::literal("\\"),
    Expected::literal("\""),
    Expected::literal("x"),
    Expected::literal("u"),
    Expected::literal("U"),
};

/// the raw string and where its errors go
struct Context
{
    const Raw& m_raw;
    Dyn<ErrorSink> m_error;

public:
    auto offset(Str part) const -> usize { return detail::offset_from(part, m_raw.as_str()); }

    void report(const char* description, Slice<const Expected> expected, usize start, usize end)
    {
        m_error.report_error(ParseError{description}
                .with_context(Span{0, m_raw.len()})
                .with_expected(expected)
                .with_unexpected(Span{start, end}));
    }

    void report_at(const char* description, Slice<const Expected> expected, usize pos)
    {
        this->report(description, expected, pos, pos);
    }

    void report_alloc(Str part)
    {
        const auto start = this->offset(part);
        m_error.report_error(ParseError{ALLOCATION_ERROR}.with_unexpected(Span{start, start + part.len()}));
    }

    /// without the delimiters. a missing one is reported, and nothing is removed for it
    auto strip_prefix(Str s, Str delim, const char* description, Slice<const Expected> expected) -> Str
    {
        if (detail::starts_with(s, delim))
        {
            return detail::skip(s, delim.len());
        }
        this->report_at(description, expected, 0);
        return s;
    }

    auto strip_suffix(Str s, Str delim, const char* description, Slice<const Expected> expected) -> Str
    {
        if (detail::ends_with(s, delim))
        {
            return Str{s.ptr(), s.len() - delim.len()};
        }
        this->report_at(description, expected, m_raw.len());
        return s;
    }

    void report_bare_cr(usize pos) { this->report_at("carriage return must be followed by newline", NEWLINE, pos); }
};

static auto strip_start_newline(Str s) -> Str
{
    if (s[0] == '\n')
    {
        return detail::skip(s, 1);
    }
    return s[0] == '\r' && s[1] == '\n' ? detail::skip(s, 2) : s;
}

void decode_literal_string(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error)
{
    static constexpr auto INVALID_STRING = "invalid literal string";
    auto ctx = Context{raw, error};
    output.clear();

    auto s = ctx.strip_prefix(raw.as_str(), "'", INVALID_STRING, SINGLE_QUOTE);
    s = ctx.strip_suffix(s, "'", INVALID_STRING, SINGLE_QUOTE);

    for (auto i = LITERAL_CHAR.prefix_len(s); i < s.len(); ++i)
    {
        if (!LITERAL_CHAR.contains(s[i]))
        {
            ctx.report_at(INVALID_STRING, LITERAL_CHARS, ctx.offset(s) + i);
        }
    }

    if (!output.push_str(s))
    {
        ctx.report_alloc(raw.as_str());
    }
}

void decode_ml_literal_string(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error)
{
    static constexpr auto INVALID_STRING = "invalid multi-line literal string";
    auto ctx = Context{raw, error};
    output.clear();

    auto s = ctx.strip_prefix(raw.as_str(), ML_LITERAL_STRING_DELIM, INVALID_STRING, SINGLE_QUOTE);
    s = detail::strip_start_newline(s);
    if (detail::ends_with(s, ML_LITERAL_STRING_DELIM))
    {
        s = Str{s.ptr(), s.len() - 3};
    }
    else
    {
        ctx.report_at(INVALID_STRING, SINGLE_QUOTE, raw.len());
        while (detail::ends_with(s, "'"))
        {
            s = Str{s.ptr(), s.len() - 1};
        }
    }

    for (auto i = ML_LITERAL_CHAR.prefix_len(s); i < s.len(); ++i)
    {
        if (s[i] == '\r')
        {
            if (s[i + 1] != '\n')
            {
                ctx.report_bare_cr(ctx.offset(s) + i + 1);
            }
        }
        else if (!ML_LITERAL_CHAR.contains(s[i]))
        {
            ctx.report_at(INVALID_STRING, ML_LITERAL_CHARS, ctx.offset(s) + i);
        }
    }

    if (!output.push_str(s))
    {
        ctx.report_alloc(raw.as_str());
    }
}

static auto hex_value(char c) -> u32
{
    return u32(c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10);
}

static auto hexescape(Str& s, usize num_digits, Context& ctx) -> char32_t
{
    const auto digits = HEXDIG.prefix_len(s);
    const auto value = detail::take(s, digits < num_digits ? digits : num_digits);
    if (value.len() != num_digits)
    {
        ctx.report_at("too few unicode value digits", HEX_VALUE, ctx.offset(s));
        return chr::INVALID;
    }

    auto res = u32{0};
    for (auto i = usize{0}; i < value.len(); ++i)
    {
        res = res << 4U | detail::hex_value(value[i]);
    }
    if (res > 0x10FFFF || (res >= 0xD800 && res <= 0xDFFF))
    {
        ctx.report_at("invalid value", HEX_VALUE, ctx.offset(value));
        return chr::INVALID;
    }
    return char32_t(res);
}

/// decodes what is behind a backslash
static auto escape_seq_char(Str& s, Context& ctx) -> char32_t
{
    const auto start = s;
    const auto id = s[0];
    if (!s.is_empty())
    {
        s = detail::skip(s, 1);
        switch (id)
        {
            case 'b':
                return U'\b';
            case 'e':
                return U'\x1b';
            case 'f':
                return U'\f';
            case 'n':
                return U'\n';
            case 'r':
                return U'\r';
            case 't':
                return U'\t';
            case 'x':
                return detail::hexescape(s, 2, ctx);
            case 'u':
                return detail::hexescape(s, 4, ctx);
            case 'U':
                return detail::hexescape(s, 8, ctx);
            case '\\':
                return U'\\';
            case '"':
                return U'"';
            default:
                break;
        }
    }

    s = start;
    ctx.report_at("missing escaped value", ESCAPES, ctx.offset(s));
    return U'\\';
}

void decode_basic_string(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error)
{
    static constexpr auto INVALID_STRING = "invalid basic string";
    auto ctx = Context{raw, error};
    output.clear();

    auto s = ctx.strip_prefix(raw.as_str(), "\"", INVALID_STRING, DOUBLE_QUOTE);
    s = ctx.strip_suffix(s, "\"", INVALID_STRING, DOUBLE_QUOTE);

    if (!output.push_str(detail::take(s, BASIC_UNESCAPED.prefix_len(s))))
    {
        ctx.report_alloc(raw.as_str());
    }
    while (!s.is_empty())
    {
        if (s[0] == '\\')
        {
            s = detail::skip(s, 1);
            if (!output.push_char(detail::escape_seq_char(s, ctx)))
            {
                ctx.report_alloc(raw.as_str());
            }
        }
        else
        {
            const auto invalid = detail::take(s, BASIC_VALID.until_len(s));
            const auto start = ctx.offset(invalid);
            ctx.report(INVALID_STRING, BASIC_CHARS, start, start + invalid.len());
            IB_DISCARD(output.push_str(invalid));
        }

        const auto segment = detail::take(s, BASIC_UNESCAPED.prefix_len(s));
        if (!output.push_str(segment))
        {
            ctx.report_alloc(segment);
        }
    }
}

/// skips an escaped newline and the whitespace behind it
static void mlb_escaped_nl(Str& s, Context& ctx)
{
    s = detail::skip(s, WSCHAR.prefix_len(s));
    if (s[0] == '\n')
    {
        s = detail::skip(s, 1);
    }
    else if (s[0] == '\r')
    {
        s = detail::skip(s, 1);
        if (s[0] == '\n')
        {
            s = detail::skip(s, 1);
        }
        else
        {
            ctx.report_bare_cr(ctx.offset(s));
        }
    }
    else
    {
        ctx.report_at("invalid multi-line basic string", NEWLINE, ctx.offset(s));
    }

    while (true)
    {
        const auto start = s.ptr();
        s = detail::skip(s, WS_NEWLINE.prefix_len(s));
        if (s[0] == '\r')
        {
            const auto is_crlf = s[1] == '\n';
            if (!is_crlf)
            {
                ctx.report_bare_cr(ctx.offset(s) + 1);
            }
            s = detail::skip(s, is_crlf ? 2 : 1);
        }
        if (s.ptr() == start)
        {
            break;
        }
    }
}

void decode_ml_basic_string(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error)
{
    static constexpr auto INVALID_STRING = "invalid multi-line basic string";
    auto ctx = Context{raw, error};

    auto s = ctx.strip_prefix(raw.as_str(), ML_BASIC_STRING_DELIM, INVALID_STRING, DOUBLE_QUOTE);
    s = detail::strip_start_newline(s);
    s = ctx.strip_suffix(s, ML_BASIC_STRING_DELIM, INVALID_STRING, DOUBLE_QUOTE);

    if (!output.push_str(detail::take(s, MLB_UNESCAPED.prefix_len(s))))
    {
        ctx.report_alloc(raw.as_str());
    }
    while (!s.is_empty())
    {
        if (s[0] == '\\')
        {
            s = detail::skip(s, 1);
            if (!s.is_empty() && (WSCHAR.contains(s[0]) || s[0] == '\r' || s[0] == '\n'))
            {
                detail::mlb_escaped_nl(s, ctx);
            }
            else if (!output.push_char(detail::escape_seq_char(s, ctx)))
            {
                ctx.report_alloc(raw.as_str());
            }
        }
        else if (s[0] == '\r')
        {
            const auto is_crlf = s[1] == '\n';
            if (!is_crlf)
            {
                ctx.report_bare_cr(ctx.offset(s) + 1);
            }
            const auto newline = detail::take(s, is_crlf ? 2 : 1);
            if (!output.push_str(newline))
            {
                ctx.report_alloc(newline);
            }
        }
        else
        {
            const auto invalid = detail::take(s, MLB_VALID.until_len(s));
            const auto start = ctx.offset(invalid);
            ctx.report(INVALID_STRING, ML_BASIC_CHARS, start, start + invalid.len());
            IB_DISCARD(output.push_str(invalid));
        }

        const auto segment = detail::take(s, MLB_UNESCAPED.prefix_len(s));
        if (!output.push_str(segment))
        {
            ctx.report_alloc(segment);
        }
    }
}

void decode_unquoted_key(const Raw& raw, Dyn<StringBuilder> output, Dyn<ErrorSink> error)
{
    auto ctx = Context{raw, error};
    const auto s = raw.as_str();

    if (s.is_empty())
    {
        ctx.report("unquoted keys cannot be empty", KEY_CHARS, 0, 0);
    }

    // one error for each run of invalid bytes
    for (auto i = UNQUOTED_CHAR.prefix_len(s); i < s.len();)
    {
        const auto end = i + UNQUOTED_CHAR.until_len(detail::skip(s, i));
        ctx.report("invalid unquoted key", KEY_CHARS, i, end);
        i = end + UNQUOTED_CHAR.prefix_len(detail::skip(s, end));
    }

    if (!output.push_str(s))
    {
        ctx.report_alloc(s);
    }
}

}  // namespace ib::toml_parser::detail
