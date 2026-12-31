// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/{encode,value}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_edit.hpp"
#include "toml_edit/encode.hpp"

namespace ib::toml_edit::test::encode
{

/// xorshift64*, the same strings in each run
struct Rng
{
    u64 state;

public:
    auto next(u32 end) -> u32
    {
        state ^= state >> 12;
        state ^= state << 25;
        state ^= state >> 27;
        return u32((state * 0x2545F4914F6CDD1D) >> 32) % end;
    }
};

/// any chars that are not control chars, a lot of them have a meaning in TOML
static auto random_string(Rng& rng) -> String
{
    static constexpr char32_t SPECIAL[] = {
        U'"', U'\'', U'\\', U'#', U'=', U'.', U' ', U'[', U'{', U'\u00E9', U'\uFEFF', U'\U0001F600'};
    auto res = String{};
    for (auto i = rng.next(12); i != 0; --i)
    {
        res.push(
            rng.next(2) == 0 ? SPECIAL[rng.next(sizeof(SPECIAL) / sizeof(char32_t))] : char32_t(' ' + rng.next(95)));
    }
    return res;
}

IB_TEST(parseable_string)
{
    auto rng = Rng{0x9E3779B97F4A7C15};
    for (auto i = 0; i < 5000; ++i)
    {
        const auto string = random_string(rng);
        const auto encoded = string::format("{}", Value{string.as_str()});
        const auto value = Value::from_str(encoded.as_str());
        ib::assert_(value.is_ok(), "string: {}\nvalue: {}", string, encoded);
        ib::assert_eq(*value.as_ok()->as_str(), string.as_str());
    }
}

IB_TEST(parseable_key)
{
    auto rng = Rng{0xD1B54A32D192ED03};
    for (auto i = 0; i < 5000; ++i)
    {
        const auto string = random_string(rng);
        const auto encoded = string::format("{}", Key{string.as_str()});
        const auto key = Key::from_str(encoded.as_str());
        ib::assert_(key.is_ok(), "string: {}\nkey: {}", string, encoded);
        ib::assert_eq(key.as_ok()->get(), string.as_str());
    }
}

IB_TEST(from_iter_formatting)
{
    auto features = Array{};
    features.push("node");
    features.push("mouth");
    ib::assert_eq(string::format("{}", Value{mem::move(features)}), R"(["node", "mouth"])");
}

IB_TEST(string_roundtrip)
{
    const auto encoded = string::format("{}", Value{"hello"});
    ib::assert_(Value::from_str(encoded.as_str()).is_ok(), "{}", encoded);
}

}  // namespace ib::toml_edit::test::encode
