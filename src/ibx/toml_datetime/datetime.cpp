// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_datetime/src/datetime.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_datetime/datetime.hpp"

namespace ib::toml_datetime
{

namespace
{

auto cmp_val(auto a, auto b) -> i32
{
    return a < b ? -1 : (a > b ? 1 : 0);
}

// nothing is less than something
template <typename T>
auto cmp_opt(const Option<T>& a, const Option<T>& b) -> i32
{
    if (!a || !b)
    {
        return cmp_val(a.is_some() ? 1 : 0, b.is_some() ? 1 : 0);
    }
    if constexpr (requires { a->cmp(*b); })
    {
        return a->cmp(*b);
    }
    else
    {
        return cmp_val(*a, *b);
    }
}

enum class TokenKind : u8
{
    End,
    Digits,
    Dash,
    Colon,
    Dot,
    T,
    Space,
    Z,
    Plus,
    Unknown,
};

struct Token
{
    TokenKind kind;
    Str raw;

public:
    /// the value of a few digits
    auto num() const -> u32
    {
        auto res = 0U;
        for (const auto c : raw.as_bytes())
        {
            res = res * 10 + (c - U'0');
        }
        return res;
    }
};

struct Lexer
{
    Str m_stream;

public:
    auto peek() const -> Token
    {
        if (m_stream.is_empty())
        {
            return {TokenKind::End, {}};
        }

        const auto one = m_stream[{0, 1}];
        switch (m_stream[0])
        {
            case '-':
                return {TokenKind::Dash, one};
            case ':':
                return {TokenKind::Colon, one};
            case 'T':
            case 't':
                return {TokenKind::T, one};
            case ' ':
                return {TokenKind::Space, one};
            case 'Z':
            case 'z':
                return {TokenKind::Z, one};
            case '+':
                return {TokenKind::Plus, one};
            case '.':
                return {TokenKind::Dot, one};
            default:
                break;
        }

        auto end = usize{0};
        while (end < m_stream.len() && '0' <= m_stream[end] && m_stream[end] <= '9')
        {
            end += 1;
        }
        if (end == 0)
        {
            return {TokenKind::Unknown, m_stream};
        }
        return {TokenKind::Digits, m_stream[{0, end}]};
    }

