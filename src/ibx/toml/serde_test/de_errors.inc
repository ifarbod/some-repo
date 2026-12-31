// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/{toml,toml_edit}/tests/serde/de_errors.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

namespace ib::IB_TOML_CRATE::test::de_errors
{

template <typename T>
struct Child
{
    T c_a{};
    T c_b{};

public:
    IB_SERDE_FIELDS_DENY(Child, c_a, c_b)
};

template <typename T>
struct Parent
{
    T p_a{};
    Vec<Child<T>> p_b{};

public:
    IB_SERDE_FIELDS(Parent, p_a, p_b)
};

struct CasedString
{
    String text{};
    bool is_upper = false;

public:
    void serialize(auto& ser) const { ser.serialize_newtype_variant(is_upper ? "Uppercase" : "Lowercase", text); }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<CasedString>
    {
        auto text_res = des.template deserialize_any<String>();
        _TRY(text_res);
        auto text = text_res.unwrap_unchecked();
        if (text.is_empty())
        {
            return D::custom_error(serde::invalid_length(0, "a non-empty string").as_str());
        }
        auto lower = usize{0};
        auto upper = usize{0};
        for (const auto x : text.as_bytes())
        {
            lower += x >= 'a' && x <= 'z' ? 1 : 0;
            upper += x >= 'A' && x <= 'Z' ? 1 : 0;
        }
        if (lower != text.len() && upper != text.len())
        {
            const auto unexpected = serde::Unexpected::string(text.as_str());
            return D::custom_error(
                serde::invalid_value(unexpected.as_str(), "all lowercase or all uppercase").as_str());
        }
        return CasedString{mem::move(text), upper != 0};
    }
};

template <typename T>
static void bad(Str input, Str msg)
{
    check_err(from_str<T>(input), msg);
}

IB_TEST(custom_errors)
{
    using Cased = Parent<CasedString>;
    ib::assert_(from_str<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "            p_b = [{c_a = 'a', c_b = 'c'}]\n"
        "        ").is_ok(), "it is valid");
    // Custom error at p_b value.
    bad<Cased>(
        "\n"
        "            p_a = ''\n"
        "                # ^\n"
        "        ", 
        "TOML parse error at line 2, column 19\n"
        "  |\n"
        "2 |             p_a = ''\n"
        "  |                   ^^\n"
        "invalid length 0, expected a non-empty string\n");
    // Missing field in table.
    bad<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "          # ^\n"
        "        ", 
        "TOML parse error at line 1, column 1\n"
        "  |\n"
        "1 | \n"
        "  | ^\n"
        "missing field `p_b`\n");
    // Invalid type in p_b.
    bad<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "            p_b = 1\n"
        "                # ^\n"
        "        ", 
        "TOML parse error at line 3, column 19\n"
        "  |\n"
        "3 |             p_b = 1\n"
        "  |                   ^\n"
        "invalid type: integer `1`, expected a sequence\n");
    // Sub-table in Vec is missing a field.
    bad<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "            p_b = [\n"
        "                {c_a = 'a'}\n"
        "              # ^\n"
        "            ]\n"
        "        ", 
        "TOML parse error at line 4, column 17\n"
        "  |\n"
        "4 |                 {c_a = 'a'}\n"
        "  |                 ^^^^^^^^^^^\n"
        "missing field `c_b`\n");
    // Sub-table in Vec has a field with a bad value.
    bad<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "            p_b = [\n"
        "                {c_a = 'a', c_b = '*'}\n"
        "                                # ^\n"
        "            ]\n"
        "        ", 
        "TOML parse error at line 4, column 35\n"
        "  |\n"
        "4 |                 {c_a = 'a', c_b = '*'}\n"
        "  |                                   ^^^\n"
        "invalid value: string \"*\", expected all lowercase or all uppercase\n");
    // Sub-table in Vec is missing a field.
    bad<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "            p_b = [\n"
        "                {c_a = 'a', c_b = 'b'},\n"
        "                {c_a = 'aa'}\n"
        "              # ^\n"
        "            ]\n"
        "        ", 
        "TOML parse error at line 5, column 17\n"
        "  |\n"
        "5 |                 {c_a = 'aa'}\n"
        "  |                 ^^^^^^^^^^^^\n"
        "missing field `c_b`\n");
    // Sub-table in the middle of a Vec is missing a field.
    bad<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "            p_b = [\n"
        "                {c_a = 'a', c_b = 'b'},\n"
        "                {c_a = 'aa'},\n"
        "              # ^\n"
        "                {c_a = 'aaa', c_b = 'bbb'},\n"
        "            ]\n"
        "        ", 
        "TOML parse error at line 5, column 17\n"
        "  |\n"
        "5 |                 {c_a = 'aa'},\n"
        "  |                 ^^^^^^^^^^^^\n"
        "missing field `c_b`\n");
    // Sub-table in the middle of a Vec has a field with a bad value.
    bad<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "            p_b = [\n"
        "                {c_a = 'a', c_b = 'b'},\n"
        "                {c_a = 'aa', c_b = 1},\n"
        "                                 # ^\n"
        "                {c_a = 'aaa', c_b = 'bbb'},\n"
        "            ]\n"
        "        ", 
        "TOML parse error at line 5, column 36\n"
        "  |\n"
        "5 |                 {c_a = 'aa', c_b = 1},\n"
        "  |                                    ^\n"
        "invalid type: integer `1`, expected a string\n");
    // Sub-table in the middle of a Vec has an extra field.
    bad<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "            p_b = [\n"
        "                {c_a = 'a', c_b = 'b'},\n"
        "                {c_a = 'aa', c_b = 'bb', c_d = 'd'},\n"
        "              # ^\n"
        "                {c_a = 'aaa', c_b = 'bbb'},\n"
        "                {c_a = 'aaaa', c_b = 'bbbb'},\n"
        "            ]\n"
        "        ", 
        "TOML parse error at line 5, column 42\n"
        "  |\n"
        "5 |                 {c_a = 'aa', c_b = 'bb', c_d = 'd'},\n"
        "  |                                          ^^^\n"
        "unknown field `c_d`, expected `c_a` or `c_b`\n");
    // Sub-table in the middle of a Vec is missing a field.
    bad<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "            [[p_b]]\n"
        "            c_a = 'a'\n"
        "            c_b = 'b'\n"
        "            [[p_b]]\n"
        "            c_a = 'aa'\n"
        "            # c_b = 'bb' # <- missing field\n"
        "            [[p_b]]\n"
        "            c_a = 'aaa'\n"
        "            c_b = 'bbb'\n"
        "            [[p_b]]\n"
        "          # ^\n"
        "            c_a = 'aaaa'\n"
        "            c_b = 'bbbb'\n"
        "        ", 
        "TOML parse error at line 6, column 13\n"
        "  |\n"
        "6 |             [[p_b]]\n"
        "  |             ^^^^^^^\n"
        "missing field `c_b`\n");
    // Sub-table in the middle of a Vec has a field with a bad value.
    bad<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "            [[p_b]]\n"
        "            c_a = 'a'\n"
        "            c_b = 'b'\n"
        "            [[p_b]]\n"
        "            c_a = 'aa'\n"
        "            c_b = '*'\n"
        "                # ^\n"
        "            [[p_b]]\n"
        "            c_a = 'aaa'\n"
        "            c_b = 'bbb'\n"
        "        ", 
        "TOML parse error at line 8, column 19\n"
        "  |\n"
        "8 |             c_b = '*'\n"
        "  |                   ^^^\n"
        "invalid value: string \"*\", expected all lowercase or all uppercase\n");
    // Sub-table in the middle of a Vec has an extra field.
    bad<Cased>(
        "\n"
        "            p_a = 'a'\n"
        "            [[p_b]]\n"
        "            c_a = 'a'\n"
        "            c_b = 'b'\n"
        "            [[p_b]]\n"
        "            c_a = 'aa'\n"
        "            c_d = 'dd' # unknown field\n"
        "          # ^\n"
        "            [[p_b]]\n"
        "            c_a = 'aaa'\n"
        "            c_b = 'bbb'\n"
        "            [[p_b]]\n"
        "            c_a = 'aaaa'\n"
        "            c_b = 'bbbb'\n"
        "        ", 
        "TOML parse error at line 8, column 13\n"
        "  |\n"
        "8 |             c_d = 'dd' # unknown field\n"
        "  |             ^^^\n"
        "unknown field `c_d`, expected `c_a` or `c_b`\n");
}

