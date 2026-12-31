// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// Reads a config from JSON5, writes it in every style, and shows what an error looks like.
// A check that fails ends the program with an error.

#include "json5.hpp"

#include "ib/alloc.hpp"
#include "ib/collections.hpp"
#include "ib/io.hpp"
#include "ib/test.hpp"

using namespace ib;

namespace example
{

/// a variant without a value is a string, the others are an object with one key
struct Mode
{
    bool is_custom = false;
    u32 level = 0;

    static constexpr Str VARIANTS[] = {"Fast", "Custom"};

public:
    void serialize(auto& ser) const
    {
        is_custom ? ser.serialize_newtype_variant("Custom", level) : ser.serialize_unit_variant("Fast");
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Mode>
    {
        auto access_res = des.deserialize_enum("Mode", VARIANTS);
        _TRY(access_res);
        auto access = access_res.unwrap_unchecked();
        if (access.index() == 0)
        {
            _TRY(access.unit_variant());
            return Mode{};
        }
        auto level = access.template newtype_variant<u32>();
        _TRY(level);
        return Mode{true, level.unwrap_unchecked()};
    }
};

struct Config
{
    String name{};
    u32 mask = 0;
    f64 timeout = 0;
    f64 ratio = 0;
    Option<String> comment{};
    Vec<String> tags{};
    Mode mode{};
    collections::IndexMap<String, i32> limits{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("name", name);
        obj.serialize_entry("mask", mask);
        obj.serialize_entry("timeout", timeout);
        obj.serialize_entry("ratio", ratio);
        obj.serialize_entry("comment", comment);
        obj.serialize_entry("tags", tags);
        obj.serialize_entry("mode", mode);
        obj.serialize_entry("limits", limits);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Config>
    {
        auto res = Config{};
        _TRY(serde::deserialize_struct(des, serde::StructInfo{"Config"}, serde::field("name", res.name),
            serde::field("mask", res.mask), serde::field("timeout", res.timeout), serde::field("ratio", res.ratio),
            serde::field("comment", res.comment), serde::field("tags", res.tags).with_default(),
            serde::field("mode", res.mode), serde::field("limits", res.limits)));
        return res;
    }
};

static constexpr auto TEXT = Str{R"(// comments, and keys without quotes
{
    name: 'the "demo"',
    mask: 0xFF,
    timeout: Infinity, /* never */
    ratio: .5,
    comment: "a string can go on \
in the next line",
    tags: ['a', "it's",],
    mode: { Custom: +3 },
    limits: { low: -1, 'two words': 2, },
}
)"};

static auto read() -> Config
{
    auto config = json5::from_str<Config>(TEXT).unwrap();
    ib::assert_eq(config.name, "the \"demo\"");
    ib::assert_eq(config.mask, 255U);
    ib::assert_eq(config.timeout, __builtin_inf());
    ib::assert_eq(config.ratio, 0.5);
    ib::assert_eq(*config.comment, "a string can go on in the next line");
    ib::assert_eq(config.tags.len(), 2U);
    ib::assert_eq(config.mode.level, 3U);
    ib::assert_eq(*config.limits.get("two words"), 2);

    const auto nan = json5::from_str<f64>("NaN").unwrap();
    ib::assert_(nan != nan, "NaN is not equal to anything");
    return config;
}

static void write(const Config& config)
{
    using Options = json5::Options;

    const auto show = [&](Str title, Options options)
    {
        const auto text = json5::to_string_with(config, options).unwrap();
        io::println("== {}\n{}\n", title, text);
        // whatever the style is, the value is the same
        const auto again = json5::from_str<Config>(text.as_str()).unwrap();
        ib::assert_eq(json5::to_string(again).unwrap(), json5::to_string(config).unwrap());
    };

    show("the default", {});
    show("indent = 4", {.indent = 4});
    show("indent = 0, on one line", {.indent = 0});
    show("trailing_commas = false", {.trailing_commas = false});
    show("key_style = AlwaysQuote", {.key_style = Options::KeyStyle::AlwaysQuote});
    show("quote_style = AlwaysDouble", {.quote_style = Options::QuoteStyle::AlwaysDouble});
    show("quote_style = AlwaysSingle", {.quote_style = Options::QuoteStyle::AlwaysSingle});
    show("json()", Options::json());
}

static void fail()
{
    // the syntax: a code, and where it is
    const auto res = json5::from_str<Config>("{\n  name: 'a',\n  mask: 1 2\n}");
    const auto& error = *res.as_err();
    const auto pos = error.position().unwrap();
    io::println("== errors\n{}", error);
    ib::assert_eq(error.code().unwrap() == json5::ErrorCode::ExpectedComma, true);
    // counted from 0, the text of the error counts from 1
    ib::assert_eq(pos.line, 2U);
    ib::assert_eq(pos.column, 10U);

    // a value that the type does not take: a message instead of a code
    const auto type_res = json5::from_str<Config>("{ name: 'a', mask: -1 }");
    const auto& type_error = *type_res.as_err();
    io::println("{}", type_error);
    ib::assert_(type_error.code().is_none(), "the syntax is right");
    ib::assert_eq(type_error.position().unwrap(), json5::Position{0, 19});
}

}  // namespace example

int main()
{
    const auto config = example::read();
    example::write(config);
    example::fail();
    return 0;
}
