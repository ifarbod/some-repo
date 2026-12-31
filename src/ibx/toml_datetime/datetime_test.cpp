// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_datetime/tests/{display,parse}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/serde/json.hpp"
#include "ib/test/test.hpp"
#include "toml_datetime.hpp"

namespace ib::toml_datetime::test
{

static void check_display(const Datetime& input, Str expected)
{
    const auto actual = string::format("{}", input);
    ib::assert_eq(actual, expected);
    ib::assert_eq(Datetime::from_str(actual.as_str()).unwrap(), input);
}

static void check_err(Str input, Str expected)
{
    auto res = Datetime::from_str(input);
    ib::assert_(res.is_err(), "`{}` was accepted", input);
    ib::assert_eq(string::format("{}", mem::move(res).unwrap_err()), expected);
}

// MARK: display.rs

IB_TEST(display_time_without_seconds)
{
    check_display(Datetime::from(Time{13, 37}), "13:37");
}

IB_TEST(display_time_without_seconds_with_nanoseconds)
{
    // the seconds are there after parsing it again, everything else is a round trip
    const auto text = string::format("{}", Datetime::from(Time{13, 37, {}, 5U}));
    ib::assert_eq(text, "13:37:00.000000005");
    ib::assert_eq(Datetime::from_str(text.as_str()).unwrap(), Datetime::from(Time{13, 37, u8{0}, 5U}));
}

IB_TEST(display_time_with_zero_seconds_and_nanoseconds)
{
    check_display(Datetime::from(Time{13, 37, u8{0}, 0U}), "13:37:00.0");
}

IB_TEST(display_datetime_without_seconds)
{
    check_display(Datetime{Date{1979, 5, 27}, Time{7, 32}, Offset::z()}, "1979-05-27T07:32Z");
}

// MARK: parse.rs

IB_TEST(parse_only_t)
{
    check_err("T", "invalid datetime, expected year or hour");
}

IB_TEST(parse_only_tz)
{
    check_err("TZ", "invalid datetime, expected year or hour");
}

IB_TEST(parse_only_tz_dot)
{
    check_err("TZ.", "invalid datetime, expected year or hour");
}

IB_TEST(parse_time_without_seconds)
{
    ib::assert_eq(Datetime::from_str("13:37").unwrap(), Datetime::from(Time{13, 37}));
}

IB_TEST(parse_time_without_seconds_with_nanoseconds)
{
    check_err("13:37.0", "invalid datetime");
}

IB_TEST(parse_datetime_without_seconds)
{
    ib::assert_eq(
        Datetime::from_str("1979-05-27 07:32Z").unwrap(), Datetime{Date{1979, 5, 27}, Time{7, 32}, Offset::z()});
}

// MARK: ib

IB_TEST(parse_forms)
{
    check_display(Datetime{Date{1979, 5, 27}, Time{7, 32, u8{1}}, Offset::z()}, "1979-05-27T07:32:01Z");
    check_display(Datetime{Date{1979, 5, 27}, Time{0, 32, u8{0}, 999999000U}, Offset::custom(-420)},
        "1979-05-27T00:32:00.999999-07:00");
    check_display(
        Datetime{Date{1979, 5, 27}, Time{0, 32, u8{0}}, Offset::custom(5 * 60 + 30)}, "1979-05-27T00:32:00+05:30");
    check_display(Datetime{Date{1979, 5, 27}, Time{7, 32, u8{0}}, {}}, "1979-05-27T07:32:00");
    check_display(Datetime::from(Date{7, 1, 2}), "0007-01-02");

    // separators in lower case, or a space
    const auto expected = Datetime{Date{1979, 5, 27}, Time{7, 32, u8{0}}, Offset::z()};
    ib::assert_eq(Datetime::from_str("1979-05-27t07:32:00z").unwrap(), expected);
    ib::assert_eq(Datetime::from_str("1979-05-27 07:32:00Z").unwrap(), expected);

    // more than nanoseconds is truncated
    ib::assert_eq(Datetime::from_str("00:00:00.9999999999999").unwrap(), Datetime::from(Time{0, 0, u8{0}, 999999999U}));
    // leap second
    ib::assert_eq(Datetime::from_str("23:59:60").unwrap(), Datetime::from(Time{23, 59, u8{60}}));
}

IB_TEST(parse_leap_years)
{
    ib::assert_eq(Datetime::from_str("2000-02-29").is_ok(), true);
    ib::assert_eq(Datetime::from_str("2024-02-29").is_ok(), true);
    check_err("1900-02-29", "invalid date, expected day between 01 and 28");
    check_err("2023-02-29", "invalid date, expected day between 01 and 28");
    check_err("2024-02-30", "invalid date, expected day between 01 and 29");
}

IB_TEST(parse_errors)
{
    check_err("", "invalid datetime, expected year or hour");
    check_err("1979", "invalid datetime, expected `-` (YYYY-MM) or `:` (HH:MM)");
    check_err("1979T", "invalid datetime, expected `-` (YYYY-MM) or `:` (HH:MM)");
    check_err("1979-", "invalid date, expected month");
    check_err("1979-05", "invalid date, expected `-` (MM-DD)");
    check_err("1979-05-", "invalid date, expected day");
    check_err("79-05-27", "invalid date, expected a four-digit year (YYYY)");
    check_err("1979-5-27", "invalid date, expected a two-digit month (MM)");
    check_err("1979-05-7", "invalid date, expected a two-digit day (DD)");
    check_err("1979-13-27", "invalid date, expected month between 01 and 12");
    check_err("1979-04-31", "invalid date, expected day between 01 and 30");
    check_err("1979-01-00", "invalid date, expected day between 01 and 31");
    check_err("1979-05-27x", "invalid date-time, expected `T` between date and time");
    check_err("1979-05-27T", "invalid time, expected hour");
    check_err("07", "invalid datetime, expected `-` (YYYY-MM) or `:` (HH:MM)");
    check_err("07:", "invalid time, expected minute");
    check_err("07:32:", "invalid time, expected second");
    check_err("07:32:00.", "invalid time, expected nanosecond");
    check_err("7:32", "invalid time, expected a two-digit hour (HH)");
    check_err("07:3", "invalid time, expected a two-digit minute (MM)");
    check_err("07:32:0", "invalid time, expected a two-digit second (SS)");
    check_err("24:00", "invalid time, expected hour between 00 and 23");
    check_err("00:60", "invalid time, expected minute between 00 and 59");
    check_err("00:00:61", "invalid time, expected second between 00 and 60");
    check_err("00:00:00Z", "invalid datetime");
    check_err("1979-05-27T07:32x", "invalid offset, expected `Z`, +OFFSET, -OFFSET");
    check_err("1979-05-27T07:32+", "invalid offset, expected hour");
    check_err("1979-05-27T07:32+01", "invalid offset, expected `:` (HH:MM)");
    check_err("1979-05-27T07:32+01:", "invalid offset, expected minute");
    check_err("1979-05-27T07:32+1:00", "invalid offset, expected a two-digit hour (HH)");
    check_err("1979-05-27T07:32+01:0", "invalid offset, expected a two-digit minute (MM)");
    check_err("1979-05-27T07:32+24:00", "invalid offset, expected hours between 00 and 23");
    check_err("1979-05-27T07:32+01:60", "invalid offset, expected minutes between 00 and 59");
    check_err("1979-05-27T07:32Zx", "invalid datetime");
}

IB_TEST(order)
{
    const auto a = Datetime::from_str("1979-05-27").unwrap();
    const auto b = Datetime::from_str("1979-05-28").unwrap();
    const auto c = Datetime::from_str("1979-05-28T00:00").unwrap();
    const auto d = Datetime::from_str("1979-05-28T00:00:00").unwrap();
    const auto e = Datetime::from_str("1979-05-28T00:00:00Z").unwrap();
    const auto f = Datetime::from_str("1979-05-28T00:00:00-01:00").unwrap();
    ib::assert_(a < b && b < c && c < d && d < e && e < f, "wrong order");
    ib::assert_(Datetime::from_str("00:00").unwrap() < a, "no date is less than a date");
}

IB_TEST(json)
{
    using serde::json::Deserializer;

    const auto val = Datetime::from_str("1979-05-27T07:32:00Z").unwrap();
    ib::assert_eq(serde::json::to_string(val), "\"1979-05-27T07:32:00Z\"");
    ib::assert_eq(serde::json::to_string(Date{1979, 5, 27}), "\"1979-05-27\"");
    ib::assert_eq(serde::json::to_string(Time{7, 32}), "\"07:32\"");

    auto des = Deserializer::from_str("\"1979-05-27T07:32:00Z\"");
    ib::assert_eq(des.deserialize_any<Datetime>().unwrap(), val);
    des = Deserializer::from_str("\"1979-05-27\"");
    ib::assert_eq(des.deserialize_any<Date>().unwrap(), Date{1979, 5, 27});
    des = Deserializer::from_str("\"1979-05-27\"");
    ib::assert_eq(des.deserialize_any<Time>().is_err(), true);
    des = Deserializer::from_str("\"1979\"");
    ib::assert_eq(des.deserialize_any<Datetime>().is_err(), true);
}

}  // namespace ib::toml_datetime::test
