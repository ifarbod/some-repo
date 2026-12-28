// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/tests/testsuite/{table,value}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml.hpp"
#include "toml/value.hpp"

namespace ib::toml::test
{

IB_TEST(display)
{
    ib::assert_eq(string::format("{}", Value{"foo"}), "\"foo\"");
    ib::assert_eq(string::format("{}", Value{10}), "10");
    ib::assert_eq(string::format("{}", Value{10.0}), "10.0");
    ib::assert_eq(string::format("{}", Value{2.4}), "2.4");
    ib::assert_eq(string::format("{}", Value{true}), "true");
    ib::assert_eq(string::format("{}", Value{toml::array()}), "[]");
    ib::assert_eq(string::format("{}", Value{toml::array(1, 2)}), "[1, 2]");
    ib::assert_eq(string::format("{}", Value{toml::table("test", 2, "test2", 3)}), "{ test = 2, test2 = 3 }");
}

IB_TEST(display_table)
{
    ib::assert_eq(string::format("{}", Table{}), "");
    ib::assert_eq(string::format("{}", toml::table("test", 2, "test2", 3)), "test = 2\ntest2 = 3\n");
    ib::assert_eq(string::format("{}", toml::table("test", 2, "test2", toml::table("test", "wut"))),
        "test = 2\n\n[test2]\ntest = \"wut\"\n");
    ib::assert_eq(string::format("{}", toml::table("test", 2, "test2", toml::array(toml::table("test", "wut")))),
        "test = 2\n\n[[test2]]\ntest = \"wut\"\n");
}

IB_TEST(datetime_offset_issue_496)
{
    const auto original = Str{"value = 1911-01-01T10:11:12-00:36\n"};
    ib::assert_eq(Table::from_str(original).unwrap().to_string(), original);
}

// the rest has no counterpart upstream

IB_TEST(order)
{
    const auto table = Table::from_str("b = 1\na = 2\nc = 3\n").unwrap();
    ib::assert_eq(table.to_string(), Table::PRESERVES_ORDER ? "b = 1\na = 2\nc = 3\n" : "a = 2\nb = 1\nc = 3\n");
    ib::assert_eq(table, Table::from_str("a = 2\nb = 1\nc = 3\n").unwrap());

    auto shorter = table.clone();
    ib::assert_eq(shorter.remove("a").unwrap(), Value{2});
    ib::assert_(shorter.remove("a").is_none(), "it is removed");
    ib::assert_eq(shorter.to_string(), "b = 1\nc = 3\n");
    ib::assert_eq(table.len(), 3U);
}

IB_TEST(entry)
{
    auto table = Table{};
    table.entry(String::from("a")).or_insert(1);
    table.entry(String::from("a")).or_insert(2);
    ib::assert_eq(table["a"], Value{1});
    ib::assert_eq(table.insert(String::from("a"), 3).unwrap(), Value{1});
    table.entry(String::from("a")).and_modify([](Value& x) { x = "x"; });
    ib::assert_eq(table["a"].as_str().unwrap(), "x");
    table.retain([](const String& key, Value&) { return key != "a"; });
    ib::assert_(table.is_empty(), "nothing is left");
}

IB_TEST(index)
{
    auto value = Value::from_str("{ a = [1, { b = 'c' }], d = 1.5 }").unwrap();
    ib::assert_eq(value["a"][1]["b"].as_str().unwrap(), "c");
    ib::assert_(value.get("x").is_none() && value["a"].get(2).is_none() && value["d"].get("x").is_none(), "none");
    value["a"][0] = true;
    ib::assert_eq(value.to_string(), "{ a = [true, { b = \"c\" }], d = 1.5 }");
    ib::assert_eq(value["d"].type_str(), "float");
    ib::assert_(value["d"].same_type(1.0) && !value["d"].same_type(1), "same_type");
}

// a clone does not share anything with the value
IB_TEST(clone)
{
    const auto value = Value::from_str("[{ a = ['x', 'y'] }, 'z']").unwrap();
    auto other = value.clone();
    ib::assert_eq(value, other);
    other[0]["a"][1] = "changed";
    ib::assert_eq(value.to_string(), "[{ a = [\"x\", \"y\"] }, \"z\"]");
    auto array = value.as_array()->clone();
    array[1] = 1;
    ib::assert_eq(value[1].as_str().unwrap(), "z");
}

IB_TEST(from)
{
    auto names = Vec<String>{};
    names.push(String::from("a"));
    ib::assert_eq(Value::from_vec(mem::move(names)).to_string(), "[\"a\"]");
    auto map = collections::HashMap<String, i32>{};
    map.insert(String::from("k"), 5);
    ib::assert_eq(Value::from_map(map).to_string(), "{ k = 5 }");
}

}  // namespace ib::toml::test
