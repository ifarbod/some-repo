// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/{toml,toml_edit}/tests/serde/spanned.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

namespace ib::IB_TOML_CRATE::test::spanned
{

using serde_spanned::Spanned;
using toml_datetime::Datetime;

using SpannedMap = collections::BTreeMap<Spanned<String>, Spanned<String>>;

template <typename T>
struct Foo
{
    T foo{};

public:
    IB_SERDE_FIELDS(Foo, foo)
};

static auto slice(Str input, Range<usize> span) -> Str
{
    return input[span];
}

template <typename T>
static void good(Str input, Str expected, Str span)
{
    const auto foo = from_str<Foo<Spanned<T>>>(input).unwrap();
    ib::assert_eq(slice(input, foo.foo.span()), expected);
    ib::assert_eq(show(foo.foo.span()), span);

    // Test for Spanned<> at the top level
    const auto outer = from_str<Spanned<Foo<T>>>(input).unwrap();
    ib::assert_eq(show(outer->foo), show(*foo.foo));
    ib::assert_eq(show(outer.span()), "0..0");
}

IB_TEST(test_spanned_field)
{
    good<String>("foo = \"foo\"", "\"foo\"", "6..11");
    good<u32>("foo = 42", "42", "6..8");
    // leading plus
    good<u32>("foo = +42", "+42", "6..9");
    // table
    good<collections::BTreeMap<String, u32>>(
        "foo = {\"foo\" = 42, \"bar\" = 42}", "{\"foo\" = 42, \"bar\" = 42}", "6..30");
    // array
    good<Vec<u32>>("foo = [0, 1, 2, 3, 4]", "[0, 1, 2, 3, 4]", "6..21");
    // datetime
    good<String>("foo = \"1997-09-09T09:09:09Z\"", "\"1997-09-09T09:09:09Z\"", "6..28");

    static constexpr Str DATETIMES[] = {
        "1997-09-09T09:09:09Z",
        "1997-09-09T09:09:09+09:09",
        "1997-09-09T09:09:09-09:09",
        "1997-09-09T09:09:09",
        "1997-09-09",
        "09:09:09",
        "1997-09-09T09:09:09.09Z",
        "1997-09-09T09:09:09.09+09:09",
        "1997-09-09T09:09:09.09-09:09",
        "1997-09-09T09:09:09.09",
        "09:09:09.09",
    };
    for (const auto x : DATETIMES)
    {
        good<Datetime>(
            string::format("foo = {}", x).as_str(), x, string::format("6..{}", 6 + x.len()).as_str());
    }
    // ending at something other than the absolute end
    good<u32>("foo = 42\nnoise = true", "42", "6..8");
}

/// the spans are where the keys and the strings are. returns them
static auto check_map(Str input, const SpannedMap& map) -> String
{
    auto res = String{};
    map.iter().for_each(
        [&](const auto& x)
        {
            const auto key = x.template get<0>().span();
            const auto val = x.template get<1>().span();
            ib::assert_eq(slice(input, key), x.template get<0>()->as_str());
            ib::assert_eq(slice(input, {val.m_start + 1, val.m_end - 1}), x.template get<1>()->as_str());
            res.push_str(string::format("{}:{} ", show(key), show(val)).as_str());
        });
    return res;
}

IB_TEST(test_inner_spanned_table)
{
    const auto check = [](Str input, bool zero)
    {
        const auto foo = from_str<Foo<Spanned<SpannedMap>>>(input).unwrap();
        const auto span = foo.foo.span();
        ib::assert_eq(span.m_start, zero ? 0 : input.find('{').unwrap());
        ib::assert_eq(span.m_end, zero ? 5 : input.find('}').unwrap() + 1);
        ib::assert_eq(foo.foo->len(), 4U);
        ib::assert_(!check_map(input, *foo.foo).is_empty(), "it has entries");
    };
    check(
        "[foo]\n"
        "        a = 'b'\n"
        "        bar = 'baz'\n"
        "        c = 'd'\n"
        "        e = \"f\"\n"
        "    ", true);
    check(
        "\n"
        "        foo = { a = 'b', bar = 'baz', c = 'd', e = \"f\" }", false);
}

IB_TEST(test_outer_spanned_table)
{
    const auto check = [](Str input, Str spans)
    {
        const auto foo = from_str<Foo<SpannedMap>>(input).unwrap();
        ib::assert_eq(check_map(input, foo.foo), spans);
    };
    check(
        "\n"
        "        [foo]\n"
        "        a = 'b'\n"
        "        bar = 'baz'\n"
        "        c = 'd'\n"
        "        e = \"f\"\n"
        "    ", "23..24:27..30 39..42:45..50 59..60:63..66 75..76:79..82 ");
    check(
        "\n"
        "        foo = { a = 'b', bar = 'baz', c = 'd', e = \"f\" }\n"
        "    ", "17..18:21..24 26..29:32..37 39..40:43..46 48..49:52..55 ");
}

IB_TEST(test_spanned_nested)
{
    const auto check = [](Str input, Str spans)
    {
        const auto foo = from_str<Foo<collections::BTreeMap<Spanned<String>, SpannedMap>>>(input).unwrap();
        auto res = String{};
        foo.foo.iter().for_each(
            [&](const auto& x)
            {
                ib::assert_eq(slice(input, x.template get<0>().span()), x.template get<0>()->as_str());
                res.push_str(string::format("{}( {}) ", show(x.template get<0>().span()), check_map(input, x.template get<1>())).as_str());
            });
        ib::assert_eq(res, spans);
    };
    check(
        "\n"
        "        [foo.a]\n"
        "        a = 'b'\n"
        "        c = 'd'\n"
        "        e = \"f\"\n"
        "        [foo.bar]\n"
        "        baz = 'true'\n"
        "    ", "14..15( 25..26:29..32 41..42:45..48 57..58:61..64 ) 78..81( 91..94:97..103 ) ");
    check(
        "\n"
        "        [foo]\n"
        "        foo = { a = 'b', bar = 'baz', c = 'd', e = \"f\" }\n"
        "        bazz = {}\n"
        "        g = { h = 'i' }\n"
        "    ",
        "80..84( ) 23..26( 31..32:35..38 40..43:46..51 53..54:57..60 62..63:66..69 ) 98..99( 104..105:108..111 ) ");
}

IB_TEST(test_spanned_array)
{
    const auto input = Str{
        "[[foo]]\n"
        "        a = 'b'\n"
        "        bar = 'baz'\n"
        "        c = 'd'\n"
        "        e = \"f\"\n"
        "        [[foo]]\n"
        "        a = 'c'\n"
        "        bar = 'baz'\n"
        "        c = 'g'\n"
        "        e = \"h\"\n"
        "    "};
    const auto list = from_str<Foo<Vec<Spanned<SpannedMap>>>>(input).unwrap();
    ib::assert_eq(list.foo.len(), 2U);
    ib::assert_eq(show(list.foo[0].span()), "0..7");
    ib::assert_eq(check_map(input, *list.foo[0]), "16..17:20..23 32..35:38..43 52..53:56..59 68..69:72..75 ");
    ib::assert_eq(show(list.foo[1].span()), "84..91");
    ib::assert_eq(
        check_map(input, *list.foo[1]), "100..101:104..107 116..119:122..127 136..137:140..143 152..153:156..159 ");
}

/// a string or a map, with every span
struct SpannedValue
{
    struct Entry;

