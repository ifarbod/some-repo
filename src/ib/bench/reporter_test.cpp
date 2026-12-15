// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: the human-readable number cases are ported from Google Benchmark's test/string_util_gtest.cc to the
// ib standard library (no STL); the other tests are new. See docs/THIRD_PARTY.md.

#include "ib/bench/reporter.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

static auto general(f64 val) -> String
{
    auto res = String{};
    detail::append_general(res, val);
    return res;
}

static auto fixed(f64 val, u32 precision) -> String
{
    auto res = String{};
    detail::append_fixed(res, val, precision);
    return res;
}

static auto fixed(f64 val, u32 precision, usize width) -> String
{
    auto res = String{};
    detail::append_fixed(res, val, precision, width);
    return res;
}

static auto exponent(f64 val, u32 precision) -> String
{
    auto res = String{};
    detail::append_exp(res, val, precision);
    return res;
}

// MARK: "%g"

IB_TEST(format_general_whole_numbers)
{
    ib::assert_eq(general(0.0), Str{"0"});
    ib::assert_eq(general(1.0), Str{"1"});
    ib::assert_eq(general(42.0), Str{"42"});
    ib::assert_eq(general(999.0), Str{"999"});
    ib::assert_eq(general(1000.0), Str{"1000"});
    ib::assert_eq(general(123456.0), Str{"123456"});
    ib::assert_eq(general(-7.0), Str{"-7"});
}

IB_TEST(format_general_drops_trailing_zeros)
{
    ib::assert_eq(general(1.5), Str{"1.5"});
    ib::assert_eq(general(1.024), Str{"1.024"});
    ib::assert_eq(general(0.25), Str{"0.25"});
    ib::assert_eq(general(100.5), Str{"100.5"});
    ib::assert_eq(general(-2.75), Str{"-2.75"});
    ib::assert_eq(general(3600.0), Str{"3600"});
    ib::assert_eq(general(2900.5), Str{"2900.5"});
}

IB_TEST(format_general_keeps_six_significant_digits)
{
    ib::assert_eq(general(1.048576), Str{"1.04858"});
    ib::assert_eq(general(953.67431640625), Str{"953.674"});
    ib::assert_eq(general(1.073741824), Str{"1.07374"});
    ib::assert_eq(general(3.14159265358979), Str{"3.14159"});
    ib::assert_eq(general(1.0 / 3.0), Str{"0.333333"});
    ib::assert_eq(general(2.0 / 3.0), Str{"0.666667"});
    ib::assert_eq(general(123456.7), Str{"123457"});
    ib::assert_eq(general(0.999999), Str{"0.999999"});
}

IB_TEST(format_general_small_numbers)
{
    ib::assert_eq(general(0.1), Str{"0.1"});
    ib::assert_eq(general(0.0089), Str{"0.0089"});
    ib::assert_eq(general(0.00089), Str{"0.00089"});
    ib::assert_eq(general(0.0001), Str{"0.0001"});
    ib::assert_eq(general(0.000123456), Str{"0.000123456"});
}

IB_TEST(format_general_switches_to_an_exponent)
{
    // below 10^-4, and from 10^6 on
    ib::assert_eq(general(0.00001), Str{"1e-05"});
    ib::assert_eq(general(0.000089), Str{"8.9e-05"});
    ib::assert_eq(general(1.5e-7), Str{"1.5e-07"});
    ib::assert_eq(general(1000000.0), Str{"1e+06"});
    ib::assert_eq(general(1048576.0), Str{"1.04858e+06"});
    ib::assert_eq(general(123456789.0), Str{"1.23457e+08"});
    ib::assert_eq(general(6.02e23), Str{"6.02e+23"});
    ib::assert_eq(general(2.5e-300), Str{"2.5e-300"});
    ib::assert_eq(general(-1e10), Str{"-1e+10"});

    // rounding up to six digits can carry into the next decade
    ib::assert_eq(general(999999.6), Str{"1e+06"});
    ib::assert_eq(general(9.9999996), Str{"10"});
}

IB_TEST(format_general_not_a_number)
{
    ib::assert_eq(general(__builtin_nan("")), Str{"nan"});
    ib::assert_eq(general(__builtin_bit_cast(f64, 0x7FF0000000000000ULL)), Str{"inf"});
    ib::assert_eq(general(__builtin_bit_cast(f64, 0xFFF0000000000000ULL)), Str{"-inf"});
}

// MARK: "%.Nf" and "%.Ne"

