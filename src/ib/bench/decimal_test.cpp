// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/decimal.hpp"
#include "ib/bench/reporter.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

static auto f64_from_bits(u64 bits) -> f64
{
    return __builtin_bit_cast(f64, bits);
}

static auto exponent_of(f64 val, u32 precision) -> String
{
    auto res = String{};
    detail::append_exp(res, val, precision);
    return res;
}

static auto fixed_of(f64 val, u32 precision) -> String
{
    auto res = String{};
    detail::append_fixed(res, val, precision);
    return res;
}

static auto general_of(f64 val) -> String
{
    auto res = String{};
    detail::append_general(res, val);
    return res;
}

// MARK: the digits

IB_TEST(decimal_significant_digits)
{
    const auto dec = detail::decimal_significant(123.456, 4);
    ib::assert_eq(dec.as_str(), Str{"1235"});
    ib::assert_eq(dec.point, 3);
}

IB_TEST(decimal_significant_skips_the_zeros_after_the_point)
{
    // 0.00012345: three zeros follow the point, so the value is 0.12345 times ten to the power of -3
    const auto dec = detail::decimal_significant(0.00012345, 3);
    ib::assert_eq(dec.as_str(), Str{"123"});
    ib::assert_eq(dec.point, -3);

    const auto tenth = detail::decimal_significant(0.125, 2);
    ib::assert_eq(tenth.as_str(), Str{"12"});
    ib::assert_eq(tenth.point, 0);
}

IB_TEST(decimal_significant_cut_before_the_point)
{
    // the digits end before the point does: 123457 times a thousand
    const auto dec = detail::decimal_significant(123456789.0, 6);
    ib::assert_eq(dec.as_str(), Str{"123457"});
    ib::assert_eq(dec.point, 9);

    // what follows the cut decides a tie, wherever it is: the 1 at the very end, or a fraction
    ib::assert_eq(detail::decimal_significant(1250001.0, 2).as_str(), Str{"13"});
    ib::assert_eq(detail::decimal_significant(1250000.0, 2).as_str(), Str{"12"});
    ib::assert_eq(detail::decimal_significant(1250000.5, 2).as_str(), Str{"13"});
    ib::assert_eq(detail::decimal_significant(1350000.0, 2).as_str(), Str{"14"});
}

IB_TEST(decimal_significant_carries_into_a_new_digit)
{
    // 999.96 rounds to 1000: the count stays, the point moves
    const auto dec = detail::decimal_significant(999.96, 4);
    ib::assert_eq(dec.as_str(), Str{"1000"});
    ib::assert_eq(dec.point, 4);

    const auto small = detail::decimal_significant(0.0099996, 3);
    ib::assert_eq(small.as_str(), Str{"100"});
    ib::assert_eq(small.point, -1);
}

IB_TEST(decimal_significant_of_zero)
{
    const auto dec = detail::decimal_significant(0.0, 5);
    ib::assert_eq(dec.as_str(), Str{"00000"});
    ib::assert_eq(dec.point, 1);
}

IB_TEST(decimal_significant_has_every_digit_of_a_double)
{
    // 0.1 is not a tenth, and all of its 55 digits can be asked for
    const auto tenth = detail::decimal_significant(0.1, 40);
    ib::assert_eq(tenth.as_str(), Str{"1000000000000000055511151231257827021182"});
    ib::assert_eq(tenth.point, 0);

    // 2^-1074: the smallest value there is
    const auto tiny = detail::decimal_significant(f64_from_bits(1), 20);
    ib::assert_eq(tiny.as_str(), Str{"49406564584124654418"});
    ib::assert_eq(tiny.point, -323);

    // the largest one
    const auto huge = detail::decimal_significant(f64_from_bits(0x7FEFFFFFFFFFFFFFULL), 20);
    ib::assert_eq(huge.as_str(), Str{"17976931348623157081"});
    ib::assert_eq(huge.point, 309);
}

IB_TEST(decimal_significant_count_is_kept_in_bounds)
{
    ib::assert_eq(detail::decimal_significant(1.5, 0).as_str(), Str{"2"});
    ib::assert_eq(detail::decimal_significant(1.0, 1000).len, detail::Decimal::MAX_COUNT);
}

