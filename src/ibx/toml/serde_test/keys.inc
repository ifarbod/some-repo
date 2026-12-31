// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/{toml,toml_edit}/tests/serde/{de_key,ser_key}.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

namespace ib::IB_TOML_CRATE::test::keys
{

template <typename K>
struct Document
{
    collections::BTreeMap<K, String> map{};

public:
    IB_SERDE_FIELDS(Document, map)
};

struct Variant
{
    static constexpr Str VARIANTS[] = {"key"};

public:
    auto cmp(const Variant&) const -> i32 { return 0; }

    auto operator<=>(const Variant& other) const -> i32 { return this->cmp(other); }

    auto operator==(const Variant&) const -> bool { return true; }

    auto clone() const -> Variant { return {}; }

    void serialize(auto& ser) const { ser.serialize_unit_variant("key"); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Variant>
    {
        auto res = serde::deserialize_unit_enum(des, "Variant", VARIANTS);
        _TRY(res);
        return Variant{};
    }
};

/// every test of a kind of key. `literal` is how it is written in the test of the deserializer
template <typename K>
static void check(auto key, Str text, Str literal)
{
    using Map = collections::BTreeMap<K, String>;
    const auto format = [&](Str pattern, Str x)
    {
        auto res = String{};
        for (const auto c : pattern.as_bytes())
        {
            c == '$' ? res.push_str(x) : (void)res.as_mut_vec().push(c);
        }
        return res;
    };
    const auto map_json = format(R"({"$": "value"})", text);
    const auto json = format(R"({"map": {"$": "value"}})", text);

    // de_key: from_str, value_from_inline_table, from_inline_table, from_std_table
    check_ok(from_str<Map>(format("$ = 'value'", literal).as_str()), map_json.as_str());
    check_ok(value_from_str<Map>(format("{ $ = 'value' }", literal).as_str()), map_json.as_str());
    check_ok(from_str<Document<K>>(format("map = { $ = 'value' }", literal).as_str()), json.as_str());
    check_ok(from_str<Document<K>>(format("[map]\n$ = 'value'", literal).as_str()), json.as_str());

    // ser_key: to_string_value, to_string, to_string_pretty, and the same nested
    const auto input = map(K(mem::move(key)), s("value"));
    check_value(input, format("{ $ = \"value\" }", text).as_str());
    check_string(input, format("$ = \"value\"\n", text).as_str());
    check_pretty(input, format("$ = \"value\"\n", text).as_str());
    const auto nested = Document<K>{input.clone()};
    check_value(nested, format("{ map = { $ = \"value\" } }", text).as_str());
    check_string(nested, format(pick("[map]\n$ = \"value\"\n", "map = { $ = \"value\" }\n"), text).as_str());
    check_pretty(nested, format("[map]\n$ = \"value\"\n", text).as_str());
}

IB_TEST(string_key)
{
    check<String>(s("key"), "key", "key");
}

IB_TEST(variant_key)
{
    check<Variant>(Variant{}, "key", "key");
}

IB_TEST(bool_key)
{
    check<bool>(false, "false", "'false'");
}

IB_TEST(i16_key)
{
    check<i16>(i16(42), "42", "'42'");
}

// upstream has no test of it for toml_edit
IB_TEST(char_key)
{
    check<char32_t>(U'k', "k", "k");
}

}  // namespace ib::IB_TOML_CRATE::test::keys
