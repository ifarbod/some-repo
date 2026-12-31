// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"

namespace ib::str::test
{

IB_TEST(constexpr)
{
    // is_empty
    static_assert(Str{}.is_empty());
    static_assert(!Str{"abc"}.is_empty());

    // len
    static_assert(Str{}.len() == 0U);
    static_assert(Str{"abc"}.len() == 3U);

    // idx
    static_assert(Str{"abc"}[0] == 'a');
    static_assert(Str{"abc"}[4] == '\0');
}

IB_TEST(index)
{
    const auto s = Str{"01"};
    ib::assert_eq(s[0], '0');
    ib::assert_eq(s[1], '1');
    ib::assert_eq(s[2], '\0');

    ib::assert_eq(s[{0, 0}], "");
    ib::assert_eq(s[{0, 2}], "01");
    ib::assert_eq(s[{0, 3}], "01");

    ib::assert_eq(s[{1, 2}], "1");
    ib::assert_eq(s[{2, 2}], "");
    ib::assert_eq(s[{3, 2}], "");

    ib::assert_eq(s[{0, $}], "01");
    ib::assert_eq(s[{1, $}], "1");
    ib::assert_eq(s[{2, $}], "");
}

IB_TEST(cmp)
{
    const auto s = Str{"abc"};
    ib::assert_eq(s, "abc");
    ib::assert_ne(s, "ab");
    ib::assert_ne(s, "abcd");
}

IB_TEST(ord)
{
    const auto s = Str{"abc"};
    ib::assert_eq(s < "abcd", true);
    ib::assert_eq(s < "ab", false);
    ib::assert_eq(s < "abc", false);

    ib::assert_eq(s > "abcd", false);
    ib::assert_eq(s > "ab", true);
    ib::assert_eq(s > "abc", false);

    ib::assert_eq(s <= "abcd", true);
    ib::assert_eq(s <= "ab", false);
    ib::assert_eq(s <= "abc", true);

    ib::assert_eq(s >= "abcd", false);
    ib::assert_eq(s >= "ab", true);
    ib::assert_eq(s >= "abc", true);
}

IB_TEST(fmt)
{
    ib::assert_eq(string::format("{}", ""), "");
    ib::assert_eq(string::format("{#?}", Str{""}), R"("")");

    ib::assert_eq(string::format("{}", "abc"), "abc");
    ib::assert_eq(string::format("{#?}", Str{"abc"}), R"("abc")");
}

IB_TEST(find)
{
    const auto s = Str{"ababcd"};

    // char
    ib::assert_eq(s.find('a'), Option{0UZ});
    ib::assert_eq(s.find('d'), Option{5UZ});
    ib::assert_eq(s.find('x'), Option<usize>{});

    // str
    ib::assert_eq(s.find("ab"), Option{0UZ});
    ib::assert_eq(s.find("cd"), Option{4UZ});
    ib::assert_eq(s.find(""), Option{0UZ});
    ib::assert_eq(s.find("ababcd"), Option{0UZ});
    ib::assert_eq(s.find("ababcdx"), Option<usize>{});

    // pred
    ib::assert_eq(s.find([](char c) { return c == 'a'; }), Option{0UZ});
    ib::assert_eq(s.find([](char c) { return c == 'd'; }), Option{5UZ});
    ib::assert_eq(s.find([](char c) { return c == 'x'; }), Option<usize>{});

    // empty str
    ib::assert_eq(Str{}.find('a'), Option<usize>{});
    ib::assert_eq(Str{}.find(""), Option<usize>{});
}

IB_TEST(rfind)
{
    const auto s = Str{"abcdcd"};

    // char
    ib::assert_eq(s.rfind('a'), Option{0UZ});
    ib::assert_eq(s.rfind('d'), Option{5UZ});
    ib::assert_eq(s.rfind('x'), Option<usize>{});

    // str
    ib::assert_eq(s.rfind("ab"), Option{0UZ});
    ib::assert_eq(s.rfind("cd"), Option{4UZ});
    ib::assert_eq(s.rfind(""), Option{6UZ});
    ib::assert_eq(s.rfind("abcdcd"), Option{0UZ});
    ib::assert_eq(s.rfind("xabcdcd"), Option<usize>{});

    // pred
    ib::assert_eq(s.rfind([](char c) { return c == 'a'; }), Option{0UZ});
    ib::assert_eq(s.rfind([](char c) { return c == 'd'; }), Option{5UZ});
    ib::assert_eq(s.rfind([](char c) { return c == 'x'; }), Option<usize>{});

    // empty str
    ib::assert_eq(Str{}.rfind('a'), Option<usize>{});
    ib::assert_eq(Str{}.rfind(""), Option<usize>{});
}

IB_TEST(contains)
{
    const auto s = Str{"ababcd"};

    // char
    ib::assert_eq(s.contains('a'), true);
    ib::assert_eq(s.contains('x'), false);

    // str
    ib::assert_eq(s.contains("ab"), true);
    ib::assert_eq(s.contains("xy"), false);

    // pred
    ib::assert_eq(s.contains([](char c) { return c == 'a'; }), true);
    ib::assert_eq(s.contains([](char c) { return c == 'x'; }), false);

    // empty str
    ib::assert_eq(Str{}.contains('a'), false);
    ib::assert_eq(Str{}.contains(""), false);
}

IB_TEST(starts_with)
{
    const auto s = Str{"ababcd"};

    // char
    ib::assert_eq(s.starts_with('a'), true);
    ib::assert_eq(s.starts_with('b'), false);

    // str
    ib::assert_eq(s.starts_with("ab"), true);
    ib::assert_eq(s.starts_with("bc"), false);

    // pred
    ib::assert_eq(s.starts_with([](char c) { return c == 'a'; }), true);
    ib::assert_eq(s.starts_with([](char c) { return c == 'b'; }), false);

    // empty str
    ib::assert_eq(Str{}.starts_with('a'), false);
    ib::assert_eq(Str{}.starts_with(""), false);
}

IB_TEST(ends_with)
{
    const auto s = Str{"ababcd"};

    // char
    ib::assert_eq(s.ends_with('d'), true);
    ib::assert_eq(s.ends_with('c'), false);

    // str
    ib::assert_eq(s.ends_with("bcd"), true);
    ib::assert_eq(s.ends_with("bc"), false);

    // pred
    ib::assert_eq(s.ends_with([](char c) { return c == 'd'; }), true);
    ib::assert_eq(s.ends_with([](char c) { return c == 'c'; }), false);

    // empty str
    ib::assert_eq(Str{}.ends_with('a'), false);
    ib::assert_eq(Str{}.ends_with(""), false);
}

IB_TEST(trim_start)
{
    const auto a = Str{"  \t\nabc  \n\t "};
    ib::assert_eq(a.trim_start(), "abc  \n\t ");

    const auto b = Str{"abc  \n\t "};
    ib::assert_eq(b.trim_start(), "abc  \n\t ");

    const auto c = Str{"  \t\n"};
    ib::assert_eq(c.trim_start(), "");
}

IB_TEST(trim_start_matches)
{
    auto eq_any = [](auto... vals) { return [=](auto ch) { return ((ch == vals) || ...); }; };

    const auto a = Str{"  \t\nabc  \n\t "};
    ib::assert_eq(a.trim_start_matches(eq_any(' ')), "\t\nabc  \n\t ");
    ib::assert_eq(a.trim_start_matches(eq_any(' ', '\t')), "\nabc  \n\t ");
    ib::assert_eq(a.trim_start_matches(eq_any(' ', '\t', '\n')), "abc  \n\t ");
    ib::assert_eq(a.trim_start_matches(eq_any(' ', '\t', '\n', 'a')), "bc  \n\t ");
}

IB_TEST(trim_end)
{
    const auto a = Str{"  \t\nabc  \n\t "};
    ib::assert_eq(a.trim_end(), "  \t\nabc");

    const auto b = Str{"  \t\nabc"};
    ib::assert_eq(b.trim_end(), "  \t\nabc");

    const auto c = Str{"  \t\n"};
    ib::assert_eq(c.trim_end(), "");
}

IB_TEST(trim_end_matches)
{
    auto eq_any = [](auto... vals) { return [=](auto ch) { return ((ch == vals) || ...); }; };

    const auto a = Str{"  \t\nabc  \n\t "};
    ib::assert_eq(a.trim_end_matches(eq_any(' ')), "  \t\nabc  \n\t");
    ib::assert_eq(a.trim_end_matches(eq_any(' ', '\t')), "  \t\nabc  \n");
    ib::assert_eq(a.trim_end_matches(eq_any(' ', '\t', '\n')), "  \t\nabc");
    ib::assert_eq(a.trim_end_matches(eq_any(' ', '\t', '\n', 'c')), "  \t\nab");
}

IB_TEST(trim)
{
    const auto a = Str{"  \t\nabc  \n\t "};
    ib::assert_eq(a.trim(), "abc");

    const auto b = Str{"  \t\nabc"};
    ib::assert_eq(b.trim(), "abc");

    const auto c = Str{"abc  \n\t "};
    ib::assert_eq(c.trim(), "abc");

    const auto d = Str{"  \t\n"};
    ib::assert_eq(d.trim(), "");
}

IB_TEST(trim_matches)
{
    auto eq_any = [](auto... vals) { return [=](auto ch) { return ((ch == vals) || ...); }; };

    const auto a = Str{"  \t\nabc  \n\t "};
    ib::assert_eq(a.trim_matches(eq_any(' ')), "\t\nabc  \n\t");
    ib::assert_eq(a.trim_matches(eq_any(' ', '\t')), "\nabc  \n");
    ib::assert_eq(a.trim_matches(eq_any(' ', '\t', '\n')), "abc");
    ib::assert_eq(a.trim_matches(eq_any(' ', '\t', '\n', 'a')), "bc");
}

IB_TEST(split_once)
{
    const auto s = Str{"a,b;c"};
    {
        const auto a_b = s.split_once(',').unwrap_or({{}, {}});
        const auto a = a_b.get<0>();
        const auto b = a_b.get<1>();
        ib::assert_eq(a, "a");
        ib::assert_eq(b, "b;c");
    }

    {
        const auto a_b = s.split_once(';').unwrap_or({{}, {}});
        const auto a = a_b.get<0>();
        const auto b = a_b.get<1>();
        ib::assert_eq(a, "a,b");
        ib::assert_eq(b, "c");
    }
}

IB_TEST(parse_uint)
{
    // u32
    ib::assert_eq(Str{"0"}.parse<u64>(), Option{0U});
    ib::assert_eq(Str{"123"}.parse<u64>(), Option{123U});
    ib::assert_eq(Str{"4294967295"}.parse<u32>(), Option{0xFFFFFFFFU});

    // hex
    ib::assert_eq(Str{"0xff"}.parse<u64>(), Option{0xFFU});
    ib::assert_eq(Str{"0xFF"}.parse<u64>(), Option{0xFFU});
    ib::assert_eq(Str{"0b1010"}.parse<u64>(), Option{0xAU});
    ib::assert_eq(Str{"0755"}.parse<u64>(), Option{0755U});

    // Invalid cases
    ib::assert_eq(Str{""}.parse<u64>(), Option<u64>{});
    ib::assert_eq(Str{"-123"}.parse<u64>(), Option<u64>{});
    ib::assert_eq(Str{"abc"}.parse<u64>(), Option<u64>{});
}

IB_TEST(parse_sint)
{
    // i32
    ib::assert_eq(Str{"0"}.parse<i32>(), Option{0L});
    ib::assert_eq(Str{"123"}.parse<i32>(), Option{123L});
    ib::assert_eq(Str{"-123"}.parse<i32>(), Option{-123L});
    ib::assert_eq(Str{"-2147483648"}.parse<i32>(), Option{-2147483648});
    ib::assert_eq(Str{"2147483647"}.parse<i32>(), Option{2147483647});

    // i32 overflow
    ib::assert_eq(Str{"-21474836481"}.parse<i32>(), Option<i32>{});
    ib::assert_eq(Str{"21474836471"}.parse<i32>(), Option<i32>{});

    // i64
    ib::assert_eq(Str{"-21474836481"}.parse<i64>(), Option{-21474836481});
    ib::assert_eq(Str{"21474836471"}.parse<i64>(), Option{21474836471});

    // hex
    ib::assert_eq(Str{"0xff"}.parse<i64>(), Option{0xFFL});
    ib::assert_eq(Str{"-0xff"}.parse<i64>(), Option{-0xFFL});

    // Invalid cases
    ib::assert_eq(Str{""}.parse<i64>(), Option<i64>{});
    ib::assert_eq(Str{"abc"}.parse<i64>(), Option<i64>{});
}

IB_TEST(parse_flt)
{
    ib::assert_eq(Str{"3.14"}.parse<f64>(), Option{3.14});
    ib::assert_eq(Str{"-3.14"}.parse<f64>(), Option{-3.14});
    ib::assert_eq(Str{"0.0"}.parse<f64>(), Option{0.0});
    ib::assert_eq(Str{"123.456"}.parse<f64>(), Option{123.456});
    ib::assert_eq(Str{"1.5"}.parse<f32>(), Option{1.5F});

    // Invalid cases
    ib::assert_eq(Str{""}.parse<f64>(), Option<f64>{});
    ib::assert_eq(Str{"abc"}.parse<f64>(), Option<f64>{});
}

IB_TEST(parse_exp)
{
    ib::assert_eq(Str{"1e10"}.parse<f64>(), Option{1e10});
    ib::assert_eq(Str{"1E10"}.parse<f64>(), Option{1E10});
    ib::assert_eq(Str{"1.5e2"}.parse<f64>(), Option{150.0});
    ib::assert_eq(Str{"1.5e-2"}.parse<f64>(), Option{0.015});
    ib::assert_eq(Str{"-1.5e2"}.parse<f64>(), Option{-150.0});
    ib::assert_eq(Str{"-1.5e-2"}.parse<f64>(), Option{-0.015});
    ib::assert_eq(Str{"1e-10"}.parse<f64>(), Option{1e-10});
}

IB_TEST(hash)
{
    const auto s = Str{"hello"};

    auto hasher = ib::hash::DefaultHasher{};
    s.hash(hasher);
    const auto hash_value = hasher.finish();
    ib::assert_ne(hash_value, 0UL);
}

IB_TEST(from_str_radix)
{
    ib::assert_eq(str::from_str_radix("0", 10), Option<i64>{0});
    ib::assert_eq(str::from_str_radix("+17", 10), Option<i64>{17});
    ib::assert_eq(str::from_str_radix("dEad", 16), Option<i64>{0xDEAD});
    ib::assert_eq(str::from_str_radix("-755", 8), Option<i64>{-493});
    ib::assert_eq(str::from_str_radix("101", 2), Option<i64>{5});
    ib::assert_eq(str::from_str_radix("9223372036854775807", 10), Option<i64>{num::Int<i64>::MAX});
    ib::assert_eq(str::from_str_radix("-9223372036854775808", 10), Option<i64>{num::Int<i64>::MIN});
    ib::assert_eq(str::from_str_radix("7fffffffffffffff", 16), Option<i64>{num::Int<i64>::MAX});

    static constexpr const char* INVALID[] = {"", "+", "-", "--1", " 1", "1 ", "1_0", "0x1", "a", "9223372036854775808",
        "-9223372036854775809", "18446744073709551617"};
    for (const auto s : INVALID)
    {
        ib::assert_(str::from_str_radix(s, 10).is_none(), "`{}` was accepted", s);
    }
    ib::assert_eq(str::from_str_radix("2", 2), Option<i64>{});
    ib::assert_eq(str::from_str_radix("8000000000000000", 16), Option<i64>{});
}

IB_TEST(validate_utf8)
{
    struct Case
    {
        Str input;
        usize valid_up_to;
        u32 error_len;
    };
    static constexpr const char* VALID[] = {"", "abc", "\xC2\x80", "\xDF\xBF", "\xE0\xA0\x80", "\xED\x9F\xBF",
        "\xEE\x80\x80", "\xF0\x90\x80\x80", "a\xF4\x8F\xBF\xBF!"};
    for (const auto s : VALID)
    {
        ib::assert_eq(str::validate_utf8(Str{s}.as_bytes()).is_none(), true);
    }

    // from Rust's `str::from_utf8`
    static constexpr Case INVALID[] = {
        {"a\x80", 1, 1},
        {"\xC0\x80", 0, 1},
        {"\xC1\xBF", 0, 1},
        {"ab\xC3(", 2, 1},
        {"\xE0\x9F\xBF", 0, 1},
        {"\xE2\x82(", 0, 2},
        {"\xED\xA0\x80", 0, 1},
        {"\xF0\x8F\xBF\xBF", 0, 1},
        {"\xF0\x9F\x98(", 0, 3},
        {"\xF4\x90\x80\x80", 0, 1},
        {"\xF5\x80\x80\x80", 0, 1},
        {"\xFF", 0, 1},
        {"a\xC3", 1, 0},
        {"\xE2\x82", 0, 0},
        {"\xF0\x9F\x98", 0, 0},
    };
    for (const auto& c : INVALID)
    {
        const auto error = str::validate_utf8(c.input.as_bytes()).unwrap();
        ib::assert_eq(error.valid_up_to, c.valid_up_to);
        ib::assert_eq(u32{error.error_len}, c.error_len);
    }
}

}  // namespace ib::str::test
