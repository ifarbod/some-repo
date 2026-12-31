// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/core/flt.hpp"
#include "ib/test/test.hpp"

namespace ib::flt::test
{

static auto bits_of(Str s) -> u64
{
    return __builtin_bit_cast(u64, flt::parse<f64>(s).unwrap());
}

static auto bits_of_f32(Str s) -> u32
{
    return __builtin_bit_cast(u32, flt::parse<f32>(s).unwrap());
}

IB_TEST(parse_simple)
{
    ib::assert_eq(bits_of("0"), 0U);
    ib::assert_eq(bits_of("-0.0"), 0x8000000000000000U);
    ib::assert_eq(bits_of("1"), 0x3FF0000000000000U);
    ib::assert_eq(bits_of("+1.0"), 0x3FF0000000000000U);
    ib::assert_eq(bits_of("0.1"), 0x3FB999999999999AU);
    ib::assert_eq(bits_of("3.1415"), 0x400921CAC083126FU);
    ib::assert_eq(bits_of("6.626e-34"), 0x390B85F8C5445F02U);
    ib::assert_eq(bits_of("5e+22"), 0x44A52D02C7E14AF6U);
    ib::assert_eq(bits_of("000000000000000000000000000001"), 0x3FF0000000000000U);
    ib::assert_eq(bits_of("0.000000000000000000000000000000000000001e39"), 0x3FF0000000000000U);
}

IB_TEST(parse_special)
{
    ib::assert_eq(bits_of("inf"), 0x7FF0000000000000U);
    ib::assert_eq(bits_of("+inf"), 0x7FF0000000000000U);
    ib::assert_eq(bits_of("-inf"), 0xFFF0000000000000U);
    ib::assert_eq(bits_of("nan"), 0x7FF8000000000000U);
    ib::assert_eq(bits_of("-nan"), 0xFFF8000000000000U);
}

IB_TEST(parse_range)
{
    // the largest finite number, and the point from which on numbers round to infinity
    ib::assert_eq(bits_of("1.7976931348623157e308"), 0x7FEFFFFFFFFFFFFFU);
    ib::assert_eq(bits_of("1.7976931348623158e308"), 0x7FEFFFFFFFFFFFFFU);
    ib::assert_eq(bits_of("1.7976931348623159e308"), 0x7FF0000000000000U);
    ib::assert_eq(bits_of("1e309"), 0x7FF0000000000000U);
    ib::assert_eq(bits_of("-1e99999999999999999999999"), 0xFFF0000000000000U);

    // subnormals
    ib::assert_eq(bits_of("2.2250738585072014e-308"), 0x0010000000000000U);
    ib::assert_eq(bits_of("2.2250738585072011e-308"), 0x000FFFFFFFFFFFFFU);
    ib::assert_eq(bits_of("5e-324"), 1U);
    ib::assert_eq(bits_of("2.4703282292062328e-324"), 1U);
    ib::assert_eq(bits_of("2.4703282292062327e-324"), 0U);
    ib::assert_eq(bits_of("1e-99999999999999999999999"), 0U);
    ib::assert_eq(bits_of("0e99999999999999999999999"), 0U);
}

IB_TEST(parse_halfway)
{
    // 2^53 + 1 is a tie, and rounds to the even neighbor. any digit after it breaks the tie
    ib::assert_eq(bits_of("9007199254740993"), 0x4340000000000000U);
    ib::assert_eq(bits_of("9007199254740993.0000000000000000000000000000000000"), 0x4340000000000000U);
    ib::assert_eq(bits_of("9007199254740993.0000000000000000000000000000000001"), 0x4340000000000001U);
    ib::assert_eq(bits_of("9007199254740992.9999999999999999999999999999999999"), 0x4340000000000000U);
    ib::assert_eq(bits_of("9007199254740995"), 0x4340000000000002U);

    // a digit that is further away than the digits that are compared exactly
    auto s = String::from("9007199254740993.");
    for (auto i = 0; i < 2000; ++i)
    {
        s.push_str("0");
    }
    ib::assert_eq(bits_of(s.as_str()), 0x4340000000000000U);
    s.push_str("1");
    ib::assert_eq(bits_of(s.as_str()), 0x4340000000000001U);
}

IB_TEST(parse_halfway_negative_exp)
{
    ib::assert_eq(bits_of("7879842616949679375e-4"), 0x43066557100E2FC0U);
    ib::assert_eq(bits_of("7465899620183661875e-4"), 0x430538282BD4F1F2U);
    ib::assert_eq(bits_of("411181884728041775e-2"), 0x432D375ADB8BBA44U);
    ib::assert_eq(bits_of("1848102188551652875e-3"), 0x431A435B49D43794U);
}

IB_TEST(parse_f32)
{
    ib::assert_eq(bits_of_f32("0.1"), 0x3DCCCCCDU);
    ib::assert_eq(bits_of_f32("16777217"), 0x4B800000U);
    ib::assert_eq(bits_of_f32("3.4028235e38"), 0x7F7FFFFFU);
    ib::assert_eq(bits_of_f32("3.4028236e38"), 0x7F800000U);
    ib::assert_eq(bits_of_f32("1e-45"), 1U);
    ib::assert_eq(bits_of_f32("7e-46"), 0U);
    // rounding to f64 first would make this a tie
    ib::assert_eq(bits_of_f32("1.00000017881393432617187499"), 0x3F800001U);
    ib::assert_eq(bits_of_f32("1.00000017881393432617187501"), 0x3F800002U);
}

IB_TEST(parse_invalid)
{
    static constexpr const char* CASES[] = {
        "", "+", "-", ".", ".5", "e5", "1e", "1e+", "1.5.5", "1x", " 1", "1 ", "--1", "1_0", "Inf"};
    for (const auto s : CASES)
    {
        ib::assert_(flt::parse<f64>(s).is_none(), "`{}` was accepted", s);
    }
}

IB_TEST(shortest)
{
    ib::assert_eq(Shortest{0.0}.as_str(), "0");
    ib::assert_eq(Shortest{-0.0}.as_str(), "-0");
    ib::assert_eq(Shortest{1.0}.as_str(), "1");
    ib::assert_eq(Shortest{-1.5}.as_str(), "-1.5");
    ib::assert_eq(Shortest{0.1}.as_str(), "0.1");
    ib::assert_eq(Shortest{0.1 + 0.2}.as_str(), "0.30000000000000004");
    ib::assert_eq(Shortest{0.001}.as_str(), "0.001");
    ib::assert_eq(Shortest{123456.789}.as_str(), "123456.789");
    ib::assert_eq(Shortest{1e22}.as_str(), "10000000000000000000000");
    ib::assert_eq(Shortest{1e23}.as_str(), "100000000000000000000000");
    ib::assert_eq(Shortest{9007199254740993.0}.as_str(), "9007199254740992");
    ib::assert_eq(Shortest{__builtin_inf()}.as_str(), "inf");
    ib::assert_eq(Shortest{-__builtin_inf()}.as_str(), "-inf");
    ib::assert_eq(Shortest{__builtin_nan("")}.as_str(), "NaN");
}

IB_TEST(shortest_f32)
{
    ib::assert_eq(Shortest{0.1F}.as_str(), "0.1");
    ib::assert_eq(Shortest{16777216.0F}.as_str(), "16777216");
    // halfway between two decimals of this length: up, as in Rust
    ib::assert_eq(Shortest{1068130.25F}.as_str(), "1068130.3");
    ib::assert_eq(Shortest{-3101244.25F}.as_str(), "-3101244.3");
    ib::assert_eq(Shortest{1300552114805835.25}.as_str(), "1300552114805835.3");
    ib::assert_eq(Shortest{3.4028235e38F}.as_str(), "340282350000000000000000000000000000000");
}

IB_TEST(shortest_extremes)
{
    const auto min = Shortest{5e-324};
    ib::assert_eq(min.as_str().len(), 326U);
    ib::assert_eq(min.as_str()[325], '5');
    ib::assert_eq(Shortest{-1.7976931348623157e308}.as_str().len(), 310U);
    // the longest text there is
    ib::assert_eq(flt::parse<f64>(Shortest{-2.2250738585072014e-308}.as_str()), Option{-2.2250738585072014e-308});
}

IB_TEST(round_trip)
{
    // splitmix64
    auto state = u64{42};
    for (auto i = 0; i < 20000; ++i)
    {
        state += 0x9E3779B97F4A7C15U;
        auto x = state;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9U;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBU;
        x ^= x >> 31;

        const auto val = __builtin_bit_cast(f64, x);
        if (!__builtin_isfinite(val))
        {
            continue;
        }
        ib::assert_eq(bits_of(Shortest{val}.as_str()), x);
    }
}

}  // namespace ib::flt::test