IB_TEST(decimal_fixed_digits)
{
    const auto dec = detail::decimal_fixed(123.456, 2);
    ib::assert_eq(dec.as_str(), Str{"12346"});
    ib::assert_eq(dec.point, 3);

    const auto whole = detail::decimal_fixed(123.456, 0);
    ib::assert_eq(whole.as_str(), Str{"123"});
    ib::assert_eq(whole.point, 3);
}

IB_TEST(decimal_fixed_below_one_has_no_digit_before_the_point)
{
    const auto dec = detail::decimal_fixed(0.0625, 3);
    ib::assert_eq(dec.as_str(), Str{"062"});
    ib::assert_eq(dec.point, 0);

    const auto none = detail::decimal_fixed(0.25, 0);
    ib::assert_eq(none.as_str(), Str{""});
    ib::assert_eq(none.point, 0);
}

IB_TEST(decimal_fixed_carries_into_a_new_digit)
{
    const auto dec = detail::decimal_fixed(99.996, 2);
    ib::assert_eq(dec.as_str(), Str{"10000"});
    ib::assert_eq(dec.point, 3);

    // from below one up to one
    const auto one = detail::decimal_fixed(0.996, 2);
    ib::assert_eq(one.as_str(), Str{"100"});
    ib::assert_eq(one.point, 1);

    const auto rounded = detail::decimal_fixed(0.75, 0);
    ib::assert_eq(rounded.as_str(), Str{"1"});
    ib::assert_eq(rounded.point, 1);
}

IB_TEST(decimal_fixed_of_zero)
{
    const auto dec = detail::decimal_fixed(0.0, 2);
    ib::assert_eq(dec.as_str(), Str{"00"});
    ib::assert_eq(dec.point, 0);
}

IB_TEST(decimal_fixed_largest_double)
{
    const auto dec = detail::decimal_fixed(f64_from_bits(0x7FEFFFFFFFFFFFFFULL), 2);
    ib::assert_eq(dec.len, 311U);
    ib::assert_eq(dec.point, 309);
    ib::assert_(dec.as_str().starts_with("17976931348623157081452742373170435679807056752584499659891747680315726"),
        "the digits of 2^1024 - 2^971");
    ib::assert_(dec.as_str().ends_with("12485836800"), "two zeros follow the point");
}

// MARK: the formats, against printf

struct FormatCase
{
    u64 bits;

    // "%.16e", "%.5e", "%.0f", "%.2f" and "%g" of the value with these bits, from a printf that rounds
    // correctly. The two fixed ones are left empty where they would be longer than is worth a line.
    Str exp16;
    Str exp5;
    Str fixed0;
    Str fixed2;
    Str general;
};

