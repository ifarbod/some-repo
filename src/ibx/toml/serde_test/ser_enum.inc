// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/{toml,toml_edit}/tests/serde/ser_enum.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

namespace ib::IB_TOML_CRATE::test::ser_enum
{

static auto multi() -> Multi
{
    return {vec_of(TheEnum::plain(), TheEnum::tuple(-123, true), TheEnum::new_type("value"), TheEnum::struct_(-123))};
}

IB_TEST(enum_unit__to_string_value)
{
    check_value(TheEnum::plain(), "\"Plain\"");
}

IB_TEST(enum_unit__nested_to_string_value)
{
    check_value(Val{TheEnum::plain()}, "{ val = \"Plain\" }");
}

IB_TEST(enum_unit__nested_to_string)
{
    check_string(Val{TheEnum::plain()}, "val = \"Plain\"\n");
}

IB_TEST(enum_unit__nested_to_string_pretty)
{
    check_pretty(Val{TheEnum::plain()}, "val = \"Plain\"\n");
}

IB_TEST(enum_tuple__to_string_value)
{
    check_value(TheEnum::tuple(-123, true), "{ Tuple = [-123, true] }");
}

IB_TEST(enum_tuple__nested_to_string_value)
{
    check_value(Val{TheEnum::tuple(-123, true)}, "{ val = { Tuple = [-123, true] } }");
}

IB_TEST(enum_tuple__nested_to_string)
{
    check_string(Val{TheEnum::tuple(-123, true)}, pick(
        "[val]\n"
        "Tuple = [-123, true]\n", "val = { Tuple = [-123, true] }\n"));
}

IB_TEST(enum_tuple__nested_to_string_pretty)
{
    check_pretty(Val{TheEnum::tuple(-123, true)}, 
        "[val]\n"
        "Tuple = [\n"
        "    -123,\n"
        "    true,\n"
        "]\n");
}

IB_TEST(enum_newtype__to_string_value)
{
    check_value(TheEnum::new_type("value"), "{ NewType = \"value\" }");
}

IB_TEST(enum_newtype__nested_to_string_value)
{
    check_value(Val{TheEnum::new_type("value")}, "{ val = { NewType = \"value\" } }");
}

IB_TEST(enum_newtype__nested_to_string)
{
    check_string(Val{TheEnum::new_type("value")}, pick(
        "[val]\n"
        "NewType = \"value\"\n", "val = { NewType = \"value\" }\n"));
}

IB_TEST(enum_newtype__nested_to_string_pretty)
{
    check_pretty(Val{TheEnum::new_type("value")}, 
        "[val]\n"
        "NewType = \"value\"\n");
}

IB_TEST(enum_struct__to_string_value)
{
    check_value(TheEnum::struct_(-123), "{ Struct = { value = -123 } }");
}

IB_TEST(enum_struct__nested_to_string_value)
{
    check_value(Val{TheEnum::struct_(-123)}, "{ val = { Struct = { value = -123 } } }");
}

IB_TEST(enum_struct__to_string)
{
    check_string(TheEnum::struct_(-123), pick(
        "[Struct]\n"
        "value = -123\n", "Struct = { value = -123 }\n"));
}

IB_TEST(enum_struct__to_string_pretty)
{
    check_pretty(TheEnum::struct_(-123), 
        "[Struct]\n"
        "value = -123\n");
}

IB_TEST(enum_struct__nested_to_string)
{
    check_string(Val{TheEnum::struct_(-123)}, pick(
        "[val.Struct]\n"
        "value = -123\n", "val = { Struct = { value = -123 } }\n"));
}

IB_TEST(enum_struct__nested_to_string_pretty)
{
    check_pretty(Val{TheEnum::struct_(-123)}, 
        "[val.Struct]\n"
        "value = -123\n");
}

IB_TEST(array_enum__to_string_value)
{
    check_value(multi(), "{ enums = [\"Plain\", { Tuple = [-123, true] }, { NewType = \"value\" }, { Struct = { value = -123 } }] }");
}

IB_TEST(array_enum__to_string)
{
    check_string(multi(), "enums = [\"Plain\", { Tuple = [-123, true] }, { NewType = \"value\" }, { Struct = { value = -123 } }]\n");
}

IB_TEST(array_enum__to_string_pretty)
{
    check_pretty(multi(), 
        "enums = [\n"
        "    \"Plain\",\n"
        "    { Tuple = [\n"
        "    -123,\n"
        "    true,\n"
        "] },\n"
        "    { NewType = \"value\" },\n"
        "    { Struct = { value = -123 } },\n"
        "]\n");
}

}  // namespace ib::IB_TOML_CRATE::test::ser_enum
