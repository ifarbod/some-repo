// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/{toml,toml_edit}/tests/serde/ser_to_string.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

namespace ib::IB_TOML_CRATE::test::ser_to_string
{

static void t(Str input, Str expected)
{
    ib::assert_eq(test::to_string(from_str<toml::Table>(input).unwrap()).unwrap(), expected);
}

struct User
{
    String name{};
    String surname{};

public:
    IB_SERDE_FIELDS(User, name, surname)
};

struct Users
{
    Vec<User> user{};

public:
    IB_SERDE_FIELDS(Users, user)
};

struct TwoUsers
{
    User user0{};
    User user1{};

public:
    IB_SERDE_FIELDS(TwoUsers, user0, user1)
};

static void check_start(const auto& val)
{
    ib::assert_(!test::to_string(val).unwrap().as_str().starts_with('\n'), "it starts with a line break");
    ib::assert_(!test::to_string_pretty(val).unwrap().as_str().starts_with('\n'), "it starts with a line break");
}

IB_TEST(no_unnecessary_newlines_array)
{
    check_start(Users{vec_of(User{s("John"), s("Doe")}, User{s("Jane"), s("Dough")})});
}

IB_TEST(no_unnecessary_newlines_table)
{
    check_start(TwoUsers{User{s("John"), s("Doe")}, User{s("Jane"), s("Dough")}});
}

IB_TEST(basic)
{
    t(
        "[example]\n"
        "array = [\"item 1\", \"item 2\"]\n"
        "empty = []\n"
        "oneline = \"this has no newlines.\"\n"
        "text = '''\n"
        "\n"
        "this is the first line\\nthis is the second line\n"
        "'''\n", pick(
        "[example]\n"
        "array = [\"item 1\", \"item 2\"]\n"
        "empty = []\n"
        "oneline = \"this has no newlines.\"\n"
        "text = '''\n"
        "\n"
        "this is the first line\\nthis is the second line\n"
        "'''\n", 
        "example = { array = [\"item 1\", \"item 2\"], empty = [], oneline = \"this has no newlines.\", text = '''\n"
        "\n"
        "this is the first line\\nthis is the second line\n"
        "''' }\n"));
}

IB_TEST(tricky)
{
    t(
        "[example]\n"
        "f = \"\\f\"\n"
        "glass = \"\"\"\n"
        "Nothing too unusual, except that I can eat glass in:\n"
        "- Greek: \316\234\317\200\316\277\317\201\317\216 \316\275\316\261 \317\206\316\254\317\211 \317\203\317\200\316\261\317\203\316\274\316\255\316\275\316\261 \316\263\317\205\316\261\316\273\316\271\316\254 \317\207\317\211\317\201\316\257\317\202 \316\275\316\261 \317\200\316\254\316\270\317\211 \317\204\316\257\317\200\316\277\317\204\316\261. \n"
        "- Polish: Mog\304\231 je\305\233\304\207 szk\305\202o, i mi nie szkodzi. \n"
        "- Hindi: \340\244\256\340\245\210\340\244\202 \340\244\225\340\244\276\340\244\201\340\244\232 \340\244\226\340\244\276 \340\244\270\340\244\225\340\244\244\340\244\276 \340\244\271\340\245\202\340\244\201, \340\244\256\340\245\201\340\244\235\340\245\207 \340\244\211\340\244\270 \340\244\270\340\245\207 \340\244\225\340\245\213\340\244\210 \340\244\252\340\245\200\340\244\241\340\244\276 \340\244\250\340\244\271\340\245\200\340\244\202 \340\244\271\340\245\213\340\244\244\340\245\200. \n"
        "- Japanese: \347\247\201\343\201\257\343\202\254\343\203\251\343\202\271\343\202\222\351\243\237\343\201\271\343\202\211\343\202\214\343\201\276\343\201\231\343\200\202\343\201\235\343\202\214\343\201\257\347\247\201\343\202\222\345\202\267\343\201\244\343\201\221\343\201\276\343\201\233\343\202\223\343\200\202 \n"
        "\"\"\"\n"
        "r = \"\\r\"\n"
        "r_newline = \"\"\"\n"
        "\\r\n"
        "\"\"\"\n"
        "single = \"this is a single line but has '' cuz it's tricky\"\n"
        "single_tricky = \"single line with ''' in it\"\n"
        "tabs = \"\"\"\n"
        "this is pretty standard\n"
        "\\texcept for some   \\ttabs right here\n"
        "\"\"\"\n"
        "text = \"\"\"\n"
        "this is the first line.\n"
        "This has a ''' in it and \"\"\\\" cuz it's tricky yo\n"
        "Also ' and \" because why not\n"
        "this is the fourth line\n"
        "\"\"\"\n", pick(
        "[example]\n"
        "f = \"\\f\"\n"
        "glass = \"\"\"\n"
        "Nothing too unusual, except that I can eat glass in:\n"
        "- Greek: \316\234\317\200\316\277\317\201\317\216 \316\275\316\261 \317\206\316\254\317\211 \317\203\317\200\316\261\317\203\316\274\316\255\316\275\316\261 \316\263\317\205\316\261\316\273\316\271\316\254 \317\207\317\211\317\201\316\257\317\202 \316\275\316\261 \317\200\316\254\316\270\317\211 \317\204\316\257\317\200\316\277\317\204\316\261. \n"
        "- Polish: Mog\304\231 je\305\233\304\207 szk\305\202o, i mi nie szkodzi. \n"
        "- Hindi: \340\244\256\340\245\210\340\244\202 \340\244\225\340\244\276\340\244\201\340\244\232 \340\244\226\340\244\276 \340\244\270\340\244\225\340\244\244\340\244\276 \340\244\271\340\245\202\340\244\201, \340\244\256\340\245\201\340\244\235\340\245\207 \340\244\211\340\244\270 \340\244\270\340\245\207 \340\244\225\340\245\213\340\244\210 \340\244\252\340\245\200\340\244\241\340\244\276 \340\244\250\340\244\271\340\245\200\340\244\202 \340\244\271\340\245\213\340\244\244\340\245\200. \n"
        "- Japanese: \347\247\201\343\201\257\343\202\254\343\203\251\343\202\271\343\202\222\351\243\237\343\201\271\343\202\211\343\202\214\343\201\276\343\201\231\343\200\202\343\201\235\343\202\214\343\201\257\347\247\201\343\202\222\345\202\267\343\201\244\343\201\221\343\201\276\343\201\233\343\202\223\343\200\202 \n"
        "\"\"\"\n"
        "r = \"\\r\"\n"
        "r_newline = \"\"\"\n"
        "\\r\n"
        "\"\"\"\n"
        "single = \"this is a single line but has '' cuz it's tricky\"\n"
        "single_tricky = \"single line with ''' in it\"\n"
        "tabs = \"\"\"\n"
        "this is pretty standard\n"
        "\\texcept for some   \\ttabs right here\n"
        "\"\"\"\n"
        "text = \"\"\"\n"
        "this is the first line.\n"
        "This has a ''' in it and \"\"\\\" cuz it's tricky yo\n"
        "Also ' and \" because why not\n"
        "this is the fourth line\n"
        "\"\"\"\n", 
        "example = { f = \"\\f\", glass = \"\"\"\n"
        "Nothing too unusual, except that I can eat glass in:\n"
        "- Greek: \316\234\317\200\316\277\317\201\317\216 \316\275\316\261 \317\206\316\254\317\211 \317\203\317\200\316\261\317\203\316\274\316\255\316\275\316\261 \316\263\317\205\316\261\316\273\316\271\316\254 \317\207\317\211\317\201\316\257\317\202 \316\275\316\261 \317\200\316\254\316\270\317\211 \317\204\316\257\317\200\316\277\317\204\316\261. \n"
        "- Polish: Mog\304\231 je\305\233\304\207 szk\305\202o, i mi nie szkodzi. \n"
        "- Hindi: \340\244\256\340\245\210\340\244\202 \340\244\225\340\244\276\340\244\201\340\244\232 \340\244\226\340\244\276 \340\244\270\340\244\225\340\244\244\340\244\276 \340\244\271\340\245\202\340\244\201, \340\244\256\340\245\201\340\244\235\340\245\207 \340\244\211\340\244\270 \340\244\270\340\245\207 \340\244\225\340\245\213\340\244\210 \340\244\252\340\245\200\340\244\241\340\244\276 \340\244\250\340\244\271\340\245\200\340\244\202 \340\244\271\340\245\213\340\244\244\340\245\200. \n"
        "- Japanese: \347\247\201\343\201\257\343\202\254\343\203\251\343\202\271\343\202\222\351\243\237\343\201\271\343\202\211\343\202\214\343\201\276\343\201\231\343\200\202\343\201\235\343\202\214\343\201\257\347\247\201\343\202\222\345\202\267\343\201\244\343\201\221\343\201\276\343\201\233\343\202\223\343\200\202 \n"
        "\"\"\", r = \"\\r\", r_newline = \"\"\"\n"
        "\\r\n"
        "\"\"\", single = \"this is a single line but has '' cuz it's tricky\", single_tricky = \"single line with ''' in it\", tabs = \"\"\"\n"
        "this is pretty standard\n"
        "\\texcept for some   \\ttabs right here\n"
        "\"\"\", text = \"\"\"\n"
        "this is the first line.\n"
        "This has a ''' in it and \"\"\\\" cuz it's tricky yo\n"
        "Also ' and \" because why not\n"
        "this is the fourth line\n"
        "\"\"\" }\n"));
}

IB_TEST(table_array)
{
    t(
        "\n"
        "[abc]\n"
        "doc = \"this is a table\"\n"
        "\n"
        "[[array]]\n"
        "key = \"foo\"\n"
        "\n"
        "[[array]]\n"
        "key = \"bar\"\n"
        "\n"
        "[example]\n"
        "single = \"this is a single line string\"\n", pick(
        "[abc]\n"
        "doc = \"this is a table\"\n"
        "\n"
        "[[array]]\n"
        "key = \"foo\"\n"
        "\n"
        "[[array]]\n"
        "key = \"bar\"\n"
        "\n"
        "[example]\n"
        "single = \"this is a single line string\"\n", 
        "abc = { doc = \"this is a table\" }\n"
        "array = [{ key = \"foo\" }, { key = \"bar\" }]\n"
        "example = { single = \"this is a single line string\" }\n"));
}

IB_TEST(empty_table)
{
    t("[example]\n", pick("[example]\n", "example = {}\n"));
}

IB_TEST(implicit_tables)
{
    if constexpr (IS_EDIT && !toml::Table::PRESERVES_ORDER)
    {
        // upstream runs the tests of toml_edit with `preserve_order`
        t(
            "\n"
            "authors = []\n"
            "name = \"foo\"\n"
            "version = \"0.0.0\"\n"
            "\n"
            "[profile.dev]\n"
            "debug = true\n",
            "authors = []\nname = \"foo\"\nprofile = { dev = { debug = true } }\nversion = \"0.0.0\"\n");
    }
    else
    {
        t(
            "\n"
            "authors = []\n"
            "name = \"foo\"\n"
            "version = \"0.0.0\"\n"
            "\n"
            "[profile.dev]\n"
            "debug = true\n", pick(
            "authors = []\n"
            "name = \"foo\"\n"
            "version = \"0.0.0\"\n"
            "\n"
            "[profile.dev]\n"
            "debug = true\n", 
            "authors = []\n"
            "name = \"foo\"\n"
            "version = \"0.0.0\"\n"
            "profile = { dev = { debug = true } }\n"));
    }
}

}  // namespace ib::IB_TOML_CRATE::test::ser_to_string