// clang-format off
static constexpr FormatCase FORMAT_CASES[] = {
    {0x3FF0000000000000ULL, "1.0000000000000000e+00", "1.00000e+00", "1", "1.00", "1"},
    {0x4024000000000000ULL, "1.0000000000000000e+01", "1.00000e+01", "10", "10.00", "10"},
    {0x4059000000000000ULL, "1.0000000000000000e+02", "1.00000e+02", "100", "100.00", "100"},
    {0x3FB999999999999AULL, "1.0000000000000001e-01", "1.00000e-01", "0", "0.10", "0.1"},
    {0x3FC999999999999AULL, "2.0000000000000001e-01", "2.00000e-01", "0", "0.20", "0.2"},
    {0x3FD3333333333333ULL, "2.9999999999999999e-01", "3.00000e-01", "0", "0.30", "0.3"},
    // a third
    {0x3FD5555555555555ULL, "3.3333333333333331e-01", "3.33333e-01", "0", "0.33", "0.333333"},
    // two thirds
    {0x3FE5555555555555ULL, "6.6666666666666663e-01", "6.66667e-01", "1", "0.67", "0.666667"},
    // pi
    {0x400921FB54442D18ULL, "3.1415926535897931e+00", "3.14159e+00", "3", "3.14", "3.14159"},
    // e
    {0x4005BF0A8B145769ULL, "2.7182818284590451e+00", "2.71828e+00", "3", "2.72", "2.71828"},
    {0x40934A456D5CFAADULL, "1.2345678000000000e+03", "1.23457e+03", "1235", "1234.57", "1234.57"},
    {0x3FE70A3D70A3D70AULL, "7.1999999999999997e-01", "7.20000e-01", "1", "0.72", "0.72"},
    {0x41265A0BC0000000ULL, "7.3242187500000000e+05", "7.32422e+05", "732422", "732421.88", "732422"},
    {0x411DCD6500000000ULL, "4.8828125000000000e+05", "4.88281e+05", "488281", "488281.25", "488281"},
    {0x4130000000000000ULL, "1.0485760000000000e+06", "1.04858e+06", "1048576", "1048576.00", "1.04858e+06"},
    {0x419D6F3454000000ULL, "1.2345678900000000e+08", "1.23457e+08", "123456789", "123456789.00", "1.23457e+08"},
    {0x44DFDE9F10A8D361ULL, "6.0200000000000000e+23", "6.02000e+23", "601999999999999995805696", "601999999999999995805696.00", "6.02e+23"},
    {0x01BAC9A7B3B7302FULL, "2.5000000000000000e-300", "2.50000e-300", "0", "0.00", "2.5e-300"},
    // a tie for "%.0f": to the even 0
    {0x3FE0000000000000ULL, "5.0000000000000000e-01", "5.00000e-01", "0", "0.50", "0.5"},
    // a tie for "%.0f": to the even 2
    {0x3FF8000000000000ULL, "1.5000000000000000e+00", "1.50000e+00", "2", "1.50", "1.5"},
    // a tie for "%.0f": to the even 2
    {0x4004000000000000ULL, "2.5000000000000000e+00", "2.50000e+00", "2", "2.50", "2.5"},
    // a tie for "%.0f": to the even 4
    {0x400C000000000000ULL, "3.5000000000000000e+00", "3.50000e+00", "4", "3.50", "3.5"},
    // a tie for "%.2f": to the even 0.12
    {0x3FC0000000000000ULL, "1.2500000000000000e-01", "1.25000e-01", "0", "0.12", "0.125"},
    // a tie for "%.2f": to the even 0.38
    {0x3FD8000000000000ULL, "3.7500000000000000e-01", "3.75000e-01", "0", "0.38", "0.375"},
    // a tie for "%.2f": to the even 0.62
    {0x3FE4000000000000ULL, "6.2500000000000000e-01", "6.25000e-01", "1", "0.62", "0.625"},
    // a tie for "%g" and "%.0f": to the even 976562
    {0x412DCD6500000000ULL, "9.7656250000000000e+05", "9.76562e+05", "976562", "976562.50", "976562"},
    // a tie for "%g": to the even 123456
    {0x40FE240800000000ULL, "1.2345650000000000e+05", "1.23456e+05", "123456", "123456.50", "123456"},
    // a tie for "%g": to the even 123458
    {0x40FE241800000000ULL, "1.2345750000000000e+05", "1.23458e+05", "123458", "123457.50", "123458"},
    // 2^51 + 0.5, a tie for "%.0f"
    {0x4320000000000001ULL, "2.2517998136852485e+15", "2.25180e+15", "2251799813685248", "2251799813685248.50", "2.2518e+15"},
    // below 2.675 in binary
    {0x4005666666666666ULL, "2.6749999999999998e+00", "2.67500e+00", "3", "2.67", "2.675"},
    // below 1.005 in binary
    {0x3FF0147AE147AE14ULL, "1.0049999999999999e+00", "1.00500e+00", "1", "1.00", "1.005"},
    // above 0.045 in binary
    {0x3FA70A3D70A3D70AULL, "4.4999999999999998e-02", "4.50000e-02", "0", "0.04", "0.045"},
    // below 99999.95 in binary
    {0x40F869FF33333333ULL, "9.9999949999999997e+04", "9.99999e+04", "100000", "99999.95", "99999.9"},
    {0x3FF7333333333333ULL, "1.4500000000000000e+00", "1.45000e+00", "1", "1.45", "1.45"},
    {0x4020B0A3D70A3D71ULL, "8.3450000000000006e+00", "8.34500e+00", "8", "8.35", "8.345"},
    // rounds up to seven digits: "%g" switches to the exponent
    {0x412E847F00000000ULL, "9.9999950000000000e+05", "1.00000e+06", "1000000", "999999.50", "1e+06"},
    {0x416312CF60000000ULL, "9.9999950000000000e+06", "1.00000e+07", "9999995", "9999995.00", "1e+07"},
    {0x3FEFFFFFFFFFDCD1ULL, "9.9999999999900002e-01", "1.00000e+00", "1", "1.00", "1"},
    {0x4023FFFFF29406B3ULL, "9.9999996000000007e+00", "1.00000e+01", "10", "10.00", "10"},
    {0x4058FFAE147AE148ULL, "9.9995000000000005e+01", "9.99950e+01", "100", "100.00", "99.995"},
    {0x3FEFD70A3D70A3D7ULL, "9.9500000000000000e-01", "9.95000e-01", "1", "0.99", "0.995"},
    // the largest value below one
    {0x3FEFFFFFFFFFFFFFULL, "9.9999999999999989e-01", "1.00000e+00", "1", "1.00", "1"},
    {0x4023FFFFFFFFFFFFULL, "9.9999999999999982e+00", "1.00000e+01", "10", "10.00", "10"},
    {0x3F1A36E2EB1C432DULL, "1.0000000000000000e-04", "1.00000e-04", "0", "0.00", "0.0001"},
    {0x3F1A36E20F35445EULL, "9.9999950000000001e-05", "1.00000e-04", "0", "0.00", "0.0001"},
    {0x3EE4F8B588E368F1ULL, "1.0000000000000001e-05", "1.00000e-05", "0", "0.00", "1e-05"},
    {0x3F202E85BE111841ULL, "1.2345678900000000e-04", "1.23457e-04", "0", "0.00", "0.000123457"},
    {0x40F86A0000000000ULL, "1.0000000000000000e+05", "1.00000e+05", "100000", "100000.00", "100000"},
    {0x412E847E00000000ULL, "9.9999900000000000e+05", "9.99999e+05", "999999", "999999.00", "999999"},
    {0x412E848000000000ULL, "1.0000000000000000e+06", "1.00000e+06", "1000000", "1000000.00", "1e+06"},
    // the smallest subnormal
    {0x0000000000000001ULL, "4.9406564584124654e-324", "4.94066e-324", "0", "0.00", "4.94066e-324"},
    // the largest subnormal
    {0x000FFFFFFFFFFFFFULL, "2.2250738585072009e-308", "2.22507e-308", "0", "0.00", "2.22507e-308"},
    // the smallest normal
    {0x0010000000000000ULL, "2.2250738585072014e-308", "2.22507e-308", "0", "0.00", "2.22507e-308"},
    // the largest double
    {0x7FEFFFFFFFFFFFFFULL, "1.7976931348623157e+308", "1.79769e+308", "", "", "1.79769e+308"},
    // the gap after one
    {0x3CB0000000000000ULL, "2.2204460492503131e-16", "2.22045e-16", "0", "0.00", "2.22045e-16"},
    // the value after one
    {0x3FF0000000000001ULL, "1.0000000000000002e+00", "1.00000e+00", "1", "1.00", "1"},
    // 2^53
    {0x4340000000000000ULL, "9.0071992547409920e+15", "9.00720e+15", "9007199254740992", "9007199254740992.00", "9.0072e+15"},
    // 2^53 + 2
    {0x4340000000000001ULL, "9.0071992547409940e+15", "9.00720e+15", "9007199254740994", "9007199254740994.00", "9.0072e+15"},
    {0x430C6BF526340000ULL, "1.0000000000000000e+15", "1.00000e+15", "1000000000000000", "1000000000000000.00", "1e+15"},
    {0x4341C37937E08000ULL, "1.0000000000000000e+16", "1.00000e+16", "10000000000000000", "10000000000000000.00", "1e+16"},
    {0x4376345785D8A000ULL, "1.0000000000000000e+17", "1.00000e+17", "100000000000000000", "100000000000000000.00", "1e+17"},
    // the largest power of ten that is exact
    {0x4480F0CF064DD592ULL, "1.0000000000000000e+22", "1.00000e+22", "10000000000000000000000", "10000000000000000000000.00", "1e+22"},
    // not exact
    {0x44B52D02C7E14AF6ULL, "9.9999999999999992e+22", "1.00000e+23", "99999999999999991611392", "99999999999999991611392.00", "1e+23"},
    {0x437B69B4BA630F35ULL, "1.2345678901234568e+17", "1.23457e+17", "123456789012345680", "123456789012345680.00", "1.23457e+17"},
    {0x4011666666666666ULL, "4.3499999999999996e+00", "4.35000e+00", "4", "4.35", "4.35"},
    {0x3E7AD7F29ABCAF48ULL, "9.9999999999999995e-08", "1.00000e-07", "0", "0.00", "1e-07"},
    {0x3E8421F5F40D8376ULL, "1.4999999999999999e-07", "1.50000e-07", "0", "0.00", "1.5e-07"},
    {0x3DDB7CDFD9D7BDBBULL, "1.0000000000000000e-10", "1.00000e-10", "0", "0.00", "1e-10"},
    {0x2B3147F19DD7EB02ULL, "1.2344999999999999e-100", "1.23450e-100", "0", "0.00", "1.2345e-100"},
    {0x69A9CE4AEADF0B81ULL, "9.8765432100000005e+200", "9.87654e+200", "", "", "9.87654e+200"},
    {0x3122E2367C314056ULL, "5.3438818371699641e-72", "5.34388e-72", "0", "0.00", "5.34388e-72"},
    {0x1516DD9DA2D75354ULL, "4.4513038260362496e-207", "4.45130e-207", "0", "0.00", "4.4513e-207"},
    {0x0890540AEC10AB7CULL, "1.9780834450349398e-267", "1.97808e-267", "0", "0.00", "1.97808e-267"},
    {0x043B9D6BD7BC0936ULL, "2.8336620828128378e-288", "2.83366e-288", "0", "0.00", "2.83366e-288"},
    {0x22589FD917C9D750ULL, "3.1552068884773727e-143", "3.15521e-143", "0", "0.00", "3.15521e-143"},
    {0x2DA64DBD3FA705EDULL, "8.7592636415769323e-89", "8.75926e-89", "0", "0.00", "8.75926e-89"},
    {0x29EBBB661BF4362CULL, "9.4465485160301560e-107", "9.44655e-107", "0", "0.00", "9.44655e-107"},
    {0x30094A3FCE32AB89ULL, "2.7301126809096288e-77", "2.73011e-77", "0", "0.00", "2.73011e-77"},
    {0x243E78D47B453AC1ULL, "4.1924007612971213e-134", "4.19240e-134", "0", "0.00", "4.1924e-134"},
    {0x150F6F0372CA0F4AULL, "3.0596218884485218e-207", "3.05962e-207", "0", "0.00", "3.05962e-207"},
    {0x21AC4DDD103C7DD0ULL, "1.7708521583748843e-146", "1.77085e-146", "0", "0.00", "1.77085e-146"},
    {0x24BBE89AF8BC7A40ULL, "9.8296982798182582e-132", "9.82970e-132", "0", "0.00", "9.8297e-132"},
    {0x4067FAD5A43F5773ULL, "1.9183857929583937e+02", "1.91839e+02", "192", "191.84", "191.839"},
    {0x408626E624F5C21BULL, "7.0886237518309224e+02", "7.08862e+02", "709", "708.86", "708.862"},
    {0x407861A05FE1B00AULL, "3.9010165393981208e+02", "3.90102e+02", "390", "390.10", "390.102"},
    {0x4062164C2CE04982ULL, "1.4469679874235231e+02", "1.44697e+02", "145", "144.70", "144.697"},
    {0x408CA55473341E4EULL, "9.1666623535840495e+02", "9.16666e+02", "917", "916.67", "916.666"},
    {0x4076B8588DF9667CULL, "3.6352161977216724e+02", "3.63522e+02", "364", "363.52", "363.522"},
    {0x4056499389F3907EULL, "8.9149630058151132e+01", "8.91496e+01", "89", "89.15", "89.1496"},
    {0x407A5DDCFEE185EAULL, "4.2186645401091539e+02", "4.21866e+02", "422", "421.87", "421.866"},
    {0x40815D1F9D16C726ULL, "5.5564043634219411e+02", "5.55640e+02", "556", "555.64", "555.64"},
    {0x406D82AB93C240BCULL, "2.3608344448032392e+02", "2.36083e+02", "236", "236.08", "236.083"},
    {0x406BC93BC56D1F8FULL, "2.2228854628861561e+02", "2.22289e+02", "222", "222.29", "222.289"},
    {0x406DAA7364CDE387ULL, "2.3732658615315106e+02", "2.37327e+02", "237", "237.33", "237.327"},
};
// clang-format on