    auto next() -> Token
    {
        const auto res = this->peek();
        m_stream = m_stream[{res.raw.len(), m_stream.len()}];
        return res;
    }
};

using Error = DatetimeParseError;

auto parse_date(Token year, Lexer& lexer) -> Result<Date, Error>
{
    const auto fail = [](Str expected) { return Error{"date", expected}; };

    const auto month = lexer.next();
    if (month.kind != TokenKind::Digits)
    {
        return fail("month");
    }
    if (lexer.next().kind != TokenKind::Dash)
    {
        return fail("`-` (MM-DD)");
    }
    const auto day = lexer.next();
    if (day.kind != TokenKind::Digits)
    {
        return fail("day");
    }

    if (year.raw.len() != 4)
    {
        return fail("a four-digit year (YYYY)");
    }
    if (month.raw.len() != 2)
    {
        return fail("a two-digit month (MM)");
    }
    if (day.raw.len() != 2)
    {
        return fail("a two-digit day (DD)");
    }

    const auto res = Date{u16(year.num()), u8(month.num()), u8(day.num())};
    if (res.month < 1 || res.month > 12)
    {
        return fail("month between 01 and 12");
    }

    const auto is_leap_year = res.year % 4 == 0 && (res.year % 100 != 0 || res.year % 400 == 0);
    auto max_day = 31;
    auto expected = Str{"day between 01 and 31"};
    switch (res.month)
    {
        case 2:
            max_day = is_leap_year ? 29 : 28;
            expected = is_leap_year ? "day between 01 and 29" : "day between 01 and 28";
            break;
        case 4:
        case 6:
        case 9:
        case 11:
            max_day = 30;
            expected = "day between 01 and 30";
            break;
        default:
            break;
    }
    if (res.day < 1 || res.day > max_day)
    {
        return fail(expected);
    }
    return res;
}

// the digits after the ninth are dropped
auto to_nanoseconds(Str digits) -> u32
{
    auto res = 0U;
    for (auto i = usize{0}; i < 9; ++i)
    {
        res = res * 10 + (i < digits.len() ? u32(digits[i] - '0') : 0);
    }
    return res;
}

auto parse_time(Lexer& lexer) -> Result<Time, Error>
{
    const auto fail = [](Str expected) { return Error{"time", expected}; };

    const auto hour = lexer.next();
    if (hour.kind != TokenKind::Digits)
    {
        return fail("hour");
    }
    if (lexer.next().kind != TokenKind::Colon)
    {
        return fail("`:` (HH:MM)");
    }
    const auto minute = lexer.next();
    if (minute.kind != TokenKind::Digits)
    {
        return fail("minute");
    }

    auto second = Option<Token>{};
    auto nanosecond = Option<Token>{};
    if (lexer.peek().kind == TokenKind::Colon)
    {
        lexer.next();
        second = lexer.next();
        if (second->kind != TokenKind::Digits)
        {
            return fail("second");
        }
        if (lexer.peek().kind == TokenKind::Dot)
        {
            lexer.next();
            nanosecond = lexer.next();
            if (nanosecond->kind != TokenKind::Digits)
            {
                return fail("nanosecond");
            }
        }
    }

    if (hour.raw.len() != 2)
    {
        return fail("a two-digit hour (HH)");
    }
    if (minute.raw.len() != 2)
    {
        return fail("a two-digit minute (MM)");
    }
    if (second && second->raw.len() != 2)
    {
        return fail("a two-digit second (SS)");
    }

    auto res = Time{};
    res.hour = u8(hour.num());
    res.minute = u8(minute.num());
    if (second)
    {
        res.second = u8(second->num());
    }
    if (nanosecond)
    {
        res.nanosecond = to_nanoseconds(nanosecond->raw);
    }

    if (res.hour > 23)
    {
        return fail("hour between 00 and 23");
    }
    if (res.minute > 59)
    {
        return fail("minute between 00 and 59");
    }
    if (res.second && *res.second > 60)
    {
        return fail("second between 00 and 60");
    }
    return res;
}

auto parse_custom_offset(bool is_neg, Lexer& lexer) -> Result<Offset, Error>
{
    const auto fail = [](Str expected) { return Error{"offset", expected}; };

    const auto hours = lexer.next();
    if (hours.kind != TokenKind::Digits)
    {
        return fail("hour");
    }
    if (lexer.next().kind != TokenKind::Colon)
    {
        return fail("`:` (HH:MM)");
    }
    const auto minutes = lexer.next();
    if (minutes.kind != TokenKind::Digits)
    {
        return fail("minute");
    }

    if (hours.raw.len() != 2)
    {
        return fail("a two-digit hour (HH)");
    }
    if (minutes.raw.len() != 2)
    {
        return fail("a two-digit minute (MM)");
    }
    if (hours.num() > 23)
    {
        return fail("hours between 00 and 23");
    }
    if (minutes.num() > 59)
    {
        return fail("minutes between 00 and 59");
    }

    const auto total = i32(hours.num() * 60 + minutes.num());
    return Offset::custom(i16(is_neg ? -total : total));
}

}  // namespace

void DatetimeParseError::fmt(fmt::Formatter& f) const
{
    f.write_str("invalid ");
    f.write_str(what.is_empty() ? Str{"datetime"} : what);
    if (!expected.is_empty())
    {
        f.write_str(", expected ");
        f.write_str(expected);
    }
}

auto Date::cmp(const Date& other) const -> i32
{
    const auto key = [](const Date& x) { return (u32{x.year} << 16) | (u32{x.month} << 8) | x.day; };
    return cmp_val(key(*this), key(other));
}

void Date::fmt(fmt::Formatter& f) const
{
    f.write_fmt("{04}-{02}-{02}", year, month, day);
}

auto Time::cmp(const Time& other) const -> i32
{
    if (const auto ord = cmp_val(hour * 256 + minute, other.hour * 256 + other.minute); ord != 0)
    {
        return ord;
    }
    if (const auto ord = cmp_opt(second, other.second); ord != 0)
    {
        return ord;
    }
    return cmp_opt(nanosecond, other.nanosecond);
}

void Time::fmt(fmt::Formatter& f) const
{
    f.write_fmt("{02}:{02}", hour, minute);
    if (second || nanosecond)
    {
        f.write_fmt(":{02}", second ? *second : u8{0});
    }
    if (nanosecond)
    {
        char digits[9];
        auto rest = *nanosecond;
        for (auto i = 9U; i != 0; --i)
        {
            digits[i - 1] = char('0' + rest % 10);
            rest /= 10;
        }
        auto len = usize{9};
        while (len > 1 && digits[len - 1] == '0')
        {
            len -= 1;
        }
        f.write_str(".");
        f.write_str(Str{digits, len});
    }
}

auto Offset::custom(i16 minutes) -> Offset
{
    auto res = Offset{};
    res.m_is_custom = true;
    res.m_minutes = minutes;
    return res;
}

auto Offset::minutes() const -> Option<i16>
{
    return m_is_custom ? Option<i16>{m_minutes} : Option<i16>{};
}

auto Offset::cmp(const Offset& other) const -> i32
{
    if (m_is_custom != other.m_is_custom)
    {
        return m_is_custom ? 1 : -1;
    }
    return cmp_val(m_minutes, other.m_minutes);
}

void Offset::fmt(fmt::Formatter& f) const
{
    if (!m_is_custom)
    {
        f.write_str("Z");
        return;
    }
    const auto abs = num::unsigned_abs(i32{m_minutes});
    f.write_str(m_minutes < 0 ? "-" : "+");
    f.write_fmt("{02}:{02}", abs / 60, abs % 60);
}

auto Datetime::from(Date date) -> Datetime
{
    auto res = Datetime{};
    res.date = date;
    return res;
}

auto Datetime::from(Time time) -> Datetime
{
    auto res = Datetime{};
    res.time = time;
    return res;
}

auto Datetime::from_str(Str s) -> Result<Datetime, Error>
{
    auto res = Datetime{};
    auto lexer = Lexer{s};

    const auto digits = lexer.next();
    if (digits.kind != TokenKind::Digits)
    {
        return Error{{}, "year or hour"};
    }

    auto has_time = false;
    switch (lexer.next().kind)
    {
        case TokenKind::Dash:
        {
            auto date = parse_date(digits, lexer);
            _TRY(date);
            res.date = date.unwrap_unchecked();

            const auto sep = lexer.next().kind;
            has_time = sep == TokenKind::T || sep == TokenKind::Space;
            if (!has_time && sep != TokenKind::End)
            {
                return Error{"date-time", "`T` between date and time"};
            }
            break;
        }
        case TokenKind::Colon:
            // the digits were the hour: start over
            lexer = Lexer{s};
            has_time = true;
            break;
        case TokenKind::End:
            return Error{{}, "`-` (YYYY-MM) or `:` (HH:MM)"};
        default:
            return Error{{}, "`-` (YYYY-MM) or `:` (HH:MM)"};
    }

    if (has_time)
    {
        auto time = parse_time(lexer);
        _TRY(time);
        res.time = time.unwrap_unchecked();
    }

    if (res.date && res.time)
    {
        switch (const auto token = lexer.next(); token.kind)
        {
            case TokenKind::End:
                break;
            case TokenKind::Z:
                res.offset = Offset::z();
                break;
            case TokenKind::Plus:
            case TokenKind::Dash:
            {
                auto offset = parse_custom_offset(token.kind == TokenKind::Dash, lexer);
                _TRY(offset);
                res.offset = offset.unwrap_unchecked();
                break;
            }
            default:
                return Error{"offset", "`Z`, +OFFSET, -OFFSET"};
        }
    }

    // nothing may follow
    if (lexer.peek().kind != TokenKind::End)
    {
        return Error{};
    }
    return res;
}

auto Datetime::type_name() const -> Str
{
    if (date && time)
    {
        return offset ? "offset datetime" : "local datetime";
    }
    ib::assert_((date || time) && !offset, "Datetime::type_name: unsupported datetime combination");
    return date ? Date::type_name() : Time::type_name();
}

auto Datetime::cmp(const Datetime& other) const -> i32
{
    if (const auto ord = cmp_opt(date, other.date); ord != 0)
    {
        return ord;
    }
    if (const auto ord = cmp_opt(time, other.time); ord != 0)
    {
        return ord;
    }
    return cmp_opt(offset, other.offset);
}

void Datetime::fmt(fmt::Formatter& f) const
{
    if (date)
    {
        date->fmt(f);
    }
    if (time)
    {
        if (date)
        {
            f.write_str("T");
        }
        time->fmt(f);
    }
    if (offset)
    {
        offset->fmt(f);
    }
}

}  // namespace ib::toml_datetime
