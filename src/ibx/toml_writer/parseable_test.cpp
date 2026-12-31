// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_writer/tests/string.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_parser.hpp"
#include "toml_writer.hpp"

namespace ib::toml_writer::test
{

/// xorshift64*, the same strings in each run
struct Rng
{
    u64 state;

public:
    auto below(u64 n) -> u64
    {
        state ^= state >> 12U;
        state ^= state << 25U;
        state ^= state >> 27U;
        return (state * 0x2545F4914F6CDD1DU >> 32U) % n;
    }
};

/// mostly the characters that matter for the encoding
static auto random_string(Rng& rng, bool with_control) -> String
{
    static constexpr char32_t SPECIAL[] = {
        U'"', U'"', U'"', U'\'', U'\'', U'\'', U'\\', U'\\', U' ', U'.', U'#', U'=', U'[', U'-', U'_', U'u', U'n'};
    static constexpr char32_t CONTROL[] = {U'\n', U'\n', U'\r', U'\t', U'\0', U'\b', U'\f', U'\x1b', U'\x7f'};

    auto res = String{};
    const auto len = rng.below(24);
    for (auto i = u64{0}; i < len; ++i)
    {
        const auto kind = rng.below(with_control ? 10 : 8);
        if (kind < 4)
        {
            res.push(SPECIAL[rng.below(sizeof(SPECIAL) / sizeof(SPECIAL[0]))]);
        }
        else if (kind < 7)
        {
            res.push(char32_t(0x20 + rng.below(0x5F)));
        }
        else if (kind == 7)
        {
            const auto c = char32_t(0xA0 + rng.below(0x10FFFF - 0xA0));
            res.push(c >= 0xD800 && c <= 0xDFFF ? U'\u00e9' : c);
        }
        else
        {
            res.push(CONTROL[rng.below(sizeof(CONTROL) / sizeof(CONTROL[0]))]);
        }
    }
    return res;
}

static void check_key(TomlKey key, Str decoded)
{
    const auto text = toml_writer::to_toml_key(key);
    const auto source = toml_parser::Source{text.as_str()};
    auto actual = String{};
    auto errors = Vec<toml_parser::ParseError>{};
    auto count = usize{0};
    auto receiver = [&](const toml_parser::Event& event)
    {
        source.get(event).unwrap().decode_key(actual, errors);
        count += 1;
    };
    toml_parser::parse_simple_key(*source.lex().into_vec(), receiver, errors);
    ib::assert_(errors.is_empty(), "`{}` is not a key", text);
    ib::assert_eq(count, usize{1});
    ib::assert_eq(actual, decoded);
}

static void check_value(TomlString value, Str decoded)
{
    const auto text = toml_writer::to_toml_value(value);
    const auto source = toml_parser::Source{text.as_str()};
    auto actual = String{};
    auto errors = Vec<toml_parser::ParseError>{};
    auto count = usize{0};
    auto receiver = [&](const toml_parser::Event& event)
    {
        const auto kind = source.get(event).unwrap().decode_scalar(actual, errors);
        ib::assert_eq(kind.kind == toml_parser::ScalarKind::String, true);
        count += 1;
    };
    toml_parser::parse_value(*source.lex().into_vec(), receiver, errors);
    ib::assert_(errors.is_empty(), "`{}` is not a string", text);
    ib::assert_eq(count, usize{1});
    ib::assert_eq(actual, decoded);
}

IB_TEST(parseable)
{
    auto rng = Rng{0x9E3779B97F4A7C15};
    for (auto i = 0; i < 20000; ++i)
    {
        const auto decoded = random_string(rng, i % 2 == 0);
        const auto s = decoded.as_str();

        const auto key = TomlKeyBuilder{s};
        check_key(key.as_default(), s);
        check_key(key.as_basic(), s);
        for (auto k = 0; k < 3; ++k)
        {
            const auto encoded = k == 0 ? key.as_unquoted() : k == 1 ? key.as_literal() : key.as_basic_pretty();
            if (encoded)
            {
                check_key(*encoded, s);
            }
        }

        const auto string = TomlStringBuilder{s};
        check_value(string.as_default(), s);
        check_value(string.as_basic(), s);
        check_value(string.as_ml_basic(), s);
        for (auto k = 0; k < 4; ++k)
        {
            const auto encoded = k == 0   ? string.as_literal()
                                 : k == 1 ? string.as_ml_literal()
                                 : k == 2 ? string.as_basic_pretty()
                                          : string.as_ml_basic_pretty();
            if (encoded)
            {
                check_value(*encoded, s);
            }
        }
    }
}

}  // namespace ib::toml_writer::test
