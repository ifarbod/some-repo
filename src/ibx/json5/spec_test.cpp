// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// the official test suite, <https://github.com/json5/json5-tests>

#include "ib/serde/json.hpp"
#include "ib/test/test.hpp"
#include "json5.hpp"
#include "json5/external/upstream.hpp"
#include "json5/testdata.hpp"

namespace ib::json5::test
{

static void dump_str(String& out, Str val)
{
    out.push('"');
    for (const auto c : val.as_bytes())
    {
        if (c < 0x20 || c == 0x7F)
        {
            out.push_str(c < 0x10 ? "\\u000" : "\\u00");
            out.push_str(string::format("{x}", u32{c}).as_str());
            continue;
        }
        if (c == '"' || c == '\\')
        {
            out.push('\\');
        }
        out.as_mut_vec().push(c);
    }
    out.push('"');
}

/// see `UpstreamCase::value`
static void dump(String& out, const Content& val)
{
    switch (val.kind())
    {
        case Kind::None:
        case Kind::Datetime:
            return out.push('n');
        case Kind::Bool:
            return out.push_str(val.as_bool() ? "true" : "false");
        case Kind::Int:
            return out.push_str(string::format("i{}", val.as_int()).as_str());
        case Kind::Float:
            return out.push_str(string::format("f{x}", __builtin_bit_cast(u64, val.as_float())).as_str());
        case Kind::String:
            return test::dump_str(out, val.as_str());
        case Kind::Seq:
            out.push('[');
            for (const auto& item : val.seq())
            {
                test::dump(out, item);
                out.push(',');
            }
            return out.push(']');
        case Kind::Map:
            out.push('{');
            for (const auto& entry : val.map())
            {
                test::dump_str(out, entry.key.as_str());
                out.push(':');
                test::dump(out, entry.val);
                out.push(',');
            }
            return out.push('}');
    }
}

static auto dump(const Content& val) -> String
{
    auto res = String{};
    test::dump(res, val);
    return res;
}

struct Value
{
    const Content& val;

public:
    void serialize(auto& ser) const
    {
        switch (val.kind())
        {
            case Kind::None:
            case Kind::Datetime:
                return ser.serialize_unit();
            case Kind::Bool:
                return ser.serialize_bool(val.as_bool());
            case Kind::Int:
                return val.as_int().neg ? ser.serialize_num(*val.as_int().to<i64>())
                                        : ser.serialize_num(*val.as_int().to<u64>());
            case Kind::Float:
                return ser.serialize_num(val.as_float());
            case Kind::String:
                return ser.serialize_str(val.as_str());
            case Kind::Seq:
            {
                auto seq = ser.serialize_seq();
                for (const auto& item : val.seq())
                {
                    seq.serialize_element(Value{item});
                }
                return;
            }
            case Kind::Map:
            {
                auto obj = ser.serialize_obj();
                for (const auto& entry : val.map())
                {
                    obj.serialize_entry(entry.key, Value{entry.val});
                }
                return;
            }
        }
    }
};

IB_TEST(spec_extensions)
{
    // JSON and JSON5 are valid, JavaScript that is not JSON5 and other text is not
    for (const auto& file : testdata::json5_tests())
    {
        const auto res = json5::from_str<Content>(file.data);
        ib::assert_(res.is_ok() == (file.path.ends_with(".json") || file.path.ends_with(".json5")), "{}", file.path);
        ib::assert_eq(json5::from_str<serde::IgnoredAny>(file.data).is_ok(), res.is_ok());
    }
}

IB_TEST(spec_upstream)
{
    const auto files = testdata::json5_tests();
    const auto cases = external::upstream_cases();
    ib::assert_eq(files.len(), cases.len());
    for (auto i = usize{0}; i < cases.len(); ++i)
    {
        const auto& expected = cases[i];
        ib::assert_eq(files[i].path, expected.path);
        const auto res = json5::from_str<Content>(files[i].data);
        ib::assert_(res.is_ok() == expected.ok, "{}", expected.path);
        if (res.is_err())
        {
            ib::assert_eq(string::format("{}", *res.as_err()), expected.text);
            continue;
        }
        ib::assert_eq(test::dump(*res.as_ok()), expected.value);
        ib::assert_eq(json5::to_string(Value{*res.as_ok()}).unwrap(), expected.text);
    }
}

IB_TEST(spec_round_trip)
{
    for (const auto& file : testdata::json5_tests())
    {
        const auto res = json5::from_str<Content>(file.data);
        if (res.is_err())
        {
            continue;
        }
        const Options styles[] = {{}, {.indent = 0}, {.indent = 0, .trailing_commas = false}, Options::json()};
        for (const auto& style : styles)
        {
            const auto text = json5::to_string_with(Value{*res.as_ok()}, style).unwrap();
            const auto again = json5::from_str<Content>(text.as_str());
            ib::assert_(again.is_ok(), "{}: {}", file.path, text);
            // `1.0` is written as `1`, so the texts are compared
            ib::assert_eq(json5::to_string_with(Value{*again.as_ok()}, style).unwrap(), text);
        }
    }
}

IB_TEST(spec_json)
{
    // every JSON document is the same for `ib::serde::json`
    auto count = usize{0};
    for (const auto& file : testdata::json5_tests())
    {
        if (!file.path.ends_with(".json"))
        {
            continue;
        }
        const auto ours = json5::from_str<Content>(file.data).unwrap();
        auto des = serde::json::Deserializer::from_str(file.data);
        const auto json = des.deserialize_any<Content>();
        ib::assert_(json.is_ok(), "{}", file.path);
        // `-0` is an integer there, and a float for upstream
        const auto expected = test::dump(*json.as_ok());
        ib::assert_eq(test::dump(ours), expected == "i-0" ? Str{"f8000000000000000"} : expected.as_str());
        count += 1;
    }
    ib::assert_eq(count > 20, true);
}

}  // namespace ib::json5::test
