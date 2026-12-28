// Copyright (c) Mark Gillard <mark.gillard@outlook.com.au>
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml++'s
// tests/{manipulating_arrays,manipulating_tables,manipulating_values,formatters,user_feedback}.cpp to the ib standard
// library (no STL). See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml.hpp"

/// what toml++ expects of its values and of the text it writes. the text itself follows toml-rs
namespace ib::toml::test::tomlplusplus
{

IB_TEST(array_insertion_and_erasure)
{
    auto arr = toml::array(1, "two", 3.0);
    ib::assert_eq(arr.len(), 3U);
    arr.insert(0, Value{0});
    arr.insert(4, Value{toml::array(4, 5)});
    ib::assert_eq(Value{arr.clone()}, Value{toml::array(0, 1, "two", 3.0, toml::array(4, 5))});
    ib::assert_eq(arr.remove(2), Value{"two"});
    ib::assert_eq(*arr.pop(), Value{toml::array(4, 5)});
    ib::assert_eq(Value{mem::move(arr)}, Value{toml::array(0, 1, 3.0)});
}

IB_TEST(array_equality)
{
    ib::assert_eq(Value{toml::array(1, 2, 3)} == Value{toml::array(1, 2, 3)}, true);
    ib::assert_eq(Value{toml::array(1, 2, 3)} == Value{toml::array(1, 2)}, false);
    ib::assert_eq(Value{toml::array(1, 2, 3)} == Value{toml::array(1, 2, 4)}, false);
    // the types are different
    ib::assert_eq(Value{toml::array(1, 2, 3)} == Value{toml::array(1, 2, 3.0)}, false);
    ib::assert_eq(Value{toml::array()} == Value{toml::array()}, true);
}

IB_TEST(table_insertion_and_erasure)
{
    auto table = Table{};
    ib::assert_eq(table.insert(String::from("a"), Value{42}).is_none(), true);
    ib::assert_eq(*table.insert(String::from("a"), Value{43}), Value{42});
    table.insert(String::from("b"), Value{"text"});
    table.insert(String::from("c"), Value{toml::table("x", 1)});
    ib::assert_eq(table.len(), 3U);
    ib::assert_eq(*table.remove("b"), Value{"text"});
    ib::assert_eq(table.remove("b").is_none(), true);
    ib::assert_eq(table, toml::table("a", 43, "c", toml::table("x", 1)));
}

// https://github.com/marzer/tomlplusplus/issues/49
IB_TEST(issue_49)
{
    auto t1 = toml::table("bar1", toml::array(1, 2, 3));
    t1.insert(String::from("foo1"), t1["bar1"].clone());
    t1["foo1"].as_array_mut()->push(Value{4});
    t1.insert(String::from("foo2"), t1["foo1"].clone());
    t1["foo2"].as_array_mut()->push(Value{"wrench"});
    ib::assert_eq(t1, toml::table("bar1", toml::array(1, 2, 3), "foo1", toml::array(1, 2, 3, 4), "foo2",
                          toml::array(1, 2, 3, 4, "wrench")));
    auto t2 = t1.clone();
    ib::assert_eq(t2, t1);
    t2.insert(String::from("bar"), Value{toml::array(6, 7)});
    ib::assert_eq(t2 == t1, false);
}

IB_TEST(format_values)
{
    const auto check = [](Value val, Str text) { ib::assert_eq(val.to_string(), text); };
    check(1, "1");
    check(1.0, "1.0");
    check(1.5, "1.5");
    check(10.0, "10.0");
    check(1000.0, "1000.0");
    check(10000.0, "10000.0");
    check(__builtin_inf(), "inf");
    check(-__builtin_inf(), "-inf");
    check(__builtin_nan(""), "nan");
    check(i64{100000000000000}, "100000000000000");
}

IB_TEST(format_document)
{
    const auto date = Date{2021, 11, 2};
    auto offset = Datetime::from_str("2021-11-02T20:33:00Z").unwrap();
    auto local = Datetime::from_str("2021-11-02T20:33:00").unwrap();
    const auto data = toml::table("integers", toml::table("zero", 0, "one", 1), "floats",
        toml::table("neg_inf", -__builtin_inf(), "neg_zero", -0.0, "one", 1.0), "dates and times",
        toml::table("dates", toml::table("val", date), "date-times",
            toml::table(
                "local", toml::table("val", mem::move(local)), "offset", toml::table("val", mem::move(offset)))),
        "bools", toml::table("false", false, "true", true), "strings",
        toml::array("", "string", "string with a single quote in it: '", "string with a double quote in it: \"",
            "string with a tab: \t"),
        "a", toml::table("val", true, "b", toml::table("val", true, "c", toml::table("val", true))));
    const auto text = data.to_string();
    if (!Table::PRESERVES_ORDER)
    {
        ib::assert_eq(text,
            R"(strings = ["", "string", "string with a single quote in it: '", 'string with a double quote in it: "', "string with a tab: \t"]

[a]
val = true

[a.b]
val = true

[a.b.c]
val = true

[bools]
false = false
true = true

["dates and times".date-times.local]
val = 2021-11-02T20:33:00

["dates and times".date-times.offset]
val = 2021-11-02T20:33:00Z

["dates and times".dates]
val = 2021-11-02

[floats]
neg_inf = -inf
neg_zero = -0.0
one = 1.0

[integers]
one = 1
zero = 0
)");
    }
    ib::assert_eq(Table::from_str(text.as_str()).unwrap(), data);
}

// https://github.com/marzer/tomlplusplus/issues/152
IB_TEST(issue_152)
{
    const auto doc = de::DeValue::parse("{ n = \"integer\", ambientLightLevel = \"float\" }").unwrap();
    const auto table = doc.get_ref().as_table();
    ib::assert_eq(table->get("n")->span().m_start, 6U);
    ib::assert_eq(table->get("ambientLightLevel")->span().m_start, 37U);
}

}  // namespace ib::toml::test::tomlplusplus