IB_TEST(decimal_formats_match_printf)
{
    for (const auto& c : FORMAT_CASES)
    {
        const auto val = f64_from_bits(c.bits);
        ib::assert_eq(exponent_of(val, 16), c.exp16);
        ib::assert_eq(exponent_of(val, 5), c.exp5);
        ib::assert_eq(general_of(val), c.general);
        if (!c.fixed2.is_empty())
        {
            ib::assert_eq(fixed_of(val, 0), c.fixed0);
            ib::assert_eq(fixed_of(val, 2), c.fixed2);
        }
    }
}

IB_TEST(decimal_formats_round_a_tie_to_the_even_digit)
{
    // the cases a format that computes in floating point gets wrong
    ib::assert_eq(fixed_of(0.5, 0), Str{"0"});
    ib::assert_eq(fixed_of(1.5, 0), Str{"2"});
    ib::assert_eq(fixed_of(2.5, 0), Str{"2"});
    ib::assert_eq(fixed_of(976562.5, 0), Str{"976562"});
    ib::assert_eq(fixed_of(0.125, 2), Str{"0.12"});
    ib::assert_eq(fixed_of(0.375, 2), Str{"0.38"});
    ib::assert_eq(general_of(976562.5), Str{"976562"});
    ib::assert_eq(general_of(976.5625), Str{"976.562"});
    ib::assert_eq(exponent_of(2.5, 0), Str{"2e+00"});
    ib::assert_eq(exponent_of(3.5, 0), Str{"4e+00"});
}