IB_TEST(format_fixed)
{
    ib::assert_eq(fixed(0.5, 3), Str{"0.500"});
    ib::assert_eq(fixed(3.14159, 2), Str{"3.14"});
    ib::assert_eq(fixed(2.675, 1), Str{"2.7"});
    ib::assert_eq(fixed(123.0, 0), Str{"123"});
    ib::assert_eq(fixed(-1.26, 1), Str{"-1.3"});
    ib::assert_eq(fixed(0.0, 2), Str{"0.00"});
    ib::assert_eq(fixed(99.999, 1), Str{"100.0"});
}

IB_TEST(format_fixed_in_a_width)
{
    ib::assert_eq(fixed(0.5, 3, 10), Str{"     0.500"});
    ib::assert_eq(fixed(1234.0, 0, 10), Str{"      1234"});
    ib::assert_eq(fixed(-2.5, 1, 6), Str{"  -2.5"});

    // a number that needs more than the width is not cut
    ib::assert_eq(fixed(123456.789, 2, 4), Str{"123456.79"});
}

IB_TEST(format_exponent)
{
    ib::assert_eq(exponent(12345678901.0, 4), Str{"1.2346e+10"});
    ib::assert_eq(exponent(0.0089, 2), Str{"8.90e-03"});
    ib::assert_eq(exponent(1.0, 16), Str{"1.0000000000000000e+00"});
    ib::assert_eq(exponent(0.5, 16), Str{"5.0000000000000000e-01"});
    ib::assert_eq(exponent(976562.5, 16), Str{"9.7656250000000000e+05"});
    ib::assert_eq(exponent(-250.0, 3), Str{"-2.500e+02"});
}

IB_TEST(format_padding)
{
    auto left = String{};
    detail::append_left(left, "ab", 5);
    left.push('|');
    ib::assert_eq(left, Str{"ab   |"});

    auto right = String{};
    detail::append_right(right, "ab", 5);
    right.push('|');
    ib::assert_eq(right, Str{"   ab|"});

    // a text that is wider than the column is kept whole
    auto wide = String{};
    detail::append_left(wide, "abcdef", 3);
    detail::append_right(wide, "ghijkl", 3);
    ib::assert_eq(wide, Str{"abcdefghijkl"});
}

// MARK: human-readable numbers (string_util_gtest.cc)

struct HumanReadableCase
{
    f64 value;
    Counter::OneK one_k;
    Str expected;
};

IB_TEST(human_readable_number)
{
    const HumanReadableCase cases[] = {
        {0.0, Counter::OneK::Is1024, "0"},
        {999.0, Counter::OneK::Is1024, "999"},
        {1000.0, Counter::OneK::Is1024, "1000"},
        {1024.0, Counter::OneK::Is1024, "1Ki"},
        {1024 * 1024.0, Counter::OneK::Is1024, "1Mi"},
        {1000 * 1000 * 1000.0, Counter::OneK::Is1024, "953.674Mi"},
        {1024 * 1024 * 1024.0, Counter::OneK::Is1024, "1Gi"},
        {0.0, Counter::OneK::Is1000, "0"},
        {999.0, Counter::OneK::Is1000, "999"},
        {1000.0, Counter::OneK::Is1000, "1k"},
        {1024.0, Counter::OneK::Is1000, "1.024k"},
        {1000 * 1000.0, Counter::OneK::Is1000, "1M"},
        {1024 * 1024.0, Counter::OneK::Is1000, "1.04858M"},
        {1000 * 1000 * 1000.0, Counter::OneK::Is1000, "1G"},
        {1024 * 1024 * 1024.0, Counter::OneK::Is1000, "1.07374G"},
    };
    for (const auto& c : cases)
    {
        ib::assert_eq(detail::human_readable_number(c.value, c.one_k), c.expected);
    }
}

IB_TEST(human_readable_number_on_a_rounding_tie)
{
    // 10^6 / 1024 is 976.5625 exactly: the sixth digit sits on a tie, which printf implementations round
    // differently. Upstream accepts any last digit for this case, and so does this test.
    const auto text = detail::human_readable_number(1000 * 1000.0, Counter::OneK::Is1024);
    ib::assert_eq(text.len(), 9U);
    ib::assert_(text.starts_with("976.56"), "the first five digits do not depend on the tie");
    ib::assert_(text.ends_with("Ki"), "the prefix is Ki");
}

