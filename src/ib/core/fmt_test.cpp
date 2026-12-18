// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/io.hpp"
#include "ib/test/test.hpp"

namespace ib::fmt::test
{

using string::format;

IB_TEST(buf)
{
    char raw_buf[10];
    auto buf = fmt::Buf{raw_buf};

    ib::assert_eq(buf.as_str(), "");

    // write str
    buf.write_str("what");
    ib::assert_eq(buf.as_str(), "what");

    // write str (overflow)
    buf.write_str(" overflow");
    ib::assert_eq(buf.as_str(), "what overf");

    // truncate
    buf.truncate(3);
    ib::assert_eq(buf.as_str(), "wha");
}

IB_TEST(str)
{
    ib::assert_eq(format("[{:5}]", "x"), "[x    ]");
    ib::assert_eq(format("[{:<5}]", "x"), "[x    ]");
    ib::assert_eq(format("[{:^5}]", "x"), "[  x  ]");
    ib::assert_eq(format("[{:>5}]", "x"), "[    x]");
}

IB_TEST(num_sign)
{
    ib::assert_eq(format("{d}", 0), "0");
    ib::assert_eq(format("{+d}", 0), "+0");
    ib::assert_eq(format("{-d}", 0), " 0");

    ib::assert_eq(format("{+}", 5), "+5");
    ib::assert_eq(format("{-}", 5), " 5");

    ib::assert_eq(format("{+}", -5), "-5");
    ib::assert_eq(format("{-}", -5), "-5");
}

IB_TEST(num_fill)
{
    ib::assert_eq(format("{3}", +5), "  5");
    ib::assert_eq(format("{3}", -5), "  -5");

    ib::assert_eq(format("{03}", +5), "005");
    ib::assert_eq(format("{03}", -5), "-005");
}

IB_TEST(num_alt)
{
    ib::assert_eq(format("{#x}", 5), "0x5");
    ib::assert_eq(format("{#X}", 5), "0X5");
    ib::assert_eq(format("{#b}", 5), "0b101");
    ib::assert_eq(format("{#o}", 5), "05");

    ib::assert_eq(format("{#2x}", 5), "0x05");
    ib::assert_eq(format("{#2X}", 5), "0X05");
    ib::assert_eq(format("{#3b}", 5), "0b101");
    ib::assert_eq(format("{#3o}", 5), "0005");
}

IB_TEST(num_align)
{
    ib::assert_eq(format("{>5d}", 42), "   42");
    ib::assert_eq(format("{<5d}", 42), "42   ");
    ib::assert_eq(format("{^5d}", 42), " 42  ");
    ib::assert_eq(format("{=5d}", 42), "   42");

    ib::assert_eq(format("{>4d}", -42), "  -42");
    ib::assert_eq(format("{<4d}", -42), "-42  ");
    ib::assert_eq(format("{^4d}", -42), " -42 ");
    ib::assert_eq(format("{=4d}", -42), "-  42");
}

IB_TEST(bool)
{
    ib::assert_eq(format("{}", true), "true");
    ib::assert_eq(format("{}", false), "false");
}

IB_TEST(char)
{
    ib::assert_eq(format("{}", 'a'), "a");
    ib::assert_eq(format("{}", 'Z'), "Z");
}

IB_TEST(ptr)
{
    const void* p = nullptr;
    ib::assert_eq(format("{}", p), "0x000000000000");
}

IB_TEST(uint)
{
    ib::assert_eq(format("{}", 0U), "0");
    ib::assert_eq(format("{}", 42U), "42");
    ib::assert_eq(format("{}", 255U), "255");

    // max
    ib::assert_eq(format("{}", u32{0xFFFFFFFFU}), "4294967295");
    ib::assert_eq(format("{}", u64{0xFFFFFFFFFFFFFFFFULL}), "18446744073709551615");

    // hex
    ib::assert_eq(format("{x}", 255U), "ff");
    ib::assert_eq(format("{X}", 255U), "FF");

    // binary
    ib::assert_eq(format("{b}", 5U), "101");
    ib::assert_eq(format("{B}", 5U), "101");

    // octal
    ib::assert_eq(format("{o}", 8U), "10");
    ib::assert_eq(format("{O}", 8U), "10");
}

IB_TEST(sint)
{
    ib::assert_eq(format("{}", 0), "0");
    ib::assert_eq(format("{}", 42), "42");
    ib::assert_eq(format("{}", -42), "-42");

    // min
    ib::assert_eq(format("{}", num::Int<i32>::MIN), "-2147483648");
    ib::assert_eq(format("{}", num::Int<i64>::MIN), "-9223372036854775808");

    // hex
    ib::assert_eq(format("{x}", 255), "ff");
    ib::assert_eq(format("{x}", -255), "-ff");

    // binary
    ib::assert_eq(format("{b}", 5), "101");

    // octal
    ib::assert_eq(format("{o}", 8), "10");
}

IB_TEST(flt)
{
    // f32 with default precision (4)
    ib::assert_eq(format("{}", 1.0F), "1.0000");
    ib::assert_eq(format("{}", 3.14159F), "3.1416");
    ib::assert_eq(format("{}", -2.5F), "-2.5000");

    // f64 with default precision (6)
    ib::assert_eq(format("{}", 1.0), "1.000000");
    ib::assert_eq(format("{}", 3.14159), "3.141590");
    ib::assert_eq(format("{}", -2.5), "-2.500000");

    // edge
    ib::assert_eq(format("{.4}", 0.99994), "0.9999");
    ib::assert_eq(format("{.4}", 0.99995), "1.0000");

    // precision
    ib::assert_eq(format("{.2}", 3.14159), "3.14");
    ib::assert_eq(format("{.0}", 3.14159), "3");
}

IB_TEST(exp)
{
    ib::assert_eq(format("{e}", 1.0f), "1.0000e+00");
    ib::assert_eq(format("{E}", 1.0f), "1.0000E+00");

    ib::assert_eq(format("{e}", 1000.0f), "1.0000e+03");
    ib::assert_eq(format("{e}", 0.001f), "1.0000e-03");

    ib::assert_eq(format("{.2e}", 1234.5f), "1.23e+03");
    ib::assert_eq(format("{.2e}", -1234.5f), "-1.23e+03");

    // edge
    ib::assert_eq(format("{.3e}", 0.99994), "9.999e-01");
    ib::assert_eq(format("{.3e}", 0.99995), "1.000e+00");
}

IB_TEST(exp_small)
{
    // the first estimate of the decimal exponent is two decades off for these
    ib::assert_eq(format("{.5e}", 0.0089), "8.90000e-03");
    ib::assert_eq(format("{.5e}", 0.000089), "8.90000e-05");
    ib::assert_eq(format("{.5e}", 8.9e-9), "8.90000e-09");
    ib::assert_eq(format("{.2e}", -0.0089), "-8.90e-03");

    // and one decade off, or right, for these
    ib::assert_eq(format("{.5e}", 0.0112), "1.12000e-02");
    ib::assert_eq(format("{.5e}", 0.05), "5.00000e-02");
    ib::assert_eq(format("{.5e}", 0.00089), "8.90000e-04");
    ib::assert_eq(format("{.5e}", 1.5e-7), "1.50000e-07");

    // every digit count of the mantissa is the precision plus one
    ib::assert_eq(format("{.1e}", 0.0089), "8.9e-03");
    ib::assert_eq(format("{.0e}", 0.0089), "9e-03");
}

IB_TEST(exp_extremes)
{
    // the smallest subnormal, and numbers around the edges of the normal range
    ib::assert_eq(format("{.5e}", 5e-324), "4.94066e-324");
    ib::assert_eq(format("{.5e}", 2.5e-300), "2.50000e-300");
    ib::assert_eq(format("{.5e}", 2.2250738585072014e-308), "2.22507e-308");
    ib::assert_eq(format("{.5e}", 1.7976931348623157e308), "1.79769e+308");
    ib::assert_eq(format("{.5e}", 0.0), "0e+00");
}

IB_TEST(flt_nan)
{
    ib::assert_eq(format("{}", +__builtin_nan("")), "NaN");
    ib::assert_eq(format("{}", -__builtin_nan("")), "NaN");

    ib::assert_eq(format("{e}", +__builtin_nan("")), "NaN");
    ib::assert_eq(format("{e}", -__builtin_nan("")), "NaN");
}

IB_TEST(flt_inf)
{
    static constexpr auto POS_INF = __builtin_bit_cast(f64, 0x7FF0000000000000);
    static constexpr auto NEG_INF = __builtin_bit_cast(f64, 0xFFF0000000000000);

    ib::assert_eq(format("{}", POS_INF), "inf");
    ib::assert_eq(format("{}", NEG_INF), "-inf");

    ib::assert_eq(format("{e}", POS_INF), "inf");
    ib::assert_eq(format("{e}", NEG_INF), "-inf");
}

enum class E1
{
    A,
    B
};
auto to_str(E1 val) -> Str
{
    switch (val)
    {
        case E1::A:
            return "A";
        case E1::B:
            return "B";
        default:
            return "Unknown";
    }
}
IB_TEST(named_enum)
{
    ib::assert_eq(reflect::type_name<E1>(), "ib::fmt::test::E1");
    ib::assert_eq(format("{}", E1::A), "A");
    ib::assert_eq(format("{}", E1::B), "B");
}

enum class E2
{
    X = -1,
    Y,
    Z
};
IB_TEST(unnamed_enum)
{
    ib::assert_eq(reflect::type_name<E2>(), "ib::fmt::test::E2");

    ib::assert_eq(format("{}", E2::X), "ib::fmt::test::E2(-1)");
    ib::assert_eq(format("{}", E2::Y), "ib::fmt::test::E2(0)");
    ib::assert_eq(format("{}", E2::Z), "ib::fmt::test::E2(1)");
}

IB_TEST(str_)
{
    ib::assert_eq(format("{}", "hello"), "hello");
}

IB_TEST(list)
{
    i32 a1[] = {1, 2, 3};
    ib::assert_eq(format("{}", Slice{a1, 0}), "[]");
    ib::assert_eq(format("{:?}", a1), "[1, 2, 3]");

    i32 a2[][3] = {{1, 2, 3}, {4, 5, 6}};
    ib::assert_eq(format("{:?}", a2), "[[1, 2, 3], [4, 5, 6]]");

    char s[] = "abc";
    ib::assert_eq(format("{}", s), "abc");
}

struct PrettyStruct
{
    i32 a;
    i32 b[3];

public:
    void fmt(Formatter& f) const { f.debug_struct("PrettyStruct").field("a", a).field("b", b).finish(); }
};

IB_TEST(pretty_struct)
{
    const auto s = PrettyStruct{42, {1, 2, 3}};
    const auto text = "PrettyStruct{\n"
                      "  a: 42,\n"
                      "  b: [\n"
                      "    1,\n"
                      "    2,\n"
                      "    3\n"
                      "  ]\n"
                      "}";
    ib::assert_eq(format("{#}", s), Str{text});
}

}  // namespace ib::fmt::test