IB_TEST(decimal_formats_of_zero)
{
    ib::assert_eq(exponent_of(0.0, 16), Str{"0.0000000000000000e+00"});
    ib::assert_eq(exponent_of(0.0, 0), Str{"0e+00"});
    ib::assert_eq(fixed_of(0.0, 0), Str{"0"});
    ib::assert_eq(fixed_of(0.0, 3), Str{"0.000"});
    ib::assert_eq(general_of(0.0), Str{"0"});
}

IB_TEST(decimal_formats_keep_the_sign)
{
    ib::assert_eq(exponent_of(-1.5, 2), Str{"-1.50e+00"});
    ib::assert_eq(fixed_of(-1.5, 2), Str{"-1.50"});
    ib::assert_eq(general_of(-1.5), Str{"-1.5"});

    // of a zero too, and of what rounds to one, as printf does
    ib::assert_eq(exponent_of(-0.0, 2), Str{"-0.00e+00"});
    ib::assert_eq(fixed_of(-0.0, 2), Str{"-0.00"});
    ib::assert_eq(general_of(-0.0), Str{"-0"});
    ib::assert_eq(fixed_of(-0.001, 2), Str{"-0.00"});
}

IB_TEST(decimal_formats_exponent_has_at_least_two_digits)
{
    ib::assert_eq(exponent_of(1.0, 1), Str{"1.0e+00"});
    ib::assert_eq(exponent_of(1e9, 1), Str{"1.0e+09"});
    ib::assert_eq(exponent_of(1e-9, 1), Str{"1.0e-09"});
    ib::assert_eq(exponent_of(1e99, 1), Str{"1.0e+99"});
    ib::assert_eq(exponent_of(1e100, 1), Str{"1.0e+100"});
    ib::assert_eq(exponent_of(1e-100, 1), Str{"1.0e-100"});
    ib::assert_eq(exponent_of(f64_from_bits(1), 1), Str{"4.9e-324"});
}

IB_TEST(decimal_formats_not_a_number)
{
    const auto inf = f64_from_bits(0x7FF0000000000000ULL);
    const auto nan = __builtin_nan("");

    ib::assert_eq(exponent_of(inf, 3), Str{"inf"});
    ib::assert_eq(exponent_of(-inf, 3), Str{"-inf"});
    ib::assert_eq(exponent_of(nan, 3), Str{"nan"});
    ib::assert_eq(fixed_of(inf, 3), Str{"inf"});
    ib::assert_eq(fixed_of(-inf, 3), Str{"-inf"});
    ib::assert_eq(fixed_of(nan, 3), Str{"nan"});
    ib::assert_eq(general_of(inf), Str{"inf"});
    ib::assert_eq(general_of(-inf), Str{"-inf"});
    ib::assert_eq(general_of(nan), Str{"nan"});
}

}  // namespace ib::bench::test