IB_TEST(human_readable_number_small)
{
    // below 0.01 a value is scaled up, the prefixes are the SI ones whatever "k" means
    ib::assert_eq(detail::human_readable_number(0.5, Counter::OneK::Is1000), Str{"0.5"});
    ib::assert_eq(detail::human_readable_number(0.01, Counter::OneK::Is1000), Str{"0.01"});
    ib::assert_eq(detail::human_readable_number(0.001, Counter::OneK::Is1000), Str{"1m"});
    ib::assert_eq(detail::human_readable_number(0.0025, Counter::OneK::Is1000), Str{"2.5m"});
    ib::assert_eq(detail::human_readable_number(1e-6, Counter::OneK::Is1000), Str{"1u"});
    ib::assert_eq(detail::human_readable_number(3e-9, Counter::OneK::Is1000), Str{"3n"});
    ib::assert_eq(detail::human_readable_number(1.0 / 1024.0, Counter::OneK::Is1024), Str{"1m"});
}

IB_TEST(human_readable_number_negative)
{
    ib::assert_eq(detail::human_readable_number(-1500.0, Counter::OneK::Is1000), Str{"-1.5k"});
    ib::assert_eq(detail::human_readable_number(-0.5, Counter::OneK::Is1000), Str{"-0.5"});
}

IB_TEST(human_readable_number_stringify_exponent)
{
    const HumanReadableCase cases[] = {
        // base 1024, positive powers
        {0.0, Counter::OneK::Is1024, "0*2^0"},
        {999.0, Counter::OneK::Is1024, "999*2^0"},
        {1000.0, Counter::OneK::Is1024, "1000*2^0"},
        {1024.0, Counter::OneK::Is1024, "1*2^10"},
        {1024 * 1024.0, Counter::OneK::Is1024, "1*2^20"},
        {1000 * 1000 * 1000.0, Counter::OneK::Is1024, "953.674*2^20"},
        {1024 * 1024 * 1024.0, Counter::OneK::Is1024, "1*2^30"},
        // base 1024, negative powers
        {1.0 / 1024.0, Counter::OneK::Is1024, "1*2^-10"},
        {1.0 / (1024.0 * 1024.0), Counter::OneK::Is1024, "1*2^-20"},
        {1.0 / (1024.0 * 1024.0 * 1024.0), Counter::OneK::Is1024, "1*2^-30"},
        {1.0 / 1000.0, Counter::OneK::Is1024, "1.024*2^-10"},
        {1.0 / (1000.0 * 1000.0), Counter::OneK::Is1024, "1.04858*2^-20"},
        {1.0 / (1000.0 * 1000.0 * 1000.0), Counter::OneK::Is1024, "1.07374*2^-30"},
        // base 1000, positive powers
        {0.0, Counter::OneK::Is1000, "0e0"},
        {999.0, Counter::OneK::Is1000, "999e0"},
        {1000.0, Counter::OneK::Is1000, "1e3"},
        {1024.0, Counter::OneK::Is1000, "1.024e3"},
        {1000 * 1000.0, Counter::OneK::Is1000, "1e6"},
        {1024 * 1024.0, Counter::OneK::Is1000, "1.04858e6"},
        {1000 * 1000 * 1000.0, Counter::OneK::Is1000, "1e9"},
        {1024 * 1024 * 1024.0, Counter::OneK::Is1000, "1.07374e9"},
        // base 1000, negative powers
        {1e-3, Counter::OneK::Is1000, "1e-3"},
        {1e-6, Counter::OneK::Is1000, "1e-6"},
        {1e-9, Counter::OneK::Is1000, "1e-9"},
        {1.0 / (1024.0 * 1024.0), Counter::OneK::Is1000, "953.674e-9"},
    };
    for (const auto& c : cases)
    {
        ib::assert_eq(detail::human_readable_number(c.value, c.one_k, true), c.expected);
    }
}

IB_TEST(human_readable_number_stringify_exponent_on_a_rounding_tie)
{
    // 976.5625 again, see above: upstream's exact expectations here are "976.562*2^10" and "976.562e-6"
    const auto binary = detail::human_readable_number(1000 * 1000.0, Counter::OneK::Is1024, true);
    ib::assert_(binary.starts_with("976.56"), "the first five digits do not depend on the tie");
    ib::assert_(binary.ends_with("*2^10"), "the exponent is ten powers of two");

    const auto decimal = detail::human_readable_number(1.0 / 1024.0, Counter::OneK::Is1000, true);
    ib::assert_(decimal.starts_with("976.56"), "the first five digits do not depend on the tie");
    ib::assert_(decimal.ends_with("e-6"), "the exponent is two powers of a thousand");
}

}  // namespace ib::bench::test
