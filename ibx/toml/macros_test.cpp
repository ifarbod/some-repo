// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/tests/testsuite/macros.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml.hpp"
#include "toml/macros.hpp"

namespace ib::toml::test
{

template <usize N>
struct FixedPath
{
    Str keys[N];
};

static auto datetime(Str s) -> Datetime
{
    return Datetime::from_str(s).unwrap();
}

/// the helpers create the same as a document does
static void check(Str document, const Table& expected)
{
    ib::assert_eq(Table::from_str(document).unwrap(), expected);
}

IB_TEST(test_cargo_toml)
{
    check(R"(
        [package]
        name = "toml"
        version = "0.4.5"
        authors = ["Alex Crichton <alex@alexcrichton.com>"]

        [badges]
        travis-ci = { repository = "alexcrichton/toml-rs" }

        [dependencies]
        serde = "1.0"

        [dev-dependencies]
        serde_derive = "1.0"
        serde_json = "1.0"
    )",
        toml::table("package",
            toml::table(
                "name", "toml", "version", "0.4.5", "authors", toml::array("Alex Crichton <alex@alexcrichton.com>")),
            "badges", toml::table("travis-ci", toml::table("repository", "alexcrichton/toml-rs")), "dependencies",
            toml::table("serde", "1.0"), "dev-dependencies", toml::table("serde_derive", "1.0", "serde_json", "1.0")));
}

IB_TEST(test_array)
{
    // Copied from the TOML spec.
    const auto expected = toml::table("fruit",
        toml::array(toml::table("name", "apple", "physical", toml::table("color", "red", "shape", "round"), "variety",
                        toml::array(toml::table("name", "red delicious"), toml::table("name", "granny smith"))),
            toml::table("name", "banana", "variety", toml::array(toml::table("name", "plantain")))));
    check(R"(
        [[fruit]]
        name = "apple"

        [fruit.physical]
        color = "red"
        shape = "round"

        [[fruit.variety]]
        name = "red delicious"

        [[fruit.variety]]
        name = "granny smith"

        [[fruit]]
        name = "banana"

        [[fruit.variety]]
        name = "plantain"
    )",
        expected);

    // step by step, like the macro does it
    auto root = Value{Table{}};
    const auto path = [](const auto&... keys) { return FixedPath<sizeof...(keys)>{{Str{keys}...}}; };
    push_toml(root, path("fruit").keys);
    insert_toml(root, path("fruit", "name").keys, "apple");
    insert_toml(root, path("fruit", "physical").keys, Table{});
    insert_toml(root, path("fruit", "physical", "color").keys, "red");
    insert_toml(root, path("fruit", "physical", "shape").keys, "round");
    push_toml(root, path("fruit", "variety").keys);
    insert_toml(root, path("fruit", "variety", "name").keys, "red delicious");
    push_toml(root, path("fruit", "variety").keys);
    insert_toml(root, path("fruit", "variety", "name").keys, "granny smith");
    push_toml(root, path("fruit").keys);
    insert_toml(root, path("fruit", "name").keys, "banana");
    push_toml(root, path("fruit", "variety").keys);
    insert_toml(root, path("fruit", "variety", "name").keys, "plantain");
    ib::assert_eq(*root.as_table(), expected);
}

IB_TEST(test_number)
{
    constexpr auto INF = __builtin_inf();
    check(R"(
        positive = 1
        negative = -1
        table = { positive = 1, negative = -1 }
        array = [ 1, -1 ]
        neg_zero = -0
        pos_zero = +0
        float = 1.618

        sf1 = inf
        sf2 = +inf
        sf3 = -inf
        sf7 = +0.0
        sf8 = -0.0

        hex = 0xa_b_c
        oct = 0o755
        bin = 0b11010110
    )",
        [&]
        {
            auto res = toml::table("positive", 1, "negative", -1, "table", toml::table("positive", 1, "negative", -1),
                "array", toml::array(1, -1), "neg_zero", 0, "pos_zero", 0, "float", 1.618, "sf1", INF, "sf2", INF,
                "sf3", -INF, "sf7", 0.0, "sf8", -0.0);
            res.extend(toml::table("hex", 2748, "oct", 493, "bin", 214));
            return res;
        }());
}

IB_TEST(test_nan)
{
    const auto actual = Table::from_str("sf4 = nan\nsf5 = +nan\nsf6 = -nan").unwrap();
    const auto sf4 = actual["sf4"].as_float().unwrap();
    ib::assert_(__builtin_isnan(sf4) && !__builtin_signbit(sf4), "sf4");
    const auto sf5 = actual["sf5"].as_float().unwrap();
    ib::assert_(__builtin_isnan(sf5) && !__builtin_signbit(sf5), "sf5");
    const auto sf6 = actual["sf6"].as_float().unwrap();
    ib::assert_(__builtin_isnan(sf6) && __builtin_signbit(sf6), "sf6");
}

IB_TEST(test_datetime)
{
    static constexpr const char* TEXTS[] = {
        "1979-05-27T07:32:00Z",
        "1979-05-27T00:32:00-07:00",
        "1979-05-27T00:32:00.999999-07:00",
        "1979-05-27 07:32:00Z",
        "1979-05-27T07:32:00",
        "1979-05-27T00:32:00.999999",
        "1979-05-27",
        "07:32:00",
        "00:32:00.999999",
    };
    auto expected = Table{};
    auto table = Table{};
    auto array = Array{};
    auto document = String{};
    auto inline_table = String{};
    auto inline_array = String{};
    auto idx = 0;
    for (const auto text : TEXTS)
    {
        const auto key = string::format("dt{}", idx++);
        expected.insert(key.clone(), datetime(text));
        table.insert(key.clone(), datetime(text));
        array.push(datetime(text));
        document.push_str(string::format("{} = {}\n", key, text).as_str());
        inline_table.push_str(string::format("{} = {}, ", key, text).as_str());
        inline_array.push_str(string::format("{}, ", text).as_str());
    }
    expected.insert(String::from("table"), mem::move(table));
    expected.insert(String::from("array"), mem::move(array));
    document.push_str("table = { ");
    document.push_str(inline_table.as_str());
    document.push_str("}\narray = [ ");
    document.push_str(inline_array.as_str());
    document.push_str("]\n");
    check(document.as_str(), expected);
}

IB_TEST(test_quoted_key)
{
    check(R"toml(
        "quoted" = true
        table = { "quoted" = true }

        [target."cfg(windows)".dependencies]
        winapi = "0.2.8"
    )toml",
        toml::table("quoted", true, "table", toml::table("quoted", true), "target",
            toml::table("cfg(windows)", toml::table("dependencies", toml::table("winapi", "0.2.8")))));
}

IB_TEST(test_empty)
{
    check(R"(
        empty_inline_table = {}
        empty_inline_array = []

        [empty_table]

        [[empty_array]]
    )",
        toml::table("empty_inline_table", toml::table(), "empty_inline_array", toml::array(), "empty_table",
            toml::table(), "empty_array", toml::array(toml::table())));
}

IB_TEST(test_dotted_keys)
{
    check(R"(
        a.b = 123
        a.c = 1979-05-27T07:32:00Z
        [table]
        a.b.c = 1
        a  .  b  .  d = 2
        in = { type.name = "cat", type.color = "blue" }
    )",
        toml::table("a", toml::table("b", 123, "c", datetime("1979-05-27T07:32:00Z")), "table",
            toml::table("a", toml::table("b", toml::table("c", 1, "d", 2)), "in",
                toml::table("type", toml::table("name", "cat", "color", "blue")))));
}

}  // namespace ib::toml::test