IB_TEST(serde_derive_deserialize_errors)
{
    bad<Parent<String>>(
        "\n"
        "            p_a = ''\n"
        "          # ^\n"
        "        ", 
        "TOML parse error at line 1, column 1\n"
        "  |\n"
        "1 | \n"
        "  | ^\n"
        "missing field `p_b`\n");
    bad<Parent<String>>(
        "\n"
        "            p_a = ''\n"
        "            p_b = [\n"
        "                {c_a = ''}\n"
        "              # ^\n"
        "            ]\n"
        "        ", 
        "TOML parse error at line 4, column 17\n"
        "  |\n"
        "4 |                 {c_a = ''}\n"
        "  |                 ^^^^^^^^^^\n"
        "missing field `c_b`\n");
    bad<Parent<String>>(
        "\n"
        "            p_a = ''\n"
        "            p_b = [\n"
        "                {c_a = '', c_b = 1}\n"
        "                               # ^\n"
        "            ]\n"
        "        ", 
        "TOML parse error at line 4, column 34\n"
        "  |\n"
        "4 |                 {c_a = '', c_b = 1}\n"
        "  |                                  ^\n"
        "invalid type: integer `1`, expected a string\n");
    bad<Parent<String>>(
        "\n"
        "            p_a = ''\n"
        "            p_b = [\n"
        "                {c_a = '', c_b = '', c_d = ''},\n"
        "              # ^\n"
        "            ]\n"
        "        ", 
        "TOML parse error at line 4, column 38\n"
        "  |\n"
        "4 |                 {c_a = '', c_b = '', c_d = ''},\n"
        "  |                                      ^^^\n"
        "unknown field `c_d`, expected `c_a` or `c_b`\n");
    bad<Parent<String>>(
        "\n"
        "            p_a = 'a'\n"
        "            p_b = [\n"
        "                {c_a = '', c_b = 1, c_d = ''},\n"
        "                               # ^\n"
        "            ]\n"
        "        ", 
        "TOML parse error at line 4, column 34\n"
        "  |\n"
        "4 |                 {c_a = '', c_b = 1, c_d = ''},\n"
        "  |                                  ^\n"
        "invalid type: integer `1`, expected a string\n");
}

}  // namespace ib::IB_TOML_CRATE::test::de_errors
