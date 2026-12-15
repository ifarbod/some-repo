// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/json_reporter.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

static auto json_escaped(Str s) -> String
{
    auto res = String{};
    detail::append_json_escaped(res, s);
    return res;
}

template <typename T>
static auto json_kv(Str key, T value) -> String
{
    auto res = String{};
    detail::append_json_kv(res, key, value);
    return res;
}

IB_TEST(json_escape_leaves_plain_text_alone)
{
    ib::assert_eq(json_escaped(""), Str{""});
    ib::assert_eq(json_escaped("alloc/vec/push/4096"), Str{"alloc/vec/push/4096"});
    ib::assert_eq(json_escaped("BM_Foo<int, float>"), Str{"BM_Foo<int, float>"});
}

IB_TEST(json_escape_quotes_and_backslashes)
{
    ib::assert_eq(json_escaped("say \"hi\""), Str{"say \\\"hi\\\""});
    ib::assert_eq(json_escaped("C:\\bench\\ib-bench.exe"), Str{"C:\\\\bench\\\\ib-bench.exe"});
    ib::assert_eq(json_escaped("\\"), Str{"\\\\"});
}

IB_TEST(json_escape_control_characters)
{
    ib::assert_eq(json_escaped("a\nb"), Str{"a\\nb"});
    ib::assert_eq(json_escaped("a\tb"), Str{"a\\tb"});
    ib::assert_eq(json_escaped("a\rb"), Str{"a\\rb"});
    ib::assert_eq(json_escaped("a\bb"), Str{"a\\bb"});
    ib::assert_eq(json_escaped("a\fb"), Str{"a\\fb"});

    // the ones without a short form
    ib::assert_eq(json_escaped("a\x01z"), Str{"a\\u0001z"});
    ib::assert_eq(json_escaped("a\x1fz"), Str{"a\\u001fz"});
}

IB_TEST(json_escape_keeps_utf8)
{
    // bytes above 0x7f pass through: JSON is UTF-8, and so are the names
    ib::assert_eq(json_escaped("\xC2\xB5s"), Str{"\xC2\xB5s"});
}

IB_TEST(json_kv_string)
{
    ib::assert_eq(json_kv("name", Str{"BM_x"}), Str{"\"name\": \"BM_x\""});
    ib::assert_eq(json_kv("label", Str{"a \"b\""}), Str{"\"label\": \"a \\\"b\\\"\""});

    // a key is escaped like a value: a counter can be named anything
    ib::assert_eq(json_kv("my \"key\"", Str{"v"}), Str{"\"my \\\"key\\\"\": \"v\""});
}

IB_TEST(json_kv_bool)
{
    ib::assert_eq(json_kv("error_occurred", true), Str{"\"error_occurred\": true"});
    ib::assert_eq(json_kv("cpu_scaling_enabled", false), Str{"\"cpu_scaling_enabled\": false"});
}

IB_TEST(json_kv_integer)
{
    ib::assert_eq(json_kv("iterations", i64{1000000}), Str{"\"iterations\": 1000000"});
    ib::assert_eq(json_kv("repetition_index", i64{-1}), Str{"\"repetition_index\": -1"});
    ib::assert_eq(json_kv("zero", i64{0}), Str{"\"zero\": 0"});
}

IB_TEST(json_kv_float_has_17_significant_digits)
{
    ib::assert_eq(json_kv("real_time", 1.0), Str{"\"real_time\": 1.0000000000000000e+00"});
    ib::assert_eq(json_kv("real_time", 976562.5), Str{"\"real_time\": 9.7656250000000000e+05"});
    ib::assert_eq(json_kv("real_time", 0.0), Str{"\"real_time\": 0.0000000000000000e+00"});
    ib::assert_eq(json_kv("rate", -2.5), Str{"\"rate\": -2.5000000000000000e+00"});
    ib::assert_eq(json_kv("small", 0.0078125), Str{"\"small\": 7.8125000000000000e-03"});
}

IB_TEST(json_kv_float_reads_back_as_the_same_value)
{
    // seventeen digits name one double and no other, as long as they are the digits of its exact value: a
    // tenth is a little more than 0.1, 0.72 a little less
    ib::assert_eq(json_kv("x", 0.1), Str{"\"x\": 1.0000000000000001e-01"});
    ib::assert_eq(json_kv("x", 0.72), Str{"\"x\": 7.1999999999999997e-01"});
    ib::assert_eq(json_kv("x", 1.0 / 3.0), Str{"\"x\": 3.3333333333333331e-01"});
    ib::assert_eq(json_kv("x", 1234.5678), Str{"\"x\": 1.2345678000000000e+03"});
    ib::assert_eq(json_kv("x", 1e23), Str{"\"x\": 9.9999999999999992e+22"});
}

IB_TEST(json_kv_float_that_is_not_a_number)
{
    // not JSON, but what upstream writes
    ib::assert_eq(json_kv("x", __builtin_nan("")), Str{"\"x\": NaN"});
    ib::assert_eq(json_kv("x", __builtin_bit_cast(f64, 0x7FF0000000000000ULL)), Str{"\"x\": Infinity"});
    ib::assert_eq(json_kv("x", __builtin_bit_cast(f64, 0xFFF0000000000000ULL)), Str{"\"x\": -Infinity"});
}

}  // namespace ib::bench::test
