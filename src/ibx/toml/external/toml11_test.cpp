// Copyright (c) 2017 Toru Niina
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml11's tests/test_{get,format_integer}.cpp to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml.hpp"
#include "toml_writer.hpp"

/// what toml11 expects of its values. `toml::get<T>(value)` is `value.try_into<T>()`
namespace ib::toml::test::toml11
{

template <typename T>
static void check_get(const Value& val, const T& expected)
{
    ib::assert_eq(val.try_into<T>().unwrap(), expected);
}

IB_TEST(get_integer_like)
{
    const auto val = Value{42};
    check_get(val, i8{42});
    check_get(val, i16{42});
    check_get(val, i32{42});
    check_get(val, i64{42});
    check_get(val, u8{42});
    check_get(val, u16{42});
    check_get(val, u32{42});
    check_get(val, u64{42});
    // unlike toml11, a value that does not fit is an error
    ib::assert_eq(Value{300}.try_into<u8>().is_err(), true);
    ib::assert_eq(Value{-1}.try_into<u64>().is_err(), true);
}

IB_TEST(get_floating_like)
{
    check_get(Value{3.14}, 3.14);
    check_get(Value{3.14}, f32(3.14));
}

IB_TEST(get_array_like)
{
    const auto val = Value{toml::array(42, 54, 69, 72)};
    const auto ints = val.try_into<Vec<i32>>().unwrap();
    static constexpr i32 EXPECTED[] = {42, 54, 69, 72};
    ib::assert_eq(ints.as_slice(), Slice<const i32>{EXPECTED});

    const auto strings = Value{toml::array("foo", "bar")}.try_into<Vec<String>>().unwrap();
    ib::assert_eq(strings.len(), 2U);
    ib::assert_eq(strings[1], "bar");
}

IB_TEST(get_array_of_arrays)
{
    const auto val = Value{toml::array(toml::array(42, 54), toml::array("foo", "bar", "baz"))};
    const auto res = val.try_into<Tuple<Vec<i32>, Vec<String>>>().unwrap();
    ib::assert_eq(res.get<0>().len(), 2U);
    ib::assert_eq(res.get<0>()[1], 54);
    ib::assert_eq(res.get<1>().len(), 3U);
    ib::assert_eq(res.get<1>()[2], "baz");
}

IB_TEST(get_table_like)
{
    const auto val = Value{toml::table("key1", 1, "key2", 2, "key3", 3)};
    const auto map = val.try_into<collections::HashMap<String, i32>>().unwrap();
    ib::assert_eq(map.len(), 3U);
    ib::assert_eq(*map.get(Str{"key1"}), 1);
    ib::assert_eq(*map.get(Str{"key3"}), 3);
}

IB_TEST(get_datetime)
{
    const auto val = Value::from_str("2018-04-01").unwrap();
    const auto date = val.try_into<Date>().unwrap();
    ib::assert_eq(date.year, 2018);
    ib::assert_eq(date.month, 4);
    ib::assert_eq(date.day, 1);
    ib::assert_eq(val.try_into<Time>().is_err(), true);
}

IB_TEST(format_integer)
{
    using Format = toml_writer::TomlIntegerFormat;
    const auto text = [](Format format, i64 val)
    { return string::format("{}", toml_writer::to_toml_value(*toml_writer::TomlIntegerFormat(format).format(val))); };
    ib::assert_eq(text(Format{}.as_decimal(), 0), "0");
    ib::assert_eq(text(Format{}.as_decimal(), 1234), "1234");
    ib::assert_eq(text(Format{}.as_decimal(), -1234), "-1234");
    ib::assert_eq(text(Format{}.as_hex_lower(), 0xDEADBEEF), "0xdeadbeef");
    ib::assert_eq(text(Format{}.as_hex_upper(), 0xDEADBEEF), "0xDEADBEEF");
    ib::assert_eq(text(Format{}.as_octal(), 420), "0o644");
    ib::assert_eq(text(Format{}.as_binary(), 8), "0b1000");
}

}  // namespace ib::toml::test::toml11
