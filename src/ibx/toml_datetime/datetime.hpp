// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_datetime/src/datetime.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"

namespace ib::toml_datetime
{

struct Datetime;

/// why a text is not a datetime
struct DatetimeParseError
{
    // what was being parsed, and what was expected instead. empty if there is nothing to say
    Str what{};
    Str expected{};

public:
    auto operator==(const DatetimeParseError& other) const -> bool = default;

    // trait: fmt::Display
    void fmt(fmt::Formatter& f) const;
};

/// a calendar date
struct Date
{
    u16 year = 0;
    u8 month = 0;  // 1 to 12
    u8 day = 0;    // 1 to {28, 29, 30, 31}, based on the month and the year

public:
    static constexpr auto type_name() -> Str { return "local date"; }

    auto cmp(const Date& other) const -> i32;

    auto operator==(const Date& other) const -> bool { return this->cmp(other) == 0; }

    auto operator<=>(const Date& other) const -> i32 { return this->cmp(other); }

    // trait: fmt::Display
    void fmt(fmt::Formatter& f) const;

    // trait: serde::Serialize
    auto serialize(auto& ser) const;

    // trait: serde::Deserialize
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Date>;
};

/// a time of day
struct Time
{
    u8 hour = 0;               // 0 to 23
    u8 minute = 0;             // 0 to 59
    Option<u8> second{};       // 0 to {58, 59, 60}, based on the leap second rules
    Option<u32> nanosecond{};  // 0 to 999_999_999

public:
    static constexpr auto type_name() -> Str { return "local time"; }

    auto cmp(const Time& other) const -> i32;

    auto operator==(const Time& other) const -> bool { return this->cmp(other) == 0; }

    auto operator<=>(const Time& other) const -> i32 { return this->cmp(other); }

    // trait: fmt::Display
    void fmt(fmt::Formatter& f) const;

    // trait: serde::Serialize
    auto serialize(auto& ser) const;

    // trait: serde::Deserialize
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Time>;
};

/// the difference between a local time and UTC
class Offset
{
    bool m_is_custom = false;
    i16 m_minutes = 0;

public:
    /// `Z`: UTC, without saying anything about the local time. the default
    static auto z() -> Offset { return Offset{}; }

    /// `+HH:MM` or `-HH:MM`: -1440 to 1440 minutes
    static auto custom(i16 minutes) -> Offset;

    auto is_z() const -> bool { return !m_is_custom; }

    /// the minutes of a custom offset
    auto minutes() const -> Option<i16>;

    auto cmp(const Offset& other) const -> i32;

    auto operator==(const Offset& other) const -> bool { return this->cmp(other) == 0; }

    auto operator<=>(const Offset& other) const -> i32 { return this->cmp(other); }

    // trait: fmt::Display
    void fmt(fmt::Formatter& f) const;
};

/// a TOML datetime. what it is depends on the parts that are there:
///
/// - offset datetime: `date`, `time` and `offset`
/// - local datetime: `date` and `time`
/// - local date: `date`
/// - local time: `time`
struct Datetime
{
    Option<Date> date{};
    Option<Time> time{};
    Option<Offset> offset{};

public:
    static auto from(Date date) -> Datetime;
    static auto from(Time time) -> Datetime;

    /// parses the RFC 3339 like syntax of TOML
    static auto from_str(Str s) -> Result<Datetime, DatetimeParseError>;

    /// what the parts make of this datetime, e.g. `local date`
    auto type_name() const -> Str;

    auto cmp(const Datetime& other) const -> i32;

    auto operator==(const Datetime& other) const -> bool { return this->cmp(other) == 0; }

    auto operator<=>(const Datetime& other) const -> i32 { return this->cmp(other); }

    // trait: fmt::Display
    void fmt(fmt::Formatter& f) const;

    // trait: serde::Serialize
    /// a serializer that has datetimes provides `serialize_datetime(const Datetime&)`, others get a string
    auto serialize(auto& ser) const
    {
        if constexpr (requires { ser.serialize_datetime(*this); })
        {
            return ser.serialize_datetime(*this);
        }
        else
        {
            const auto text = string::format("{}", *this);
            return ser.serialize_str(text.as_str());
        }
    }

    // trait: serde::Deserialize
    /// a deserializer that has datetimes provides `deserialize_datetime() -> Result<Datetime>`, others a string
    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Datetime>
    {
        if constexpr (requires { des.deserialize_datetime(); })
        {
            return des.deserialize_datetime();
        }
        else
        {
            auto str_res = [&]
            {
                if constexpr (requires { des.deserialize_datetime_string(); })
                {
                    return des.deserialize_datetime_string();
                }
                else
                {
                    return des.deserialize_str();
                }
            }();
            _TRY(str_res);
            auto res = Datetime::from_str(str::AsStr::as_str(str_res.unwrap_unchecked()));
            if (res.is_err())
            {
                return D::custom_error(string::format("{}", res.unwrap_err_unchecked()).as_str());
            }
            return res.unwrap_unchecked();
        }
    }
};

auto Date::serialize(auto& ser) const
{
    return Datetime::from(*this).serialize(ser);
}

auto Time::serialize(auto& ser) const
{
    return Datetime::from(*this).serialize(ser);
}

namespace detail
{

template <typename T, typename D>
auto invalid_type(const Datetime& val)
{
    const auto msg = string::format("invalid type: {}, expected {}", val.type_name(), T::type_name());
    return D::custom_error(msg.as_str());
}

}  // namespace detail

template <typename D>
auto Date::deserialize(D& des) -> D::template Result<Date>
{
    auto res = Datetime::deserialize(des);
    _TRY(res);
    const auto val = res.unwrap_unchecked();
    if (!val.date || val.time || val.offset)
    {
        return detail::invalid_type<Date, D>(val);
    }
    return *val.date;
}

template <typename D>
auto Time::deserialize(D& des) -> D::template Result<Time>
{
    auto res = Datetime::deserialize(des);
    _TRY(res);
    const auto val = res.unwrap_unchecked();
    if (!val.time || val.date || val.offset)
    {
        return detail::invalid_type<Time, D>(val);
    }
    return *val.time;
}

}  // namespace ib::toml_datetime