    String text{};
    Vec<Entry> entries{};

public:
    SpannedValue();
    ~SpannedValue();
    SpannedValue(SpannedValue&& other);
    SpannedValue& operator=(SpannedValue&& other);

    auto get(Str key) const -> const Entry&;

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<SpannedValue>;
};

struct SpannedValue::Entry
{
    Spanned<String> key;
    Spanned<SpannedValue> val;
};

SpannedValue::SpannedValue() = default;
SpannedValue::~SpannedValue() = default;
SpannedValue::SpannedValue(SpannedValue&& other) = default;
SpannedValue& SpannedValue::operator=(SpannedValue&& other) = default;

auto SpannedValue::get(Str key) const -> const Entry&
{
    auto idx = usize{0};
    while (idx < entries.len() && *entries[idx].key != key)
    {
        ++idx;
    }
    ib::assert_(idx < entries.len(), "there is no {}", key);
    return entries[idx];
}

template <typename D>
auto SpannedValue::deserialize(D& des) -> D::template Result<SpannedValue>
{
    auto res = SpannedValue{};
    if (des.node().kind() == serde::Kind::String)
    {
        res.text = String::from(des.node().as_str());
        return res;
    }
    auto access_res = des.deserialize_dict();
    _TRY(access_res);
    auto access = access_res.unwrap_unchecked();
    auto entries_res = access.template for_each_entry<Spanned<String>, Spanned<SpannedValue>>(
        [&](Spanned<String> key, Spanned<SpannedValue> val) { res.entries.push({mem::move(key), mem::move(val)}); });
    _TRY(entries_res);
    return res;
}

IB_TEST(implicit_tables)
{
    const auto input = Str{
        "\n"
        "[foo.bar]\n"
        "alice.bob = { one.two = \"qux\" }\n"};
    const auto result = from_str<SpannedValue>(input).unwrap();

    const auto& foo = result.get("foo");
    ib::assert_eq(show(foo.key.span()), "2..5");
    ib::assert_eq(show(foo.val.span()), "2..5");

    const auto& bar = foo.val->get("bar");
    ib::assert_eq(show(bar.key.span()), "6..9");
    ib::assert_eq(slice(input, bar.val.span()), "[foo.bar]");

    const auto& alice = bar.val->get("alice");
    ib::assert_eq(show(alice.key.span()), "11..16");
    ib::assert_eq(show(alice.val.span()), "11..16");

    const auto& bob = alice.val->get("bob");
    ib::assert_eq(show(bob.key.span()), "17..20");
    ib::assert_eq(slice(input, bob.val.span()), R"({ one.two = "qux" })");

    const auto& one = bob.val->get("one");
    ib::assert_eq(show(one.key.span()), "25..28");
    ib::assert_eq(show(one.val.span()), "25..28");

    const auto& two = one.val->get("two");
    ib::assert_eq(show(two.key.span()), "29..32");
    ib::assert_eq(slice(input, two.val.span()), R"("qux")");
    ib::assert_eq(two.val->text, "qux");
}

struct Example
{
    u32 real = 0;

public:
    IB_SERDE_FIELDS_DENY(Example, real)
};

IB_TEST(deny_unknown_fields)
{
    check_err(from_str<Example>(
        "# my comment\n"
        "# bla bla bla\n"
        "fake = 1"), 
        "TOML parse error at line 3, column 1\n"
        "  |\n"
        "3 | fake = 1\n"
        "  | ^^^^\n"
        "unknown field `fake`, expected `real`\n");
}

}  // namespace ib::IB_TOML_CRATE::test::spanned
