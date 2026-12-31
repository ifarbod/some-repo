// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/{toml,toml_edit}/tests/serde/de_enum.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

namespace ib::IB_TOML_CRATE::test::de_enum
{

struct OuterStruct
{
    TheEnum inner{};

public:
    IB_SERDE_FIELDS(OuterStruct, inner)
};

IB_TEST(invalid_variant_returns_error_with_good_message_string)
{
    check_err(value_from_str<TheEnum>("\"NonExistent\""), "unknown variant `NonExistent`, expected one of `Plain`, `Tuple`, `NewType`, `Struct`\n");
    check_err(from_str<Val>("val = \"NonExistent\""), 
        "TOML parse error at line 1, column 7\n"
        "  |\n"
        "1 | val = \"NonExistent\"\n"
        "  |       ^^^^^^^^^^^^^\n"
        "unknown variant `NonExistent`, expected one of `Plain`, `Tuple`, `NewType`, `Struct`\n");
}

IB_TEST(invalid_variant_returns_error_with_good_message_inline_table)
{
    check_err(value_from_str<TheEnum>("{ NonExistent = {} }"), "unknown variant `NonExistent`, expected one of `Plain`, `Tuple`, `NewType`, `Struct`\n");
    check_err(from_str<Val>("val = { NonExistent = {} }"), 
        "TOML parse error at line 1, column 9\n"
        "  |\n"
        "1 | val = { NonExistent = {} }\n"
        "  |         ^^^^^^^^^^^\n"
        "unknown variant `NonExistent`, expected one of `Plain`, `Tuple`, `NewType`, `Struct`\n");
}

IB_TEST(enum_unit__value_from_str)
{
    check_ok(value_from_str<TheEnum>("\"Plain\""), R"("Plain")");
}

IB_TEST(enum_unit__from_str)
{
    check_ok(from_str<Val>("val = \"Plain\""), R"({"val": "Plain"})");
}

IB_TEST(enum_unit__value_from_inline_table)
{
    check_ok(value_from_str<TheEnum>("{ Plain = {} }"), R"("Plain")");
}

IB_TEST(enum_unit__from_inline_table)
{
    check_ok(from_str<Val>("val = { Plain = {} }"), R"({"val": "Plain"})");
}

IB_TEST(enum_unit__from_std_table)
{
    check_ok(from_str<TheEnum>("[Plain]"), R"("Plain")");
}

IB_TEST(enum_unit__extra_field_returns_expected_empty_table_error)
{
    check_err(value_from_str<TheEnum>("{ Plain = { extra_field = 404 } }"), "expected empty table\n");
    check_err(from_str<Val>("val = { Plain = { extra_field = 404 } }"), 
        "TOML parse error at line 1, column 17\n"
        "  |\n"
        "1 | val = { Plain = { extra_field = 404 } }\n"
        "  |                 ^^^^^^^^^^^^^^^^^^^^^\n"
        "expected empty table\n");
}

IB_TEST(enum_tuple__value_from_inline_table)
{
    check_ok(value_from_str<TheEnum>("{ Tuple = { 0 = -123, 1 = true } }"), R"({"Tuple": [-123, true]})");
}

IB_TEST(enum_tuple__from_inline_table)
{
    check_ok(from_str<Val>("val = { Tuple = { 0 = -123, 1 = true } }"), R"({"val": {"Tuple": [-123, true]}})");
}

IB_TEST(enum_tuple__from_std_table)
{
    check_ok(from_str<TheEnum>(
        "[Tuple]\n"
        "                0 = -123\n"
        "                1 = true\n"
        "                "), R"({"Tuple": [-123, true]})");
}

IB_TEST(enum_newtype__value_from_inline_table)
{
    check_ok(value_from_str<TheEnum>("{ NewType = \"value\" }"), R"({"NewType": "value"})");
}

IB_TEST(enum_newtype__from_inline_table)
{
    check_ok(from_str<Val>("val = { NewType = \"value\" }"), R"({"val": {"NewType": "value"}})");
}

IB_TEST(enum_newtype__from_std_table)
{
    check_ok(from_str<TheEnum>("NewType = \"value\""), R"({"NewType": "value"})");
    check_ok(from_str<Val>(
        "[val]\n"
        "                NewType = \"value\"\n"
        "                "), R"({"val": {"NewType": "value"}})");
}

IB_TEST(enum_struct__value_from_inline_table)
{
    check_ok(value_from_str<TheEnum>("{ Struct = { value = -123 } }"), R"({"Struct": {"value": -123}})");
}

IB_TEST(enum_struct__from_inline_table)
{
    check_ok(from_str<Val>("val = { Struct = { value = -123 } }"), R"({"val": {"Struct": {"value": -123}}})");
}

IB_TEST(enum_struct__from_std_table)
{
    check_ok(from_str<TheEnum>(
        "[Struct]\n"
        "                value = -123\n"
        "                "), R"({"Struct": {"value": -123}})");
}

IB_TEST(enum_struct__from_nested_std_table)
{
    check_ok(from_str<OuterStruct>(
        "[inner.Struct]\n"
        "                value = -123\n"
        "                "), R"({"inner": {"Struct": {"value": -123}}})");
}

IB_TEST(enum_struct__extra_field_returns_expected_empty_table_error_struct_variant)
{
    check_err(value_from_str<TheEnum>("{ Struct = { value = 123, extra_0 = 0, extra_1 = 1 } }"), "unexpected keys in table: extra_0, extra_1, available keys: value\n");
    check_err(from_str<Val>("val = { Struct = { value = 123, extra_0 = 0, extra_1 = 1 } }"), 
        "TOML parse error at line 1, column 33\n"
        "  |\n"
        "1 | val = { Struct = { value = 123, extra_0 = 0, extra_1 = 1 } }\n"
        "  |                                 ^^^^^^^\n"
        "unexpected keys in table: extra_0, extra_1, available keys: value\n");
}

static constexpr auto MULTI =
    Str{R"({"enums": ["Plain", {"Tuple": [-123, true]}, {"NewType": "value"}, {"Struct": {"value": -123}}]})"};

IB_TEST(array_enum__from_inline_tables)
{
    check_ok(from_str<Multi>(
        "\n"
        "            enums = [\n"
        "                { Plain = {} },\n"
        "                { Tuple = { 0 = -123, 1 = true } },\n"
        "                { NewType = \"value\" },\n"
        "                { Struct = { value = -123 } }\n"
        "            ]"), MULTI);
}

IB_TEST(array_enum__from_std_table)
{
    check_ok(from_str<Multi>(
        "[[enums]]\n"
        "            Plain = {}\n"
        "\n"
        "            [[enums]]\n"
        "            Tuple = { 0 = -123, 1 = true }\n"
        "\n"
        "            [[enums]]\n"
        "            NewType = \"value\"\n"
        "\n"
        "            [[enums]]\n"
        "            Struct = { value = -123 }\n"
        "            "), MULTI);
}

}  // namespace ib::IB_TOML_CRATE::test::de_enum
