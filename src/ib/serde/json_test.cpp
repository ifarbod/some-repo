// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/collections.hpp"
#include "ib/serde/json.hpp"
#include "ib/test/test.hpp"

namespace ib::serde::json::test
{

IB_TEST(serde_bool)
{
    // true
    {
        ib::assert_eq(json::to_string(true), "true");

        auto des = Deserializer::from_str("true");
        ib::assert_eq(des.deserialize_bool().ok(), Option{true});
    }

    // false
    {
        ib::assert_eq(json::to_string(false), "false");

        auto des = Deserializer::from_str("false");
        ib::assert_eq(des.deserialize_bool().ok(), Option{false});
    }
}

IB_TEST(serde_int)
{
    // 123
    {
        ib::assert_eq(json::to_string(123), "123");

        auto des = Deserializer::from_str("123");
        ib::assert_eq(des.deserialize_any<i64>().ok(), Option{123});
    }

    // -123 -> i64
    {
        ib::assert_eq(json::to_string(-123), "-123");

        auto des = Deserializer::from_str("-123");
        ib::assert_eq(des.deserialize_any<i64>().ok(), Option{-123});
    }

    // -123 -> u64
    {
        ib::assert_eq(json::to_string(-123), "-123");

        auto des = Deserializer::from_str("-123");
        ib::assert_eq(des.deserialize_any<u64>().ok(), Option<u64>{});
    }
}

IB_TEST(serde_flt)
{
    // 1.2
    {
        ib::assert_eq(json::to_string(1.2), "1.200000");

        auto des = Deserializer::from_str("1.2");
        ib::assert_eq(des.deserialize_any<f64>().ok(), Option{1.2});
    }

    // -1.2
    {
        ib::assert_eq(json::to_string(-1.2), "-1.200000");

        auto des = Deserializer::from_str("-1.2");
        ib::assert_eq(des.deserialize_any<f64>().ok(), Option{-1.2});
    }
}

IB_TEST(serde_str)
{
    // abc
    {
        ib::assert_eq(json::to_string("abc"), "\"abc\"");

        auto des = Deserializer::from_str("\"abc\"");
        ib::assert_eq(des.deserialize_str().ok(), Option{Str{"abc"}});
    }

    // a b c
    {
        ib::assert_eq(json::to_string("a b c"), "\"a b c\"");

        auto des = Deserializer::from_str("\"a b c\"");
        ib::assert_eq(des.deserialize_str().ok(), Option{Str{"a b c"}});
    }
}

IB_TEST(serde_seq)
{
    // [0, 1, 2]
    {
        const i32 vals[] = {0, 1, 2};
        ib::assert_eq(json::to_string(vals), "[0, 1, 2]");

        auto des = Deserializer::from_str("[0,1,2]");
        auto vec = Vec<i32>::deserialize(des).unwrap();

        ib::assert_eq(vec.len(), 3U);
        for (auto i = 0U; i < 3; ++i)
        {
            ib::assert_eq(vec[i], vals[i]);
        }
    }
}

IB_TEST(serde_seq_of_strings)
{
    // ["ab", "", "c d"]
    {
        auto words = Vec<String>{};
        words.push(String::from("ab"));
        words.push(String::from(""));
        words.push(String::from("c d"));
        ib::assert_eq(json::to_string(words), R"(["ab", "", "c d"])");

        auto des = Deserializer::from_str(R"(["ab","","c d"])");
        const auto read = Vec<String>::deserialize(des).unwrap();

        ib::assert_eq(read.len(), 3U);
        for (auto i = 0U; i < 3; ++i)
        {
            ib::assert_eq(read[i], words[i]);
        }
    }

    // a string on its own
    {
        auto des = Deserializer::from_str(R"("abc")");
        ib::assert_eq(des.deserialize_any<String>().unwrap(), Str{"abc"});
    }

    // something else where a string is expected
    {
        auto des = Deserializer::from_str("[1]");
        ib::assert_(Vec<String>::deserialize(des).is_err(), "a number is not a string");
    }
}

IB_TEST(serde_map)
{
    // round trip: {"a":1,"b":2}
    {
        auto dict = collections::HashMap<String, i32>{};
        dict.insert(String::from("a"), 1);
        dict.insert(String::from("b"), 2);
        ib::assert_eq(json::to_string(dict), R"({"a": 1, "b": 2})");

        auto des = Deserializer::from_str(R"({"a":1,"b":2})");
        dict.clear();
        ib::assert_eq(dict.len(), 0U);

        dict = collections::HashMap<String, i32>::deserialize(des).unwrap();
        ib::assert_eq(dict.len(), 2U);

        ib::assert_eq(dict.get(Str{"a"}), Option{1});
        ib::assert_eq(dict.get(Str{"b"}), Option{2});
    }
}

IB_TEST(serde_nested)
{
    // arrays in an array: [[1, 2], [], [3]]
    {
        auto rows = Vec<Vec<i32>>{};
        rows.push(Vec<i32>{});
        rows[0].push(1);
        rows[0].push(2);
        rows.push(Vec<i32>{});
        rows.push(Vec<i32>{});
        rows[2].push(3);
        ib::assert_eq(json::to_string(rows), "[[1, 2], [], [3]]");

        auto des = Deserializer::from_str("[[1,2],[],[3]]");
        const auto read = Vec<Vec<i32>>::deserialize(des).unwrap();

        ib::assert_eq(read.len(), 3U);
        ib::assert_eq(read[0].len(), 2U);
        ib::assert_eq(read[0][0], 1);
        ib::assert_eq(read[0][1], 2);
        ib::assert_eq(read[1].len(), 0U);
        ib::assert_eq(read[2].len(), 1U);
        ib::assert_eq(read[2][0], 3);
    }

    // three deep
    {
        auto des = Deserializer::from_str("[[[1],[2,3]],[[4]]]");
        const auto read = Vec<Vec<Vec<i32>>>::deserialize(des).unwrap();

        ib::assert_eq(read.len(), 2U);
        ib::assert_eq(read[0].len(), 2U);
        ib::assert_eq(read[0][1][1], 3);
        ib::assert_eq(read[1][0][0], 4);
    }

    // arrays in an object
    {
        auto des = Deserializer::from_str(R"({"a":[1,2],"b":[],"c":[3]})");
        const auto read = collections::HashMap<String, Vec<i32>>::deserialize(des).unwrap();

        ib::assert_eq(read.len(), 3U);
        ib::assert_eq(read.get(Str{"a"})->len(), 2U);
        ib::assert_eq(read.get(Str{"b"})->len(), 0U);
        ib::assert_eq((*read.get(Str{"c"}))[0], 3);
    }

    // objects in an array
    {
        auto des = Deserializer::from_str(R"([{"a":1},{},{"b":2,"c":3}])");
        const auto read = Vec<collections::HashMap<String, i32>>::deserialize(des).unwrap();

        ib::assert_eq(read.len(), 3U);
        ib::assert_eq(read[0].get(Str{"a"}), Option{1});
        ib::assert_eq(read[1].len(), 0U);
        ib::assert_eq(read[2].get(Str{"c"}), Option{3});
    }

    // objects in an object
    {
        auto des = Deserializer::from_str(R"({"x":{"a":1},"y":{"b":2}})");
        const auto read = collections::HashMap<String, collections::HashMap<String, i32>>::deserialize(des).unwrap();

        ib::assert_eq(read.len(), 2U);
        ib::assert_eq(read.get(Str{"x"})->get(Str{"a"}), Option{1});
        ib::assert_eq(read.get(Str{"y"})->get(Str{"b"}), Option{2});
    }
}

IB_TEST(serde_reads_the_closing_bracket)
{
    // what follows an array or an object is what follows it, not its own last character
    {
        auto des = Deserializer::from_str("[1,2] true");
        ib::assert_eq(Vec<i32>::deserialize(des).unwrap().len(), 2U);
        ib::assert_eq(des.deserialize_bool().ok(), Option{true});
    }
    {
        auto des = Deserializer::from_str(R"({"a":1} false)");
        ib::assert_eq((collections::HashMap<String, i32>::deserialize(des).unwrap().len()), 1U);
        ib::assert_eq(des.deserialize_bool().ok(), Option{false});
    }

    // an array that is not closed is an error, in whichever array it is
    {
        auto des = Deserializer::from_str("[[1,2],[3");
        ib::assert_(Vec<Vec<i32>>::deserialize(des).is_err(), "the inner array has no end");
    }
    {
        auto des = Deserializer::from_str("[[1,2],[3]");
        ib::assert_(Vec<Vec<i32>>::deserialize(des).is_err(), "the outer array has no end");
    }
}

IB_TEST(exponents)
{
    auto des = Deserializer::from_str("[1.2e3,5E-1,-1e+2]");
    const auto vals = Vec<f64>::deserialize(des).unwrap();
    ib::assert_eq(vals.len(), 3U);
    ib::assert_eq(vals[0], 1200.0);
    ib::assert_eq(vals[1], 0.5);
    ib::assert_eq(vals[2], -100.0);
}

}  // namespace ib::serde::json::test
