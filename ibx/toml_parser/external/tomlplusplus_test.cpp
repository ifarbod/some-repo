// Copyright (c) Mark Gillard <mark.gillard@outlook.com.au>
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: the inputs of toml++'s tests with the results they expect, taken out of its C++ test sources.
// See docs/THIRD_PARTY.md.

#include "toml_parser/external.hpp"

// left out: cases of the syntax that no release of TOML has (hexadecimal floats, `+` and Unicode in bare
// keys), cases that TOML 1.1 accepts (`\xHH`, trailing commas and line breaks in inline tables, arrays of different
// types), a limit on the digits of a float, and the older copy of the toml-test suite

namespace ib::toml_parser::testdata
{

static constexpr ExternalCase TOMLPLUSPLUS[] = {
    {"conformance_iarna_invalid.cpp:172", ExternalCase::Kind::Rejected,
        {"# INVALID TOML DOC\r\n"
         "fruit = []\r\n"
         "\r\n"
         "[[fruit]] # Not allowed",
            57},
        {}},
    {"conformance_iarna_invalid.cpp:177", ExternalCase::Kind::Rejected,
        {"# INVALID TOML DOC\r\n"
         "[[fruit]]\r\n"
         "  name = \"apple\"\r\n"
         "\r\n"
         "  [[fruit.variety]]\r\n"
         "    name = \"red delicious\"\r\n"
         "\r\n"
         "  # This table conflicts with the previous table\r\n"
         "  [fruit.variety]\r\n"
         "    name = \"granny smith\"",
            196},
        {}},
    {"conformance_iarna_invalid.cpp:182", ExternalCase::Kind::Rejected, {"bare!key = 123", 14}, {}},
    {"conformance_iarna_invalid.cpp:187", ExternalCase::Kind::Rejected,
        {"barekey\r\n"
         "   = 123",
            17},
        {}},
    {"conformance_iarna_invalid.cpp:192", ExternalCase::Kind::Rejected, {"barekey =", 9}, {}},
    {"conformance_iarna_invalid.cpp:197", ExternalCase::Kind::Rejected, {"a = \"null\" # \000", 14}, {}},
    {"conformance_iarna_invalid.cpp:202", ExternalCase::Kind::Rejected, {"a = \"ctrl-P\" # \020", 16}, {}},
    {"conformance_iarna_invalid.cpp:207", ExternalCase::Kind::Rejected, {"a = \"ctrl-_\" # \037", 16}, {}},
    {"conformance_iarna_invalid.cpp:212", ExternalCase::Kind::Rejected, {"a = \"0x7f\" # \177", 14}, {}},
    {"conformance_iarna_invalid.cpp:217", ExternalCase::Kind::Rejected,
        {"[product]\r\n"
         "type = { name = \"Nail\" }\r\n"
         "type.edible = false  # INVALID",
            67},
        {}},
    {"conformance_iarna_invalid.cpp:222", ExternalCase::Kind::Rejected,
        {"[product]\r\n"
         "type.name = \"Nail\"\r\n"
         "type = { edible = false }  # INVALID",
            67},
        {}},
    {"conformance_iarna_invalid.cpp:236", ExternalCase::Kind::Rejected, {"int = 0123", 10}, {}},
    {"conformance_iarna_invalid.cpp:241", ExternalCase::Kind::Rejected, {"bin = +0b10", 11}, {}},
    {"conformance_iarna_invalid.cpp:246", ExternalCase::Kind::Rejected, {"hex = +0xab", 11}, {}},
    {"conformance_iarna_invalid.cpp:251", ExternalCase::Kind::Rejected, {"oct = +0o23", 11}, {}},
    {"conformance_iarna_invalid.cpp:256", ExternalCase::Kind::Rejected, {"key = # INVALID", 15}, {}},
    {"conformance_iarna_invalid.cpp:261", ExternalCase::Kind::Rejected,
        {"first = \"Tom\" last = \"Preston-Werner\" # INVALID", 47}, {}},
    {"conformance_iarna_invalid.cpp:266", ExternalCase::Kind::Rejected,
        {"# THE FOLLOWING IS INVALID\r\n"
         "\r\n"
         "# This defines the value of fruit.apple to be an integer.\r\n"
         "fruit.apple = 1\r\n"
         "\r\n"
         "# But then this treats fruit.apple like it's a table.\r\n"
         "# You can't turn an integer into a table.\r\n"
         "fruit.apple.smooth = true",
            231},
        {}},
    {"conformance_iarna_invalid.cpp:271", ExternalCase::Kind::Rejected,
        {"# DO NOT DO THIS\r\n"
         "name = \"Tom\"\r\n"
         "name = \"Pradyun\"",
            48},
        {}},
    {"conformance_iarna_invalid.cpp:276", ExternalCase::Kind::Rejected, {"= \"no key name\"  # INVALID", 26}, {}},
    {"conformance_iarna_invalid.cpp:281", ExternalCase::Kind::Rejected, {"a = \"null\000\"", 11}, {}},
    {"conformance_iarna_invalid.cpp:286", ExternalCase::Kind::Rejected, {"a = \"ctrl-P\020\"", 13}, {}},
    {"conformance_iarna_invalid.cpp:291", ExternalCase::Kind::Rejected, {"a = \"ctrl-_\037\"", 13}, {}},
    {"conformance_iarna_invalid.cpp:296", ExternalCase::Kind::Rejected, {"a = \"0x7f\177\"", 11}, {}},
    {"conformance_iarna_invalid.cpp:301", ExternalCase::Kind::Rejected, {"a = \"\"\"null\000\"\"\"", 15}, {}},
    {"conformance_iarna_invalid.cpp:306", ExternalCase::Kind::Rejected, {"a = \"\"\"null\020\"\"\"", 15}, {}},
    {"conformance_iarna_invalid.cpp:311", ExternalCase::Kind::Rejected, {"a = \"\"\"null\037\"\"\"", 15}, {}},
    {"conformance_iarna_invalid.cpp:316", ExternalCase::Kind::Rejected, {"a = \"\"\"null\177\"\"\"", 15}, {}},
    {"conformance_iarna_invalid.cpp:321", ExternalCase::Kind::Rejected,
        {"a = \"\"\"\r\n"
         "  foo \\ \\n\r\n"
         "  bar\"\"\"",
            29},
        {}},
    {"conformance_iarna_invalid.cpp:327", ExternalCase::Kind::Rejected, {"a = \"\"\"\\UFFFFFFFF\"\"\"", 20}, {}},
    {"conformance_iarna_invalid.cpp:334", ExternalCase::Kind::Rejected, {"a = \"\"\"\\U00D80000\"\"\"", 20}, {}},
    {"conformance_iarna_invalid.cpp:341", ExternalCase::Kind::Rejected,
        {"str5 = \"\"\"Here are three quotation marks: \"\"\".\"\"\"", 49}, {}},
    {"conformance_iarna_invalid.cpp:346", ExternalCase::Kind::Rejected, {"a = \"\"\"\\@\"\"\"", 12}, {}},
    {"conformance_iarna_invalid.cpp:352", ExternalCase::Kind::Rejected, {"a = \"\\UFFFFFFFF\"", 16}, {}},
    {"conformance_iarna_invalid.cpp:358", ExternalCase::Kind::Rejected, {"a = \"\\U00D80000\"", 16}, {}},
    {"conformance_iarna_invalid.cpp:364", ExternalCase::Kind::Rejected, {"a = \"\\@\"", 8}, {}},
    {"conformance_iarna_invalid.cpp:369", ExternalCase::Kind::Rejected, {"a = 'null\000'", 11}, {}},
    {"conformance_iarna_invalid.cpp:374", ExternalCase::Kind::Rejected, {"a = 'null\020'", 11}, {}},
    {"conformance_iarna_invalid.cpp:379", ExternalCase::Kind::Rejected, {"a = 'null\037'", 11}, {}},
    {"conformance_iarna_invalid.cpp:384", ExternalCase::Kind::Rejected, {"a = 'null\177'", 11}, {}},
    {"conformance_iarna_invalid.cpp:389", ExternalCase::Kind::Rejected, {"a = '''null\000'''", 15}, {}},
    {"conformance_iarna_invalid.cpp:394", ExternalCase::Kind::Rejected, {"a = '''null\020'''", 15}, {}},
    {"conformance_iarna_invalid.cpp:399", ExternalCase::Kind::Rejected, {"a = '''null\037'''", 15}, {}},
    {"conformance_iarna_invalid.cpp:404", ExternalCase::Kind::Rejected, {"a = '''null\177'''", 15}, {}},
    {"conformance_iarna_invalid.cpp:409", ExternalCase::Kind::Rejected,
        {"apos15 = '''Here are fifteen apostrophes: ''''''''''''''''''  # INVALID", 71}, {}},
    {"conformance_iarna_invalid.cpp:414", ExternalCase::Kind::Rejected,
        {"# DO NOT DO THIS\r\n"
         "\r\n"
         "[fruit]\r\n"
         "apple = \"red\"\r\n"
         "\r\n"
         "[fruit]\r\n"
         "orange = \"orange\"",
            72},
        {}},
    {"conformance_iarna_invalid.cpp:419", ExternalCase::Kind::Rejected,
        {"# DO NOT DO THIS EITHER\r\n"
         "\r\n"
         "[fruit]\r\n"
         "apple = \"red\"\r\n"
         "\r\n"
         "[fruit.apple]\r\n"
         "texture = \"smooth\"",
            86},
        {}},
    {"conformance_iarna_invalid.cpp:424", ExternalCase::Kind::Rejected,
        {"[fruit]\r\n"
         "apple.color = \"red\"\r\n"
         "apple.taste.sweet = true\r\n"
         "\r\n"
         "[fruit.apple]  # INVALID",
            82},
        {}},
    {"conformance_iarna_invalid.cpp:429", ExternalCase::Kind::Rejected,
        {"[fruit]\r\n"
         "apple.color = \"red\"\r\n"
         "apple.taste.sweet = true\r\n"
         "\r\n"
         "[fruit.apple.taste]  # INVALID",
            88},
        {}},
    {"conformance_iarna_invalid.cpp:434", ExternalCase::Kind::Rejected,
        {"[fruit.physical]  # subtable, but to which parent element should it belong?\r\n"
         "  color = \"red\"\r\n"
         "  shape = \"round\"\r\n"
         "\r\n"
         "[[fruit]]  # parser must throw an error upon discovering that \"fruit\" is\r\n"
         "           # an array rather than a table\r\n"
         "  name = \"apple\"",
            248},
        {}},
    {"conformance_iarna_invalid.cpp:444", ExternalCase::Kind::Rejected,
        {"# INVALID TOML DOC\r\n"
         "[[fruit]]\r\n"
         "  name = \"apple\"\r\n"
         "\r\n"
         "  [[fruit.variety]]\r\n"
         "    name = \"red delicious\"\r\n"
         "\r\n"
         "  # INVALID: This table conflicts with the previous array of tables\r\n"
         "  [fruit.variety]\r\n"
         "    name = \"granny smith\"\r\n"
         "\r\n"
         "  [fruit.physical]\r\n"
         "    color = \"red\"\r\n"
         "    shape = \"round\"",
            277},
        {}},
    {"conformance_iarna_invalid.cpp:449", ExternalCase::Kind::Rejected,
        {"# INVALID TOML DOC\r\n"
         "[[fruit]]\r\n"
         "  name = \"apple\"\r\n"
         "\r\n"
         "  [[fruit.variety]]\r\n"
         "    name = \"red delicious\"\r\n"
         "\r\n"
         "  [fruit.physical]\r\n"
         "    color = \"red\"\r\n"
         "    shape = \"round\"\r\n"
         "\r\n"
         "  # INVALID: This array of tables conflicts with the previous table\r\n"
         "  [[fruit.physical]]\r\n"
         "    color = \"green\"",
            274},
        {}},
    {"conformance_iarna_valid.cpp:296", ExternalCase::Kind::Document, {"integers = [ 1, 2, 3 ]", 22},

        "{\"integers\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}, "
        "{\"type\": \"integer\", \"value\": \"3\"}]}"},
    {"conformance_iarna_valid.cpp:314", ExternalCase::Kind::Document,
        {"colors = [ \"red\", \"yellow\", \"green\" ]", 37},

        "{\"colors\": [{\"type\": \"string\", \"value\": \"red\"}, {\"type\": \"string\", \"value\": \"yellow\"}, "
        "{\"type\": \"string\", \"value\": \"green\"}]}"},
    {"conformance_iarna_valid.cpp:332", ExternalCase::Kind::Document,
        {"nested_array_of_int = [ [ 1, 2 ], [3, 4, 5] ]", 45},

        "{\"nested_array_of_int\": [[{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": "
        "\"2\"}], [{\"type\": \"integer\", \"value\": \"3\"}, {\"type\": \"integer\", \"value\": \"4\"}, {\"type\": "
        "\"integer\", \"value\": \"5\"}]]}"},
    {"conformance_iarna_valid.cpp:356", ExternalCase::Kind::Document,
        {"string_array = [ \"all\", 'strings', \"\"\"are the same\"\"\", '''type''']", 66},

        "{\"string_array\": [{\"type\": \"string\", \"value\": \"all\"}, {\"type\": \"string\", \"value\": "
        "\"strings\"}, {\"type\": \"string\", \"value\": \"are the same\"}, {\"type\": \"string\", \"value\": "
        "\"type\"}]}"},
    {"conformance_iarna_valid.cpp:375", ExternalCase::Kind::Document,
        {"nested_mixed_array = [ [ 1, 2 ], [\"a\", \"b\", \"c\"] ]", 50},

        "{\"nested_mixed_array\": [[{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": "
        "\"2\"}], [{\"type\": \"string\", \"value\": \"a\"}, {\"type\": \"string\", \"value\": \"b\"}, {\"type\": "
        "\"string\", \"value\": \"c\"}]]}"},
    {"conformance_iarna_valid.cpp:399", ExternalCase::Kind::Document,
        {"integers2 = [\r\n"
         "  1, 2, 3\r\n"
         "]",
            27},

        "{\"integers2\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}, "
        "{\"type\": \"integer\", \"value\": \"3\"}]}"},
    {"conformance_iarna_valid.cpp:417", ExternalCase::Kind::Document,
        {"integers3 = [\r\n"
         "  1,\r\n"
         "  2, # this is ok\r\n"
         "]",
            41},

        "{\"integers3\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}]}"},
    {"conformance_iarna_valid.cpp:434", ExternalCase::Kind::Document, {"numbers = [ 0.1, 0.2, 0.5, 1, 2, 5 ]", 36},

        "{\"numbers\": [{\"type\": \"float\", \"value\": \"0.1\"}, {\"type\": \"float\", \"value\": \"0.2\"}, "
        "{\"type\": \"float\", \"value\": \"0.5\"}, {\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", "
        "\"value\": \"2\"}, {\"type\": \"integer\", \"value\": \"5\"}]}"},
    {"conformance_iarna_valid.cpp:455", ExternalCase::Kind::Document,
        {"contributors = [\r\n"
         "  \"Foo Bar <foo@example.com>\",\r\n"
         "  { name = \"Baz Qux\", email = \"bazqux@example.com\", url = \"https://example.com/bazqux\" }\r\n"
         "]",
            141},

        "{\"contributors\": [{\"type\": \"string\", \"value\": \"Foo Bar <foo@example.com>\"}, {\"name\": {\"type\": "
        "\"string\", \"value\": \"Baz Qux\"}, \"email\": {\"type\": \"string\", \"value\": \"bazqux@example.com\"}, "
        "\"url\": {\"type\": \"string\", \"value\": \"https://example.com/bazqux\"}}]}"},
    {"conformance_iarna_valid.cpp:476", ExternalCase::Kind::Document,
        {"[[products]]\r\n"
         "name = \"Hammer\"\r\n"
         "sku = 738594937\r\n"
         "\r\n"
         "[[products]]\r\n"
         "\r\n"
         "[[products]]\r\n"
         "name = \"Nail\"\r\n"
         "sku = 284758393\r\n"
         "color = \"gray\"",
            126},

        "{\"products\": [{\"name\": {\"type\": \"string\", \"value\": \"Hammer\"}, \"sku\": {\"type\": \"integer\", "
        "\"value\": \"738594937\"}}, {}, {\"name\": {\"type\": \"string\", \"value\": \"Nail\"}, \"sku\": {\"type\": "
        "\"integer\", \"value\": \"284758393\"}, \"color\": {\"type\": \"string\", \"value\": \"gray\"}}]}"},
    {"conformance_iarna_valid.cpp:501", ExternalCase::Kind::Document,
        {"[[fruit]]\r\n"
         "  name = \"apple\"\r\n"
         "\r\n"
         "  [fruit.physical]\r\n"
         "    color = \"red\"\r\n"
         "    shape = \"round\"\r\n"
         "\r\n"
         "  [[fruit.variety]]\r\n"
         "    name = \"red delicious\"\r\n"
         "\r\n"
         "  [[fruit.variety]]\r\n"
         "    name = \"granny smith\"\r\n"
         "\r\n"
         "[[fruit]]\r\n"
         "  name = \"banana\"\r\n"
         "\r\n"
         "  [[fruit.variety]]\r\n"
         "    name = \"plantain\"",
            268},

        "{\"fruit\": [{\"name\": {\"type\": \"string\", \"value\": \"apple\"}, \"physical\": {\"color\": {\"type\": "
        "\"string\", \"value\": \"red\"}, \"shape\": {\"type\": \"string\", \"value\": \"round\"}}, \"variety\": "
        "[{\"name\": {\"type\": \"string\", \"value\": \"red delicious\"}}, {\"name\": {\"type\": \"string\", "
        "\"value\": \"granny smith\"}}]}, {\"name\": {\"type\": \"string\", \"value\": \"banana\"}, \"variety\": "
        "[{\"name\": {\"type\": \"string\", \"value\": \"plantain\"}}]}]}"},
    {"conformance_iarna_valid.cpp:542", ExternalCase::Kind::Document,
        {"points = [ { x = 1, y = 2, z = 3 },\r\n"
         "           { x = 7, y = 8, z = 9 },\r\n"
         "           { x = 2, y = 4, z = 8 } ]",
            110},

        "{\"points\": [{\"x\": {\"type\": \"integer\", \"value\": \"1\"}, \"y\": {\"type\": \"integer\", \"value\": "
        "\"2\"}, \"z\": {\"type\": \"integer\", \"value\": \"3\"}}, {\"x\": {\"type\": \"integer\", \"value\": \"7\"}, "
        "\"y\": {\"type\": \"integer\", \"value\": \"8\"}, \"z\": {\"type\": \"integer\", \"value\": \"9\"}}, {\"x\": "
        "{\"type\": \"integer\", \"value\": \"2\"}, \"y\": {\"type\": \"integer\", \"value\": \"4\"}, \"z\": "
        "{\"type\": \"integer\", \"value\": \"8\"}}]}"},
    {"conformance_iarna_valid.cpp:572", ExternalCase::Kind::Document, {"bool1 = true", 12},

        "{\"bool1\": {\"type\": \"bool\", \"value\": \"true\"}}"},
    {"conformance_iarna_valid.cpp:585", ExternalCase::Kind::Document, {"bool1 = false", 13},

        "{\"bool1\": {\"type\": \"bool\", \"value\": \"false\"}}"},
    {"conformance_iarna_valid.cpp:598", ExternalCase::Kind::Document,
        {"# TOML is case sensitive.\r\n"
         "abc = 123\r\n"
         "ABC = 456",
            47},

        "{\"abc\": {\"type\": \"integer\", \"value\": \"123\"}, \"ABC\": {\"type\": \"integer\", \"value\": \"456\"}}"},
    {"conformance_iarna_valid.cpp:612", ExternalCase::Kind::Document,
        {"# eol commetns can go anywhere\r\n"
         "abc = [ # this is valid\r\n"
         "  123,#as is this\r\n"
         "  456    #so is  this\r\n"
         "  ]# and this\r\n"
         "# here too",
            124},

        "{\"abc\": [{\"type\": \"integer\", \"value\": \"123\"}, {\"type\": \"integer\", \"value\": \"456\"}]}"},
    {"conformance_iarna_valid.cpp:629", ExternalCase::Kind::Document, {"another = \"# This is not a comment\"", 35},

        "{\"another\": {\"type\": \"string\", \"value\": \"# This is not a comment\"}}"},
    {"conformance_iarna_valid.cpp:642", ExternalCase::Kind::Document,
        {"# This is a full-line\tcomment with a tab in the middle\r\n"
         "key = \"value\" # This is a commen\twith a tab in the middle at the end of a line",
            134},

        "{\"key\": {\"type\": \"string\", \"value\": \"value\"}}"},
    {"conformance_iarna_valid.cpp:655", ExternalCase::Kind::Document,
        {"# This is a full-line comment\r\n"
         "key = \"value\" # This is a comment at the end of a line",
            85},

        "{\"key\": {\"type\": \"string\", \"value\": \"value\"}}"},
    {"conformance_iarna_valid.cpp:668", ExternalCase::Kind::Document, {"ld1 = 1979-05-27", 16},

        "{\"ld1\": {\"type\": \"date-local\", \"value\": \"1979-05-27\"}}"},
    {"conformance_iarna_valid.cpp:681", ExternalCase::Kind::Document, {"odt1 = 1979-05-27T07:32:00Z", 27},

        "{\"odt1\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00Z\"}}"},
    {"conformance_iarna_valid.cpp:694", ExternalCase::Kind::Document, {"odt2 = 1979-05-27T00:32:00-07:00", 32},

        "{\"odt2\": {\"type\": \"datetime\", \"value\": \"1979-05-27T00:32:00-07:00\"}}"},
    {"conformance_iarna_valid.cpp:707", ExternalCase::Kind::Document, {"odt3 = 1979-05-27T00:32:00.999999-07:00", 39},

        "{\"odt3\": {\"type\": \"datetime\", \"value\": \"1979-05-27T00:32:00.999999-07:00\"}}"},
    {"conformance_iarna_valid.cpp:721", ExternalCase::Kind::Document, {"odt4 = 1979-05-27 07:32:00Z", 27},

        "{\"odt4\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00Z\"}}"},
    {"conformance_iarna_valid.cpp:734", ExternalCase::Kind::Document, {"odt5 = 1979-05-27T07:32:00.123Z", 31},

        "{\"odt5\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00.123Z\"}}"},
    {"conformance_iarna_valid.cpp:748", ExternalCase::Kind::Document, {"ldt1 = 1979-05-27T07:32:00", 26},

        "{\"ldt1\": {\"type\": \"datetime-local\", \"value\": \"1979-05-27T07:32:00\"}}"},
    {"conformance_iarna_valid.cpp:761", ExternalCase::Kind::Document,
        {"name = \"Orange\"\r\n"
         "physical.color = \"orange\"\r\n"
         "physical.shape = \"round\"\r\n"
         "site.\"google.com\" = true",
            94},

        "{\"name\": {\"type\": \"string\", \"value\": \"Orange\"}, \"physical\": {\"color\": {\"type\": \"string\", "
        "\"value\": \"orange\"}, \"shape\": {\"type\": \"string\", \"value\": \"round\"}}, \"site\": {\"google.com\": "
        "{\"type\": \"bool\", \"value\": \"true\"}}}"},
    {"conformance_iarna_valid.cpp:783", ExternalCase::Kind::Document, {"a  .  b = 23", 12},

        "{\"a\": {\"b\": {\"type\": \"integer\", \"value\": \"23\"}}}"},
    {"conformance_iarna_valid.cpp:799", ExternalCase::Kind::Document, {"a  \t.  b = 23", 13},

        "{\"a\": {\"b\": {\"type\": \"integer\", \"value\": \"23\"}}}"},
    {"conformance_iarna_valid.cpp:815", ExternalCase::Kind::Document,
        {"\"\" = \"blank\"     # VALID but discouraged", 40},

        "{\"\": {\"type\": \"string\", \"value\": \"blank\"}}"},
    {"conformance_iarna_valid.cpp:828", ExternalCase::Kind::Document,
        {"'' = \"blank\"     # VALID but discouraged", 40},

        "{\"\": {\"type\": \"string\", \"value\": \"blank\"}}"},
    {"conformance_iarna_valid.cpp:841", ExternalCase::Kind::Document,
        {"# This makes the key \"fruit\" into a table.\r\n"
         "fruit.apple.smooth = true\r\n"
         "\r\n"
         "# So then you can add to the table \"fruit\" like so:\r\n"
         "fruit.orange = 2",
            142},

        "{\"fruit\": {\"apple\": {\"smooth\": {\"type\": \"bool\", \"value\": \"true\"}}, \"orange\": {\"type\": "
        "\"integer\", \"value\": \"2\"}}}"},
    {"conformance_iarna_valid.cpp:861", ExternalCase::Kind::Document,
        {"# VALID BUT DISCOURAGED\r\n"
         "\r\n"
         "apple.type = \"fruit\"\r\n"
         "orange.type = \"fruit\"\r\n"
         "\r\n"
         "apple.skin = \"thin\"\r\n"
         "orange.skin = \"thick\"\r\n"
         "\r\n"
         "apple.color = \"red\"\r\n"
         "orange.color = \"orange\"",
            164},

        "{\"apple\": {\"type\": {\"type\": \"string\", \"value\": \"fruit\"}, \"skin\": {\"type\": \"string\", "
        "\"value\": \"thin\"}, \"color\": {\"type\": \"string\", \"value\": \"red\"}}, \"orange\": {\"type\": "
        "{\"type\": \"string\", \"value\": \"fruit\"}, \"skin\": {\"type\": \"string\", \"value\": \"thick\"}, "
        "\"color\": {\"type\": \"string\", \"value\": \"orange\"}}}"},
    {"conformance_iarna_valid.cpp:885", ExternalCase::Kind::Document,
        {"# RECOMMENDED\r\n"
         "\r\n"
         "apple.type = \"fruit\"\r\n"
         "apple.skin = \"thin\"\r\n"
         "apple.color = \"red\"\r\n"
         "\r\n"
         "orange.type = \"fruit\"\r\n"
         "orange.skin = \"thick\"\r\n"
         "orange.color = \"orange\"",
            152},

        "{\"apple\": {\"type\": {\"type\": \"string\", \"value\": \"fruit\"}, \"skin\": {\"type\": \"string\", "
        "\"value\": \"thin\"}, \"color\": {\"type\": \"string\", \"value\": \"red\"}}, \"orange\": {\"type\": "
        "{\"type\": \"string\", \"value\": \"fruit\"}, \"skin\": {\"type\": \"string\", \"value\": \"thick\"}, "
        "\"color\": {\"type\": \"string\", \"value\": \"orange\"}}}"},
    {"conformance_iarna_valid.cpp:909", ExternalCase::Kind::Document, {"flt1 = +1.0", 11},

        "{\"flt1\": {\"type\": \"float\", \"value\": \"1.0\"}}"},
    {"conformance_iarna_valid.cpp:922", ExternalCase::Kind::Document, {"sf1 = inf  # positive infinity", 30},

        "{\"sf1\": {\"type\": \"float\", \"value\": \"inf\"}}"},
    {"conformance_iarna_valid.cpp:935", ExternalCase::Kind::Document, {"sf2 = +inf # positive infinity", 30},

        "{\"sf2\": {\"type\": \"float\", \"value\": \"inf\"}}"},
    {"conformance_iarna_valid.cpp:948", ExternalCase::Kind::Document, {"sf2 = -inf # negative infinity", 30},

        "{\"sf2\": {\"type\": \"float\", \"value\": \"-inf\"}}"},
    {"conformance_iarna_valid.cpp:961", ExternalCase::Kind::Document,
        {"sf4 = nan  # actual sNaN/qNaN encoding is implementation specific", 65},

        "{\"sf4\": {\"type\": \"float\", \"value\": \"nan\"}}"},
    {"conformance_iarna_valid.cpp:974", ExternalCase::Kind::Document, {"sf5 = +nan # same as `nan`", 26},

        "{\"sf5\": {\"type\": \"float\", \"value\": \"nan\"}}"},
    {"conformance_iarna_valid.cpp:987", ExternalCase::Kind::Document,
        {"sf6 = -nan # valid, actual encoding is implementation specific", 62},

        "{\"sf6\": {\"type\": \"float\", \"value\": \"nan\"}}"},
    {"conformance_iarna_valid.cpp:1000", ExternalCase::Kind::Document, {"flt2 = 3.1415", 13},

        "{\"flt2\": {\"type\": \"float\", \"value\": \"3.1415\"}}"},
    {"conformance_iarna_valid.cpp:1013", ExternalCase::Kind::Document, {"flt3 = -0.01", 12},

        "{\"flt3\": {\"type\": \"float\", \"value\": \"-0.01\"}}"},
    {"conformance_iarna_valid.cpp:1026", ExternalCase::Kind::Document, {"flt4 = 5e+22", 12},

        "{\"flt4\": {\"type\": \"float\", \"value\": \"5e+22\"}}"},
    {"conformance_iarna_valid.cpp:1039", ExternalCase::Kind::Document, {"flt5 = 1e06", 11},

        "{\"flt5\": {\"type\": \"float\", \"value\": \"1000000.0\"}}"},
    {"conformance_iarna_valid.cpp:1052", ExternalCase::Kind::Document, {"flt6 = -2E-2", 12},

        "{\"flt6\": {\"type\": \"float\", \"value\": \"-0.02\"}}"},
    {"conformance_iarna_valid.cpp:1065", ExternalCase::Kind::Document, {"flt7 = 6.626e-34", 16},

        "{\"flt7\": {\"type\": \"float\", \"value\": \"6.626e-34\"}}"},
    {"conformance_iarna_valid.cpp:1078", ExternalCase::Kind::Document, {"flt8 = 224_617.445_991_228", 26},

        "{\"flt8\": {\"type\": \"float\", \"value\": \"224617.445991228\"}}"},
    {"conformance_iarna_valid.cpp:1091", ExternalCase::Kind::Document, {"flt9 = -0e0", 11},

        "{\"flt9\": {\"type\": \"float\", \"value\": \"-0.0\"}}"},
    {"conformance_iarna_valid.cpp:1104", ExternalCase::Kind::Document, {"int1 = +99", 10},

        "{\"int1\": {\"type\": \"integer\", \"value\": \"99\"}}"},
    {"conformance_iarna_valid.cpp:1117", ExternalCase::Kind::Document, {"int2 = 42", 9},

        "{\"int2\": {\"type\": \"integer\", \"value\": \"42\"}}"},
    {"conformance_iarna_valid.cpp:1130", ExternalCase::Kind::Document, {"int3 = 0", 8},

        "{\"int3\": {\"type\": \"integer\", \"value\": \"0\"}}"},
    {"conformance_iarna_valid.cpp:1143", ExternalCase::Kind::Document, {"int3 = +0", 9},

        "{\"int3\": {\"type\": \"integer\", \"value\": \"0\"}}"},
    {"conformance_iarna_valid.cpp:1156", ExternalCase::Kind::Document, {"int3 = -0", 9},

        "{\"int3\": {\"type\": \"integer\", \"value\": \"0\"}}"},
    {"conformance_iarna_valid.cpp:1169", ExternalCase::Kind::Document, {"int4 = -17", 10},

        "{\"int4\": {\"type\": \"integer\", \"value\": \"-17\"}}"},
    {"conformance_iarna_valid.cpp:1182", ExternalCase::Kind::Document, {"int5 = 1_000", 12},

        "{\"int5\": {\"type\": \"integer\", \"value\": \"1000\"}}"},
    {"conformance_iarna_valid.cpp:1195", ExternalCase::Kind::Document, {"int6 = 5_349_221", 16},

        "{\"int6\": {\"type\": \"integer\", \"value\": \"5349221\"}}"},
    {"conformance_iarna_valid.cpp:1208", ExternalCase::Kind::Document,
        {"int7 = 1_2_3_4_5     # VALID but discouraged", 44},

        "{\"int7\": {\"type\": \"integer\", \"value\": \"12345\"}}"},
    {"conformance_iarna_valid.cpp:1221", ExternalCase::Kind::Document, {"bin1 = 0b11010110", 17},

        "{\"bin1\": {\"type\": \"integer\", \"value\": \"214\"}}"},
    {"conformance_iarna_valid.cpp:1234", ExternalCase::Kind::Document, {"hex1 = 0xDEADBEEF", 17},

        "{\"hex1\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"conformance_iarna_valid.cpp:1247", ExternalCase::Kind::Document, {"hex2 = 0xdeadbeef", 17},

        "{\"hex2\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"conformance_iarna_valid.cpp:1260", ExternalCase::Kind::Document, {"hex3 = 0xdead_beef", 18},

        "{\"hex3\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"conformance_iarna_valid.cpp:1273", ExternalCase::Kind::Document, {"max=9_223_372_036_854_775_807", 29},

        "{\"max\": {\"type\": \"integer\", \"value\": \"9223372036854775807\"}}"},
    {"conformance_iarna_valid.cpp:1286", ExternalCase::Kind::Document, {"min=-9_223_372_036_854_775_808", 30},

        "{\"min\": {\"type\": \"integer\", \"value\": \"-9223372036854775808\"}}"},
    {"conformance_iarna_valid.cpp:1299", ExternalCase::Kind::Document, {"oct1 = 0o01234567", 17},

        "{\"oct1\": {\"type\": \"integer\", \"value\": \"342391\"}}"},
    {"conformance_iarna_valid.cpp:1312", ExternalCase::Kind::Document,
        {"oct2 = 0o755 # useful for Unix file permissions", 47},

        "{\"oct2\": {\"type\": \"integer\", \"value\": \"493\"}}"},
    {"conformance_iarna_valid.cpp:1325", ExternalCase::Kind::Document, {"key = \"value\"", 13},

        "{\"key\": {\"type\": \"string\", \"value\": \"value\"}}"},
    {"conformance_iarna_valid.cpp:1338", ExternalCase::Kind::Document, {"bare_key = \"value\"", 18},

        "{\"bare_key\": {\"type\": \"string\", \"value\": \"value\"}}"},
    {"conformance_iarna_valid.cpp:1351", ExternalCase::Kind::Document, {"bare-key = \"value\"", 18},

        "{\"bare-key\": {\"type\": \"string\", \"value\": \"value\"}}"},
    {"conformance_iarna_valid.cpp:1364", ExternalCase::Kind::Document, {"1234 = \"value\"", 14},

        "{\"1234\": {\"type\": \"string\", \"value\": \"value\"}}"},
    {"conformance_iarna_valid.cpp:1377", ExternalCase::Kind::Document, {"1234=\"value\"", 12},

        "{\"1234\": {\"type\": \"string\", \"value\": \"value\"}}"},
    {"conformance_iarna_valid.cpp:1390", ExternalCase::Kind::Document, {"-=1", 3},

        "{\"-\": {\"type\": \"integer\", \"value\": \"1\"}}"},
    {"conformance_iarna_valid.cpp:1403", ExternalCase::Kind::Document, {"_=1", 3},

        "{\"_\": {\"type\": \"integer\", \"value\": \"1\"}}"},
    {"conformance_iarna_valid.cpp:1416", ExternalCase::Kind::Document, {"-_-_-_-_-=1", 11},

        "{\"-_-_-_-_-\": {\"type\": \"integer\", \"value\": \"1\"}}"},
    {"conformance_iarna_valid.cpp:1429", ExternalCase::Kind::Document, {"3.14159 = \"pi\"", 14},

        "{\"3\": {\"14159\": {\"type\": \"string\", \"value\": \"pi\"}}}"},
    {"conformance_iarna_valid.cpp:1445", ExternalCase::Kind::Document,
        {"abc = 123\n"
         "def = 456",
            19},

        "{\"abc\": {\"type\": \"integer\", \"value\": \"123\"}, \"def\": {\"type\": \"integer\", \"value\": \"456\"}}"},
    {"conformance_iarna_valid.cpp:1459", ExternalCase::Kind::Document,
        {"abc = 123\r\n"
         "def = 456",
            20},

        "{\"abc\": {\"type\": \"integer\", \"value\": \"123\"}, \"def\": {\"type\": \"integer\", \"value\": \"456\"}}"},
    {"conformance_iarna_valid.cpp:1473", ExternalCase::Kind::Document,
        {"abc = 123\r\n"
         "def = 456\n"
         "ghi = 789",
            30},

        "{\"abc\": {\"type\": \"integer\", \"value\": \"123\"}, \"def\": {\"type\": \"integer\", \"value\": \"456\"}, "
        "\"ghi\": {\"type\": \"integer\", \"value\": \"789\"}}"},
    {"conformance_iarna_valid.cpp:1488", ExternalCase::Kind::Document, {"'quoted \"value\"' = \"value\"", 26},

        "{\"quoted \\\"value\\\"\": {\"type\": \"string\", \"value\": \"value\"}}"},
    {"conformance_iarna_valid.cpp:1501", ExternalCase::Kind::Document,
        {"# This is a TOML document.\r\n"
         "\r\n"
         "title = \"TOML Example\"\r\n"
         "\r\n"
         "[owner]\r\n"
         "name = \"Tom Preston-Werner\"\r\n"
         "dob = 1979-05-27T07:32:00-08:00 # First class dates\r\n"
         "\r\n"
         "[database]\r\n"
         "server = \"192.168.1.1\"\r\n"
         "ports = [ 8001, 8001, 8002 ]\r\n"
         "connection_max = 5000\r\n"
         "enabled = true\r\n"
         "\r\n"
         "[servers]\r\n"
         "\r\n"
         "  # Indentation (tabs and/or spaces) is allowed but not required\r\n"
         "  [servers.alpha]\r\n"
         "  ip = \"10.0.0.1\"\r\n"
         "  dc = \"eqdc10\"\r\n"
         "\r\n"
         "  [servers.beta]\r\n"
         "  ip = \"10.0.0.2\"\r\n"
         "  dc = \"eqdc10\"\r\n"
         "\r\n"
         "[clients]\r\n"
         "data = [ [\"gamma\", \"delta\"], [1, 2] ]\r\n"
         "\r\n"
         "# Line breaks are OK when inside arrays\r\n"
         "hosts = [\r\n"
         "  \"alpha\",\r\n"
         "  \"omega\"\r\n"
         "]",
            576},

        "{\"title\": {\"type\": \"string\", \"value\": \"TOML Example\"}, \"owner\": {\"name\": {\"type\": \"string\", "
        "\"value\": \"Tom Preston-Werner\"}, \"dob\": {\"type\": \"datetime\", \"value\": "
        "\"1979-05-27T07:32:00-08:00\"}}, \"database\": {\"server\": {\"type\": \"string\", \"value\": "
        "\"192.168.1.1\"}, \"ports\": [{\"type\": \"integer\", \"value\": \"8001\"}, {\"type\": \"integer\", "
        "\"value\": \"8001\"}, {\"type\": \"integer\", \"value\": \"8002\"}], \"connection_max\": {\"type\": "
        "\"integer\", \"value\": \"5000\"}, \"enabled\": {\"type\": \"bool\", \"value\": \"true\"}}, \"servers\": "
        "{\"alpha\": {\"ip\": {\"type\": \"string\", \"value\": \"10.0.0.1\"}, \"dc\": {\"type\": \"string\", "
        "\"value\": \"eqdc10\"}}, \"beta\": {\"ip\": {\"type\": \"string\", \"value\": \"10.0.0.2\"}, \"dc\": "
        "{\"type\": \"string\", \"value\": \"eqdc10\"}}}, \"clients\": {\"data\": [[{\"type\": \"string\", \"value\": "
        "\"gamma\"}, {\"type\": \"string\", \"value\": \"delta\"}], [{\"type\": \"integer\", \"value\": \"1\"}, "
        "{\"type\": \"integer\", \"value\": \"2\"}]], \"hosts\": [{\"type\": \"string\", \"value\": \"alpha\"}, "
        "{\"type\": \"string\", \"value\": \"omega\"}]}}"},
    // toml++ writes the line breaks of a string as \n, toml-rs keeps them
    {"conformance_iarna_valid.cpp:1563", ExternalCase::Kind::Document,
        {"str1 = \"\"\"\r\n"
         "Roses are red\r\n"
         "Violets are blue\"\"\"",
            46},

        "{\"str1\": {\"type\": \"string\", \"value\": \"Roses are red\\r\\nViolets are blue\"}}"},
    {"conformance_iarna_valid.cpp:1577", ExternalCase::Kind::Document,
        {"str = \"\"\"\r\n"
         "The quick brown \\\r\n"
         "\r\n"
         "\r\n"
         "  fox jumps over \\\r\n"
         "    the lazy dog.\"\"\"",
            74},

        "{\"str\": {\"type\": \"string\", \"value\": \"The quick brown fox jumps over the lazy dog.\"}}"},
    {"conformance_iarna_valid.cpp:1590", ExternalCase::Kind::Document,
        {"str = \"\"\"\\\r\n"
         "      The quick brown \\\r\n"
         "      fox jumps over \\\r\n"
         "      the lazy dog.\\\r\n"
         "      \"\"\"",
            92},

        "{\"str\": {\"type\": \"string\", \"value\": \"The quick brown fox jumps over the lazy dog.\"}}"},
    {"conformance_iarna_valid.cpp:1603", ExternalCase::Kind::Document,
        {"a = \"\"\"abc\\   \r\n"
         "def\"\"\"",
            22},

        "{\"a\": {\"type\": \"string\", \"value\": \"abcdef\"}}"},
    // toml++ writes the line breaks of a string as \n, toml-rs keeps them
    {"conformance_iarna_valid.cpp:1616", ExternalCase::Kind::Document,
        {"ml-escaped-nl = \"\"\"\r\n"
         "  foo \\\r\n"
         "  bar \\\\\r\n"
         "  baz \\\\\\\r\n"
         "  quux\"\"\"",
            60},

        "{\"ml-escaped-nl\": {\"type\": \"string\", \"value\": \"  foo bar \\\\\\r\\n  baz \\\\quux\"}}"},
    {"conformance_iarna_valid.cpp:1630", ExternalCase::Kind::Document,
        {"str4 = \"\"\"Here are two quotation marks: \"\". Simple enough.\"\"\"", 61},

        "{\"str4\": {\"type\": \"string\", \"value\": \"Here are two quotation marks: \\\"\\\". Simple enough.\"}}"},
    {"conformance_iarna_valid.cpp:1643", ExternalCase::Kind::Document,
        {"str5 = \"\"\"Here are three quotation marks: \"\"\\\".\"\"\"", 50},

        "{\"str5\": {\"type\": \"string\", \"value\": \"Here are three quotation marks: \\\"\\\"\\\".\"}}"},
    {"conformance_iarna_valid.cpp:1656", ExternalCase::Kind::Document,
        {"str6 = \"\"\"Here are fifteen quotation marks: \"\"\\\"\"\"\\\"\"\"\\\"\"\"\\\"\"\"\\\".\"\"\"", 68},

        "{\"str6\": {\"type\": \"string\", \"value\": \"Here are fifteen quotation marks: "
        "\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\".\"}}"},
    {"conformance_iarna_valid.cpp:1669", ExternalCase::Kind::Document,
        {"str7 = \"\"\"\"This,\" she said, \"is just a pointless statement.\"\"\"\"", 63},

        "{\"str7\": {\"type\": \"string\", \"value\": \"\\\"This,\\\" she said, \\\"is just a pointless "
        "statement.\\\"\"}}"},
    {"conformance_iarna_valid.cpp:1682", ExternalCase::Kind::Document, {"str = \"\"\"This is a\ttab\"\"\"", 25},

        "{\"str\": {\"type\": \"string\", \"value\": \"This is a\\ttab\"}}"},
    {"conformance_iarna_valid.cpp:1695", ExternalCase::Kind::Document, {"str = \"This is a\ttab\"", 21},

        "{\"str\": {\"type\": \"string\", \"value\": \"This is a\\ttab\"}}"},
    {"conformance_iarna_valid.cpp:1708", ExternalCase::Kind::Document, {"a = \"\\b\"", 8},

        "{\"a\": {\"type\": \"string\", \"value\": \"\\b\"}}"},
    {"conformance_iarna_valid.cpp:1721", ExternalCase::Kind::Document, {"a = \"\\t\"", 8},

        "{\"a\": {\"type\": \"string\", \"value\": \"\\t\"}}"},
    {"conformance_iarna_valid.cpp:1734", ExternalCase::Kind::Document, {"a = \"\\n\"", 8},

        "{\"a\": {\"type\": \"string\", \"value\": \"\\n\"}}"},
    {"conformance_iarna_valid.cpp:1748", ExternalCase::Kind::Document, {"a = \"\\f\"", 8},

        "{\"a\": {\"type\": \"string\", \"value\": \"\\f\"}}"},
    {"conformance_iarna_valid.cpp:1761", ExternalCase::Kind::Document, {"a = \"\\r\"", 8},

        "{\"a\": {\"type\": \"string\", \"value\": \"\\r\"}}"},
    {"conformance_iarna_valid.cpp:1774", ExternalCase::Kind::Document, {"a = \"\\\"\"", 8},

        "{\"a\": {\"type\": \"string\", \"value\": \"\\\"\"}}"},
    {"conformance_iarna_valid.cpp:1787", ExternalCase::Kind::Document, {"a = \"\\\\\"", 8},

        "{\"a\": {\"type\": \"string\", \"value\": \"\\\\\"}}"},
    {"conformance_iarna_valid.cpp:1800", ExternalCase::Kind::Document, {"a = \"\\u0000\"", 12},

        "{\"a\": {\"type\": \"string\", \"value\": \"\\u0000\"}}"},
    {"conformance_iarna_valid.cpp:1813", ExternalCase::Kind::Document, {"a = \"\\U00000000\"", 16},

        "{\"a\": {\"type\": \"string\", \"value\": \"\\u0000\"}}"},
    {"conformance_iarna_valid.cpp:1826", ExternalCase::Kind::Document,
        {"winpath  = 'C:\\Users\\nodejs\\templates'", 38},

        "{\"winpath\": {\"type\": \"string\", \"value\": \"C:\\\\Users\\\\nodejs\\\\templates\"}}"},
    {"conformance_iarna_valid.cpp:1839", ExternalCase::Kind::Document,
        {"winpath2 = '\\\\ServerX\\admin$\\system32\\'", 39},

        "{\"winpath2\": {\"type\": \"string\", \"value\": \"\\\\\\\\ServerX\\\\admin$\\\\system32\\\\\"}}"},
    {"conformance_iarna_valid.cpp:1852", ExternalCase::Kind::Document, {"quoted   = 'Tom \"Dubs\" Preston-Werner'", 38},

        "{\"quoted\": {\"type\": \"string\", \"value\": \"Tom \\\"Dubs\\\" Preston-Werner\"}}"},
    {"conformance_iarna_valid.cpp:1865", ExternalCase::Kind::Document, {"regex    = '<\\i\\c*\\s*>'", 23},

        "{\"regex\": {\"type\": \"string\", \"value\": \"<\\\\i\\\\c*\\\\s*>\"}}"},
    {"conformance_iarna_valid.cpp:1878", ExternalCase::Kind::Document,
        {"regex2 = '''I [dw]on't need \\d{2} apples'''", 43},

        "{\"regex2\": {\"type\": \"string\", \"value\": \"I [dw]on't need \\\\d{2} apples\"}}"},
    // toml++ writes the line breaks of a string as \n, toml-rs keeps them
    {"conformance_iarna_valid.cpp:1891", ExternalCase::Kind::Document,
        {"lines  = '''\r\n"
         "The first newline is\r\n"
         "trimmed in raw strings.\r\n"
         "   All other whitespace\r\n"
         "   is preserved.\r\n"
         "'''",
            107},

        "{\"lines\": {\"type\": \"string\", \"value\": \"The first newline is\\r\\ntrimmed in raw strings.\\r\\n   All "
        "other whitespace\\r\\n   is preserved.\\r\\n\"}}"},
    {"conformance_iarna_valid.cpp:1908", ExternalCase::Kind::Document,
        {"quot15 = '''Here are fifteen quotation marks: \"\"\"\"\"\"\"\"\"\"\"\"\"\"\"'''", 64},

        "{\"quot15\": {\"type\": \"string\", \"value\": \"Here are fifteen quotation marks: "
        "\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\"}}"},
    {"conformance_iarna_valid.cpp:1921", ExternalCase::Kind::Document,
        {"str = ''''That,' she said, 'is still pointless.''''", 51},

        "{\"str\": {\"type\": \"string\", \"value\": \"'That,' she said, 'is still pointless.'\"}}"},
    {"conformance_iarna_valid.cpp:1934", ExternalCase::Kind::Document,
        {"[table-1]\r\n"
         "key1 = \"some string\"\r\n"
         "key2 = 123\r\n"
         "\r\n"
         "[table-2]\r\n"
         "key1 = \"another string\"\r\n"
         "key2 = 456",
            93},

        "{\"table-1\": {\"key1\": {\"type\": \"string\", \"value\": \"some string\"}, \"key2\": {\"type\": "
        "\"integer\", \"value\": \"123\"}}, \"table-2\": {\"key1\": {\"type\": \"string\", \"value\": \"another "
        "string\"}, \"key2\": {\"type\": \"integer\", \"value\": \"456\"}}}"},
    {"conformance_iarna_valid.cpp:1956", ExternalCase::Kind::Document,
        {"[dog.\"tater.man\"]\r\n"
         "type.name = \"pug\"",
            36},

        "{\"dog\": {\"tater.man\": {\"type\": {\"name\": {\"type\": \"string\", \"value\": \"pug\"}}}}}"},
    {"conformance_iarna_valid.cpp:1978", ExternalCase::Kind::Document, {"[a.b.c]", 7},

        "{\"a\": {\"b\": {\"c\": {}}}}"},
    {"conformance_iarna_valid.cpp:1997", ExternalCase::Kind::Document, {"[ d.e.f ]          # same as [d.e.f]", 36},

        "{\"d\": {\"e\": {\"f\": {}}}}"},
    {"conformance_iarna_valid.cpp:2016", ExternalCase::Kind::Document, {"[ g .  h  . i ]    # same as [g.h.i]", 36},

        "{\"g\": {\"h\": {\"i\": {}}}}"},
    {"conformance_iarna_valid.cpp:2035", ExternalCase::Kind::Document,
        {"# [x] you\r\n"
         "# [x.y] don't\r\n"
         "# [x.y.z] need these\r\n"
         "[x.y.z.w] # for this to work\r\n"
         "[x] # defining a super-table afterwards is ok",
            123},

        "{\"x\": {\"y\": {\"z\": {\"w\": {}}}}}"},
    {"conformance_iarna_valid.cpp:2057", ExternalCase::Kind::Document,
        {"[fruit]\r\n"
         "apple.color = \"red\"\r\n"
         "apple.taste.sweet = true\r\n"
         "\r\n"
         "[fruit.apple.texture]  # you can add sub-tables\r\n"
         "smooth = true",
            120},

        "{\"fruit\": {\"apple\": {\"color\": {\"type\": \"string\", \"value\": \"red\"}, \"taste\": {\"sweet\": "
        "{\"type\": \"bool\", \"value\": \"true\"}}, \"texture\": {\"smooth\": {\"type\": \"bool\", \"value\": "
        "\"true\"}}}}}"},
    {"conformance_iarna_valid.cpp:2084", ExternalCase::Kind::Document,
        {"name = { first = \"Tom\", last = \"Preston-Werner\" }", 49},

        "{\"name\": {\"first\": {\"type\": \"string\", \"value\": \"Tom\"}, \"last\": {\"type\": \"string\", "
        "\"value\": \"Preston-Werner\"}}}"},
    {"conformance_iarna_valid.cpp:2101", ExternalCase::Kind::Document, {"point = { x = 1, y = 2 }", 24},

        "{\"point\": {\"x\": {\"type\": \"integer\", \"value\": \"1\"}, \"y\": {\"type\": \"integer\", \"value\": "
        "\"2\"}}}"},
    {"conformance_iarna_valid.cpp:2118", ExternalCase::Kind::Document, {"animal = { type.name = \"pug\" } ", 31},

        "{\"animal\": {\"type\": {\"name\": {\"type\": \"string\", \"value\": \"pug\"}}}}"},
    {"conformance_iarna_valid.cpp:2137", ExternalCase::Kind::Document, {"[table]", 7},

        "{\"table\": {}}"},
    {"conformance_iarna_valid.cpp:2150", ExternalCase::Kind::Document, {"lt1 = 07:32:00", 14},

        "{\"lt1\": {\"type\": \"time-local\", \"value\": \"07:32:00\"}}"},
    {"conformance_iarna_valid.cpp:2165", ExternalCase::Kind::Document, {"\"\312\216\307\235\312\236\" = \"value\"", 18},

        "{\"\\u028e\\u01dd\\u029e\": {\"type\": \"string\", \"value\": \"value\"}}"},
    {"conformance_iarna_valid.cpp:2178", ExternalCase::Kind::Document,
        {"str = \"I'm a string. \\\"You can quote me\\\". Name\\tJos\\u00E9\\nLocation\\tSF.\"", 74},

        "{\"str\": {\"type\": \"string\", \"value\": \"I'm a string. \\\"You can quote me\\\". "
        "Name\\tJos\\u00e9\\nLocation\\tSF.\"}}"},
    {"conformance_iarna_valid.cpp:2192", ExternalCase::Kind::Document,
        {"[ j . \"\312\236\" . 'l' ]  # same as [j.\"\312\236\".'l']", 42},

        "{\"j\": {\"\\u029e\": {\"l\": {}}}}"},
    {"parsing_arrays.cpp:10", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\tintegers = [ 1, 2, 3 ]\n"
         "\t\t\t\t\t\t\t\tintegers2 = [\n"
         "\t\t\t\t\t\t\t\t\t1, 2, 3\n"
         "\t\t\t\t\t\t\t\t]\n"
         "\t\t\t\t\t\t\t\tintegers3 = [\n"
         "\t\t\t\t\t\t\t\t\t1,\n"
         "\t\t\t\t\t\t\t\t\t2, # this is ok\n"
         "\t\t\t\t\t\t\t\t]\n"
         "\t\t\t\t\t\t\t\tcolors = [ \"red\", \"yellow\", \"green\" ]\n"
         "\t\t\t\t\t\t\t\tnested_array_of_int = [ [ 1, 2 ], [3, 4, 5] ]\n"
         "\t\t\t\t\t\t\t\tnested_mixed_array = [ [ 1, 2 ], [\"a\", \"b\", \"c\"] ]\n"
         "\t\t\t\t\t\t\t\tstring_array = [ \"all\", 'strings', \"\"\"are the same\"\"\", '''type''' ]\n"
         "\t\t\t\t\t\t\t",
            392},

        "{\"integers/0\": {\"type\": \"integer\", \"value\": \"1\"}, \"integers/1\": {\"type\": \"integer\", "
        "\"value\": \"2\"}, \"integers/2\": {\"type\": \"integer\", \"value\": \"3\"}, \"integers2/0\": {\"type\": "
        "\"integer\", \"value\": \"1\"}, \"integers2/1\": {\"type\": \"integer\", \"value\": \"2\"}, \"integers2/2\": "
        "{\"type\": \"integer\", \"value\": \"3\"}, \"integers3/0\": {\"type\": \"integer\", \"value\": \"1\"}, "
        "\"integers3/1\": {\"type\": \"integer\", \"value\": \"2\"}, \"colors/0\": {\"type\": \"string\", \"value\": "
        "\"red\"}, \"colors/1\": {\"type\": \"string\", \"value\": \"yellow\"}, \"colors/2\": {\"type\": \"string\", "
        "\"value\": \"green\"}, \"nested_array_of_int/0/0\": {\"type\": \"integer\", \"value\": \"1\"}, "
        "\"nested_array_of_int/0/1\": {\"type\": \"integer\", \"value\": \"2\"}, \"nested_array_of_int/1/0\": "
        "{\"type\": \"integer\", \"value\": \"3\"}, \"nested_array_of_int/1/1\": {\"type\": \"integer\", \"value\": "
        "\"4\"}, \"nested_array_of_int/1/2\": {\"type\": \"integer\", \"value\": \"5\"}, \"nested_mixed_array/0/0\": "
        "{\"type\": \"integer\", \"value\": \"1\"}, \"nested_mixed_array/0/1\": {\"type\": \"integer\", \"value\": "
        "\"2\"}, \"nested_mixed_array/1/0\": {\"type\": \"string\", \"value\": \"a\"}, \"nested_mixed_array/1/1\": "
        "{\"type\": \"string\", \"value\": \"b\"}, \"nested_mixed_array/1/2\": {\"type\": \"string\", \"value\": "
        "\"c\"}, \"string_array/0\": {\"type\": \"string\", \"value\": \"all\"}, \"string_array/1\": {\"type\": "
        "\"string\", \"value\": \"strings\"}, \"string_array/2\": {\"type\": \"string\", \"value\": \"are the same\"}, "
        "\"string_array/3\": {\"type\": \"string\", \"value\": \"type\"}}"},
    {"parsing_arrays.cpp:138", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t# Mixed-type arrays are allowed\n"
         "\t\t\t\t\t\t\t\tnumbers = [ 0.1, 0.2, 0.5, 1, 2, 5 ]\n"
         "\t\t\t\t\t\t\t\tcontributors = [\n"
         "\t\t\t\t\t\t\t\t  \"Foo Bar <foo@example.com>\",\n"
         "\t\t\t\t\t\t\t\t  { name = \"Baz Qux\", email = \"bazqux@example.com\", url = \"https://example.com/bazqux\" "
         "}\n"
         "\t\t\t\t\t\t\t\t]\n"
         "\t\t\t\t\t\t\t",
            264},

        "{\"numbers/0\": {\"type\": \"float\", \"value\": \"0.1\"}, \"numbers/1\": {\"type\": \"float\", \"value\": "
        "\"0.2\"}, \"numbers/2\": {\"type\": \"float\", \"value\": \"0.5\"}, \"numbers/3\": {\"type\": \"integer\", "
        "\"value\": \"1\"}, \"numbers/4\": {\"type\": \"integer\", \"value\": \"2\"}, \"numbers/5\": {\"type\": "
        "\"integer\", \"value\": \"5\"}, \"contributors/0\": {\"type\": \"string\", \"value\": \"Foo Bar "
        "<foo@example.com>\"}, \"contributors/1/name\": {\"type\": \"string\", \"value\": \"Baz Qux\"}, "
        "\"contributors/1/email\": {\"type\": \"string\", \"value\": \"bazqux@example.com\"}, \"contributors/1/url\": "
        "{\"type\": \"string\", \"value\": \"https://example.com/bazqux\"}}"},
    {"parsing_booleans.cpp:10", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\tbool1 = true\n"
         "\t\t\t\t\t\t\t\tbool2 = false\n"
         "\t\t\t\t\t\t\t",
            51},

        "{\"bool1\": {\"type\": \"bool\", \"value\": \"true\"}, \"bool2\": {\"type\": \"bool\", \"value\": "
        "\"false\"}}"},
    {"parsing_booleans.cpp:22", ExternalCase::Kind::Rejected, {"bool = True", 11}, {}},
    {"parsing_booleans.cpp:23", ExternalCase::Kind::Rejected, {"bool = TRUE", 11}, {}},
    {"parsing_booleans.cpp:24", ExternalCase::Kind::Rejected, {"bool = tRUE", 11}, {}},
    {"parsing_booleans.cpp:25", ExternalCase::Kind::Rejected, {"bool = False", 12}, {}},
    {"parsing_booleans.cpp:26", ExternalCase::Kind::Rejected, {"bool = FALSE", 12}, {}},
    {"parsing_booleans.cpp:27", ExternalCase::Kind::Rejected, {"bool = fALSE", 12}, {}},
    {"parsing_booleans.cpp:30", ExternalCase::Kind::Document, {"val =  true", 11},

        "{\"val\": {\"type\": \"bool\", \"value\": \"true\"}}"},
    {"parsing_booleans.cpp:31", ExternalCase::Kind::Document, {"val = false", 11},

        "{\"val\": {\"type\": \"bool\", \"value\": \"false\"}}"},
    {"parsing_comments.cpp:10", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t# This is a full-line comment\n"
         "\t\t\t\t\t\t\t\tkey = \"value\"  # This is a comment at the end of a line\n"
         "\t\t\t\t\t\t\t\tanother = \"# This is not a comment\"\n"
         "\t\t\t\t\t\t\t",
            154},

        "{\"key\": {\"type\": \"string\", \"value\": \"value\"}, \"another\": {\"type\": \"string\", \"value\": \"# "
        "This is not a comment\"}}"},
    {"parsing_comments.cpp:23", ExternalCase::Kind::Accepted, {"# this = \"looks like a KVP but is commented out", 47},
        {}},
    {"parsing_comments.cpp:31", ExternalCase::Kind::Rejected, {"# \000 some trailing garbage", 25}, {}},
    {"parsing_comments.cpp:32", ExternalCase::Kind::Rejected, {"# \001", 3}, {}},
    {"parsing_comments.cpp:33", ExternalCase::Kind::Rejected, {"# \002", 3}, {}},
    {"parsing_comments.cpp:34", ExternalCase::Kind::Rejected, {"# \003", 3}, {}},
    {"parsing_comments.cpp:35", ExternalCase::Kind::Rejected, {"# \004", 3}, {}},
    {"parsing_comments.cpp:36", ExternalCase::Kind::Rejected, {"# \005", 3}, {}},
    {"parsing_comments.cpp:37", ExternalCase::Kind::Rejected, {"# \006", 3}, {}},
    {"parsing_comments.cpp:38", ExternalCase::Kind::Rejected, {"# \007", 3}, {}},
    {"parsing_comments.cpp:39", ExternalCase::Kind::Rejected, {"# \010", 3}, {}},
    {"parsing_comments.cpp:49", ExternalCase::Kind::Rejected, {"# \016", 3}, {}},
    {"parsing_comments.cpp:50", ExternalCase::Kind::Rejected, {"# \017", 3}, {}},
    {"parsing_comments.cpp:51", ExternalCase::Kind::Rejected, {"# \020", 3}, {}},
    {"parsing_comments.cpp:52", ExternalCase::Kind::Rejected, {"# \021", 3}, {}},
    {"parsing_comments.cpp:53", ExternalCase::Kind::Rejected, {"# \022", 3}, {}},
    {"parsing_comments.cpp:54", ExternalCase::Kind::Rejected, {"# \023", 3}, {}},
    {"parsing_comments.cpp:55", ExternalCase::Kind::Rejected, {"# \024", 3}, {}},
    {"parsing_comments.cpp:56", ExternalCase::Kind::Rejected, {"# \025", 3}, {}},
    {"parsing_comments.cpp:57", ExternalCase::Kind::Rejected, {"# \026", 3}, {}},
    {"parsing_comments.cpp:58", ExternalCase::Kind::Rejected, {"# \027", 3}, {}},
    {"parsing_comments.cpp:59", ExternalCase::Kind::Rejected, {"# \030", 3}, {}},
    {"parsing_comments.cpp:60", ExternalCase::Kind::Rejected, {"# \031", 3}, {}},
    {"parsing_comments.cpp:61", ExternalCase::Kind::Rejected, {"# \032", 3}, {}},
    {"parsing_comments.cpp:62", ExternalCase::Kind::Rejected, {"# \033", 3}, {}},
    {"parsing_comments.cpp:63", ExternalCase::Kind::Rejected, {"# \034", 3}, {}},
    {"parsing_comments.cpp:64", ExternalCase::Kind::Rejected, {"# \035", 3}, {}},
    {"parsing_comments.cpp:65", ExternalCase::Kind::Rejected, {"# \036", 3}, {}},
    {"parsing_comments.cpp:66", ExternalCase::Kind::Rejected, {"# \037", 3}, {}},
    {"parsing_comments.cpp:68", ExternalCase::Kind::Rejected, {"# \177", 3}, {}},
    {"parsing_dates_and_times.cpp:11", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\todt1 = 1979-05-27T07:32:00Z\n"
         "\t\t\todt2 = 1979-05-27T00:32:00-07:00\n"
         "\t\t\todt3 = 1979-05-27T00:32:00.999999-07:00\n"
         "\t\t\todt4 = 1979-05-27 07:32:00Z\n"
         "\t\t\tldt1 = 1979-05-27T07:32:00\n"
         "\t\t\tldt2 = 1979-05-27T00:32:00.999999\n"
         "\t\t\tld1 = 1979-05-27\n"
         "\t\t\tlt1 = 07:32:00\n"
         "\t\t\tlt2 = 00:32:00.999999\n"
         "\t\t",
            274},

        "{\"odt1\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00Z\"}, \"odt2\": {\"type\": \"datetime\", "
        "\"value\": \"1979-05-27T00:32:00-07:00\"}, \"odt3\": {\"type\": \"datetime\", \"value\": "
        "\"1979-05-27T00:32:00.999999-07:00\"}, \"odt4\": {\"type\": \"datetime\", \"value\": "
        "\"1979-05-27T07:32:00Z\"}, \"ldt1\": {\"type\": \"datetime-local\", \"value\": \"1979-05-27T07:32:00\"}, "
        "\"ldt2\": {\"type\": \"datetime-local\", \"value\": \"1979-05-27T00:32:00.999999\"}, \"ld1\": {\"type\": "
        "\"date-local\", \"value\": \"1979-05-27\"}, \"lt1\": {\"type\": \"time-local\", \"value\": \"07:32:00\"}, "
        "\"lt2\": {\"type\": \"time-local\", \"value\": \"00:32:00.999999\"}}"},
    {"parsing_dates_and_times.cpp:47", ExternalCase::Kind::Document, {"val = 1987-03-16", 16},

        "{\"val\": {\"type\": \"date-local\", \"value\": \"1987-03-16\"}}"},
    {"parsing_dates_and_times.cpp:48", ExternalCase::Kind::Document, {"val = 10:20:30", 14},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"10:20:30\"}}"},
    {"parsing_dates_and_times.cpp:49", ExternalCase::Kind::Document, {"val = 10:20:30.04", 17},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"10:20:30.04\"}}"},
    {"parsing_dates_and_times.cpp:52", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20:30", 25},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1987-03-16T10:20:30\"}}"},
    {"parsing_dates_and_times.cpp:53", ExternalCase::Kind::Document, {"val = 1987-03-16t10:20:30", 25},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1987-03-16T10:20:30\"}}"},
    {"parsing_dates_and_times.cpp:54", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20:30", 25},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1987-03-16T10:20:30\"}}"},
    {"parsing_dates_and_times.cpp:58", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20:30-09:30", 31},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30-09:30\"}}"},
    {"parsing_dates_and_times.cpp:59", ExternalCase::Kind::Document, {"val = 1987-03-16t10:20:30-09:30", 31},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30-09:30\"}}"},
    {"parsing_dates_and_times.cpp:60", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20:30-09:30", 31},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30-09:30\"}}"},
    {"parsing_dates_and_times.cpp:64", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20:30+09:30", 31},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30+09:30\"}}"},
    {"parsing_dates_and_times.cpp:65", ExternalCase::Kind::Document, {"val = 1987-03-16t10:20:30+09:30", 31},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30+09:30\"}}"},
    {"parsing_dates_and_times.cpp:66", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20:30+09:30", 31},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30+09:30\"}}"},
    {"parsing_dates_and_times.cpp:70", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20:30.04", 28},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1987-03-16T10:20:30.04\"}}"},
    {"parsing_dates_and_times.cpp:71", ExternalCase::Kind::Document, {"val = 1987-03-16t10:20:30.04", 28},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1987-03-16T10:20:30.04\"}}"},
    {"parsing_dates_and_times.cpp:72", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20:30.04", 28},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1987-03-16T10:20:30.04\"}}"},
    {"parsing_dates_and_times.cpp:76", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20:30.04-09:30", 34},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04-09:30\"}}"},
    {"parsing_dates_and_times.cpp:77", ExternalCase::Kind::Document, {"val = 1987-03-16t10:20:30.04-09:30", 34},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04-09:30\"}}"},
    {"parsing_dates_and_times.cpp:78", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20:30.04-09:30", 34},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04-09:30\"}}"},
    {"parsing_dates_and_times.cpp:82", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20:30.04+09:30", 34},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04+09:30\"}}"},
    {"parsing_dates_and_times.cpp:83", ExternalCase::Kind::Document, {"val = 1987-03-16t10:20:30.04+09:30", 34},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04+09:30\"}}"},
    {"parsing_dates_and_times.cpp:84", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20:30.04+09:30", 34},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04+09:30\"}}"},
    {"parsing_dates_and_times.cpp:88", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20:30Z", 26},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30Z\"}}"},
    {"parsing_dates_and_times.cpp:89", ExternalCase::Kind::Document, {"val = 1987-03-16t10:20:30Z", 26},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30Z\"}}"},
    {"parsing_dates_and_times.cpp:90", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20:30Z", 26},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30Z\"}}"},
    {"parsing_dates_and_times.cpp:91", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20:30z", 26},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30Z\"}}"},
    {"parsing_dates_and_times.cpp:92", ExternalCase::Kind::Document, {"val = 1987-03-16t10:20:30z", 26},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30Z\"}}"},
    {"parsing_dates_and_times.cpp:93", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20:30z", 26},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30Z\"}}"},
    {"parsing_dates_and_times.cpp:97", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20:30.04Z", 29},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04Z\"}}"},
    {"parsing_dates_and_times.cpp:98", ExternalCase::Kind::Document, {"val = 1987-03-16t10:20:30.04Z", 29},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04Z\"}}"},
    {"parsing_dates_and_times.cpp:99", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20:30.04Z", 29},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04Z\"}}"},
    {"parsing_dates_and_times.cpp:100", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20:30.04z", 29},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04Z\"}}"},
    {"parsing_dates_and_times.cpp:101", ExternalCase::Kind::Document, {"val = 1987-03-16t10:20:30.04z", 29},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04Z\"}}"},
    {"parsing_dates_and_times.cpp:102", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20:30.04z", 29},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:30.04Z\"}}"},
    {"parsing_dates_and_times.cpp:108", ExternalCase::Kind::Document, {"val = 10:20", 11},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"10:20:00\"}}"},
    {"parsing_dates_and_times.cpp:111", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20", 22},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1987-03-16T10:20:00\"}}"},
    {"parsing_dates_and_times.cpp:112", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20", 22},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1987-03-16T10:20:00\"}}"},
    {"parsing_dates_and_times.cpp:116", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20-09:30", 28},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:00-09:30\"}}"},
    {"parsing_dates_and_times.cpp:117", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20-09:30", 28},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:00-09:30\"}}"},
    {"parsing_dates_and_times.cpp:121", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20+09:30", 28},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:00+09:30\"}}"},
    {"parsing_dates_and_times.cpp:122", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20+09:30", 28},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:00+09:30\"}}"},
    {"parsing_dates_and_times.cpp:126", ExternalCase::Kind::Document, {"val = 1987-03-16T10:20Z", 23},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:00Z\"}}"},
    {"parsing_dates_and_times.cpp:127", ExternalCase::Kind::Document, {"val = 1987-03-16 10:20Z", 23},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1987-03-16T10:20:00Z\"}}"},
    {"parsing_dates_and_times.cpp:132", ExternalCase::Kind::Rejected, {"10:20", 5}, {}},
    {"parsing_dates_and_times.cpp:133", ExternalCase::Kind::Rejected, {"1987-03-16T10:20", 16}, {}},
    {"parsing_dates_and_times.cpp:134", ExternalCase::Kind::Rejected, {"1987-03-16 10:20", 16}, {}},
    {"parsing_dates_and_times.cpp:135", ExternalCase::Kind::Rejected, {"1987-03-16T10:20-09:30", 22}, {}},
    {"parsing_dates_and_times.cpp:136", ExternalCase::Kind::Rejected, {"1987-03-16 10:20-09:30", 22}, {}},
    {"parsing_dates_and_times.cpp:137", ExternalCase::Kind::Rejected, {"1987-03-16T10:20+09:30", 22}, {}},
    {"parsing_dates_and_times.cpp:138", ExternalCase::Kind::Rejected, {"1987-03-16 10:20+09:30", 22}, {}},
    {"parsing_dates_and_times.cpp:139", ExternalCase::Kind::Rejected, {"1987-03-16T10:20Z", 17}, {}},
    {"parsing_dates_and_times.cpp:140", ExternalCase::Kind::Rejected, {"1987-03-16 10:20Z", 17}, {}},
    {"parsing_dates_and_times.cpp:145", ExternalCase::Kind::Rejected, {"val = 1987-03-1", 15}, {}},
    {"parsing_dates_and_times.cpp:146", ExternalCase::Kind::Rejected, {"val = 1987-03-", 14}, {}},
    {"parsing_dates_and_times.cpp:147", ExternalCase::Kind::Rejected, {"val = 1987-03", 13}, {}},
    {"parsing_dates_and_times.cpp:148", ExternalCase::Kind::Rejected, {"val = 1987-0", 12}, {}},
    {"parsing_dates_and_times.cpp:149", ExternalCase::Kind::Rejected, {"val = 1987-", 11}, {}},
    {"parsing_dates_and_times.cpp:150", ExternalCase::Kind::Rejected, {"val = 10:20:30.", 15}, {}},
    {"parsing_dates_and_times.cpp:151", ExternalCase::Kind::Rejected, {"val = 10:20:3", 13}, {}},
    {"parsing_dates_and_times.cpp:152", ExternalCase::Kind::Rejected, {"val = 10:20:", 12}, {}},
    {"parsing_dates_and_times.cpp:156", ExternalCase::Kind::Rejected, {"val = 10:2", 10}, {}},
    {"parsing_dates_and_times.cpp:157", ExternalCase::Kind::Rejected, {"val = 10:", 9}, {}},
    {"parsing_dates_and_times.cpp:159", ExternalCase::Kind::Rejected, {"val = 1987-03-16 10:20:30.04-09:3", 33}, {}},
    {"parsing_dates_and_times.cpp:160", ExternalCase::Kind::Rejected, {"val = 1987-03-16 10:20:30.04-09:", 32}, {}},
    {"parsing_dates_and_times.cpp:161", ExternalCase::Kind::Rejected, {"val = 1987-03-16 10:20:30.04-09", 31}, {}},
    {"parsing_dates_and_times.cpp:162", ExternalCase::Kind::Rejected, {"val = 1987-03-16 10:20:30.04-0", 30}, {}},
    {"parsing_dates_and_times.cpp:163", ExternalCase::Kind::Rejected, {"val = 1987-03-16 10:20:30.04-", 29}, {}},
    {"parsing_dates_and_times.cpp:164", ExternalCase::Kind::Rejected, {"val = 1987-03-16 10:20:30.", 26}, {}},
    {"parsing_dates_and_times.cpp:165", ExternalCase::Kind::Rejected, {"val = 1987-03-16 10:20:3", 24}, {}},
    {"parsing_dates_and_times.cpp:166", ExternalCase::Kind::Rejected, {"val = 1987-03-16 10:20:", 23}, {}},
    {"parsing_dates_and_times.cpp:170", ExternalCase::Kind::Rejected, {"val = 1987-03-16 10:2", 21}, {}},
    {"parsing_dates_and_times.cpp:171", ExternalCase::Kind::Rejected, {"val = 1987-03-16 10:", 20}, {}},
    {"parsing_dates_and_times.cpp:172", ExternalCase::Kind::Rejected, {"val = 1987-03-16 10", 19}, {}},
    {"parsing_dates_and_times.cpp:173", ExternalCase::Kind::Rejected, {"val = 1987-03-16 1", 18}, {}},
    {"parsing_floats.cpp:10", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t# fractional\n"
         "\t\t\t\t\t\t\t\tflt1 = +1.0\n"
         "\t\t\t\t\t\t\t\tflt2 = 3.1415\n"
         "\t\t\t\t\t\t\t\tflt3 = -0.01\n"
         "\n"
         "\t\t\t\t\t\t\t\t# exponent\n"
         "\t\t\t\t\t\t\t\tflt4 = 5e+22\n"
         "\t\t\t\t\t\t\t\tflt5 = 1e06\n"
         "\t\t\t\t\t\t\t\tflt6 = -2E-2\n"
         "\n"
         "\t\t\t\t\t\t\t\t# both\n"
         "\t\t\t\t\t\t\t\tflt7 = 6.626e-34\n"
         "\n"
         "\t\t\t\t\t\t\t\tflt8 = 224_617.445_991_228\n"
         "\t\t\t\t\t\t\t",
            251},

        "{\"flt1\": {\"type\": \"float\", \"value\": \"1.0\"}, \"flt2\": {\"type\": \"float\", \"value\": \"3.1415\"}, "
        "\"flt3\": {\"type\": \"float\", \"value\": \"-0.01\"}, \"flt4\": {\"type\": \"float\", \"value\": \"5e+22\"}, "
        "\"flt5\": {\"type\": \"float\", \"value\": \"1000000.0\"}, \"flt6\": {\"type\": \"float\", \"value\": "
        "\"-0.02\"}, \"flt7\": {\"type\": \"float\", \"value\": \"6.626e-34\"}, \"flt8\": {\"type\": \"float\", "
        "\"value\": \"224617.445991228\"}}"},
    {"parsing_floats.cpp:40", ExternalCase::Kind::Rejected, {"flt8 = 224_617.445_991_228_", 27}, {}},
    {"parsing_floats.cpp:41", ExternalCase::Kind::Rejected, {"flt8 = _224_617.445_991_228", 27}, {}},
    {"parsing_floats.cpp:42", ExternalCase::Kind::Rejected, {"flt8 = 224__617.445_991_228", 27}, {}},
    {"parsing_floats.cpp:45", ExternalCase::Kind::Paths, {"zeroes = [-0.0, +0.0]", 21},

        "{\"zeroes/0\": {\"type\": \"float\", \"value\": \"-0.0\"}, \"zeroes/1\": {\"type\": \"float\", \"value\": "
        "\"0.0\"}}"},
    {"parsing_floats.cpp:55", ExternalCase::Kind::Rejected, {"flt = .1", 8}, {}},
    {"parsing_floats.cpp:56", ExternalCase::Kind::Rejected, {"flt = +.1", 9}, {}},
    {"parsing_floats.cpp:57", ExternalCase::Kind::Rejected, {"flt = -.1", 9}, {}},
    {"parsing_floats.cpp:58", ExternalCase::Kind::Rejected, {"flt = .1e1", 10}, {}},
    {"parsing_floats.cpp:59", ExternalCase::Kind::Rejected, {"flt = .1e+1", 11}, {}},
    {"parsing_floats.cpp:60", ExternalCase::Kind::Rejected, {"flt = .1e-1", 11}, {}},
    {"parsing_floats.cpp:61", ExternalCase::Kind::Rejected, {"flt = +.1e1", 11}, {}},
    {"parsing_floats.cpp:62", ExternalCase::Kind::Rejected, {"flt = +.1e+1", 12}, {}},
    {"parsing_floats.cpp:63", ExternalCase::Kind::Rejected, {"flt = +.1e-1", 12}, {}},
    {"parsing_floats.cpp:64", ExternalCase::Kind::Rejected, {"flt = -.1e1", 11}, {}},
    {"parsing_floats.cpp:65", ExternalCase::Kind::Rejected, {"flt = -.1e+1", 12}, {}},
    {"parsing_floats.cpp:66", ExternalCase::Kind::Rejected, {"flt = -.1e-1", 12}, {}},
    {"parsing_floats.cpp:69", ExternalCase::Kind::Rejected, {"flt = 1.", 8}, {}},
    {"parsing_floats.cpp:70", ExternalCase::Kind::Rejected, {"flt = +1.", 9}, {}},
    {"parsing_floats.cpp:71", ExternalCase::Kind::Rejected, {"flt = -1.", 9}, {}},
    {"parsing_floats.cpp:72", ExternalCase::Kind::Rejected, {"flt = 1.e1", 10}, {}},
    {"parsing_floats.cpp:73", ExternalCase::Kind::Rejected, {"flt = 1.e+1", 11}, {}},
    {"parsing_floats.cpp:74", ExternalCase::Kind::Rejected, {"flt = 1.e-1", 11}, {}},
    {"parsing_floats.cpp:75", ExternalCase::Kind::Rejected, {"flt = +1.e1", 11}, {}},
    {"parsing_floats.cpp:76", ExternalCase::Kind::Rejected, {"flt = +1.e+1", 12}, {}},
    {"parsing_floats.cpp:77", ExternalCase::Kind::Rejected, {"flt = +1.e-1", 12}, {}},
    {"parsing_floats.cpp:78", ExternalCase::Kind::Rejected, {"flt = -1.e1", 11}, {}},
    {"parsing_floats.cpp:79", ExternalCase::Kind::Rejected, {"flt = -1.e+1", 12}, {}},
    {"parsing_floats.cpp:80", ExternalCase::Kind::Rejected, {"flt = -1.e-1", 12}, {}},
    {"parsing_floats.cpp:83", ExternalCase::Kind::Document, {"val = 1e1", 9},

        "{\"val\": {\"type\": \"float\", \"value\": \"10.0\"}}"},
    {"parsing_floats.cpp:84", ExternalCase::Kind::Document, {"val = 1e+1", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"10.0\"}}"},
    {"parsing_floats.cpp:85", ExternalCase::Kind::Document, {"val = 1e-1", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.1\"}}"},
    {"parsing_floats.cpp:86", ExternalCase::Kind::Document, {"val = 1.0", 9},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.0\"}}"},
    {"parsing_floats.cpp:87", ExternalCase::Kind::Document, {"val = 1.0e1", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"10.0\"}}"},
    {"parsing_floats.cpp:88", ExternalCase::Kind::Document, {"val = 1.0e+1", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"10.0\"}}"},
    {"parsing_floats.cpp:89", ExternalCase::Kind::Document, {"val = 1.0e-1", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.1\"}}"},
    {"parsing_floats.cpp:90", ExternalCase::Kind::Document, {"val = +1e1", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"10.0\"}}"},
    {"parsing_floats.cpp:91", ExternalCase::Kind::Document, {"val = +1.0", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.0\"}}"},
    {"parsing_floats.cpp:92", ExternalCase::Kind::Document, {"val = +1.0e1", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"10.0\"}}"},
    {"parsing_floats.cpp:93", ExternalCase::Kind::Document, {"val = +1.0e+1", 13},

        "{\"val\": {\"type\": \"float\", \"value\": \"10.0\"}}"},
    {"parsing_floats.cpp:94", ExternalCase::Kind::Document, {"val = +1.0e-1", 13},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.1\"}}"},
    {"parsing_floats.cpp:95", ExternalCase::Kind::Document, {"val = -1.0e+1", 13},

        "{\"val\": {\"type\": \"float\", \"value\": \"-10.0\"}}"},
    {"parsing_floats.cpp:96", ExternalCase::Kind::Document, {"val = -1e1", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"-10.0\"}}"},
    {"parsing_floats.cpp:97", ExternalCase::Kind::Document, {"val = -1.0", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"-1.0\"}}"},
    {"parsing_floats.cpp:98", ExternalCase::Kind::Document, {"val = -1.0e1", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"-10.0\"}}"},
    {"parsing_floats.cpp:99", ExternalCase::Kind::Document, {"val = -1.0e-1", 13},

        "{\"val\": {\"type\": \"float\", \"value\": \"-0.1\"}}"},
    {"parsing_floats.cpp:100", ExternalCase::Kind::Document, {"val = 0.1", 9},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.1\"}}"},
    {"parsing_floats.cpp:101", ExternalCase::Kind::Document, {"val = 0.001", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.001\"}}"},
    {"parsing_floats.cpp:102", ExternalCase::Kind::Document, {"val = 0.100", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.1\"}}"},
    {"parsing_floats.cpp:103", ExternalCase::Kind::Document, {"val = +3.14", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"3.14\"}}"},
    {"parsing_floats.cpp:104", ExternalCase::Kind::Document, {"val = -3.14", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"-3.14\"}}"},
    {"parsing_floats.cpp:105", ExternalCase::Kind::Document, {"val = 3.1415_9265_3589", 22},

        "{\"val\": {\"type\": \"float\", \"value\": \"3.141592653589\"}}"},
    {"parsing_floats.cpp:106", ExternalCase::Kind::Document, {"val = +3.1415_9265_3589", 23},

        "{\"val\": {\"type\": \"float\", \"value\": \"3.141592653589\"}}"},
    {"parsing_floats.cpp:107", ExternalCase::Kind::Document, {"val = -3.1415_9265_3589", 23},

        "{\"val\": {\"type\": \"float\", \"value\": \"-3.141592653589\"}}"},
    {"parsing_floats.cpp:108", ExternalCase::Kind::Document, {"val = 123_456.789", 17},

        "{\"val\": {\"type\": \"float\", \"value\": \"123456.789\"}}"},
    {"parsing_floats.cpp:109", ExternalCase::Kind::Document, {"val = +123_456.789", 18},

        "{\"val\": {\"type\": \"float\", \"value\": \"123456.789\"}}"},
    {"parsing_floats.cpp:110", ExternalCase::Kind::Document, {"val = -123_456.789", 18},

        "{\"val\": {\"type\": \"float\", \"value\": \"-123456.789\"}}"},
    {"parsing_floats.cpp:111", ExternalCase::Kind::Document, {"val = +0.0", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.0\"}}"},
    {"parsing_floats.cpp:112", ExternalCase::Kind::Document, {"val = -0.0", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"-0.0\"}}"},
    {"parsing_floats.cpp:113", ExternalCase::Kind::Document, {"val = 1e10", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"parsing_floats.cpp:114", ExternalCase::Kind::Document, {"val = 1e+10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"parsing_floats.cpp:115", ExternalCase::Kind::Document, {"val = 1e-10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"1e-10\"}}"},
    {"parsing_floats.cpp:116", ExternalCase::Kind::Document, {"val = +1e10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"parsing_floats.cpp:117", ExternalCase::Kind::Document, {"val = +1e+10", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"parsing_floats.cpp:118", ExternalCase::Kind::Document, {"val = +1e-10", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"1e-10\"}}"},
    {"parsing_floats.cpp:119", ExternalCase::Kind::Document, {"val = -1e10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"-10000000000.0\"}}"},
    {"parsing_floats.cpp:120", ExternalCase::Kind::Document, {"val = -1e+10", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"-10000000000.0\"}}"},
    {"parsing_floats.cpp:121", ExternalCase::Kind::Document, {"val = -1e-10", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"-1e-10\"}}"},
    {"parsing_floats.cpp:122", ExternalCase::Kind::Document, {"val = 123e-10", 13},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.23e-08\"}}"},
    {"parsing_floats.cpp:123", ExternalCase::Kind::Document, {"val = 1E10", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"parsing_floats.cpp:124", ExternalCase::Kind::Document, {"val = 1E+10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"parsing_floats.cpp:125", ExternalCase::Kind::Document, {"val = 1E-10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"1e-10\"}}"},
    {"parsing_floats.cpp:126", ExternalCase::Kind::Document, {"val = 123E-10", 13},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.23e-08\"}}"},
    {"parsing_floats.cpp:127", ExternalCase::Kind::Document, {"val = 1_2_3E-10", 15},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.23e-08\"}}"},
    {"parsing_floats.cpp:128", ExternalCase::Kind::Document, {"val = 1_2_3E-1_0", 16},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.23e-08\"}}"},
    {"parsing_floats.cpp:129", ExternalCase::Kind::Document, {"val = +0e0", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.0\"}}"},
    {"parsing_floats.cpp:130", ExternalCase::Kind::Document, {"val = -0e0", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"-0.0\"}}"},
    {"parsing_floats.cpp:131", ExternalCase::Kind::Document, {"val = 1_2_3E-01", 15},

        "{\"val\": {\"type\": \"float\", \"value\": \"12.3\"}}"},
    {"parsing_floats.cpp:132", ExternalCase::Kind::Document, {"val = 1_2_3E-0_1", 16},

        "{\"val\": {\"type\": \"float\", \"value\": \"12.3\"}}"},
    {"parsing_floats.cpp:133", ExternalCase::Kind::Document, {"val = 6.02e23", 13},

        "{\"val\": {\"type\": \"float\", \"value\": \"6.02e+23\"}}"},
    {"parsing_floats.cpp:134", ExternalCase::Kind::Document, {"val = 6.02e+23", 14},

        "{\"val\": {\"type\": \"float\", \"value\": \"6.02e+23\"}}"},
    {"parsing_floats.cpp:135", ExternalCase::Kind::Document, {"val = 1.112_650_06e-17", 22},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.11265006e-17\"}}"},
    {"parsing_floats.cpp:136", ExternalCase::Kind::Document, {"val = 0.010284358729827818", 26},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.010284358729827818\"}}"},
    {"parsing_floats.cpp:138", ExternalCase::Kind::Document, {"val = 0.0102", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.0102\"}}"},
    {"parsing_floats.cpp:139", ExternalCase::Kind::Document, {"val = 10.0102", 13},

        "{\"val\": {\"type\": \"float\", \"value\": \"10.0102\"}}"},
    {"parsing_floats.cpp:140", ExternalCase::Kind::Document, {"val = 10.010284358729828", 24},

        "{\"val\": {\"type\": \"float\", \"value\": \"10.010284358729828\"}}"},
    {"parsing_floats.cpp:141", ExternalCase::Kind::Document, {"val = 10.0", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"10.0\"}}"},
    {"parsing_floats.cpp:165", ExternalCase::Kind::Rejected, {" val =     0x10p1", 17}, {}},
    {"parsing_floats.cpp:166", ExternalCase::Kind::Rejected, {" val =    0x10p-1", 17}, {}},
    {"parsing_floats.cpp:167", ExternalCase::Kind::Rejected, {" val =    0x10p+1", 17}, {}},
    {"parsing_floats.cpp:168", ExternalCase::Kind::Rejected, {" val =    -0x10p1", 17}, {}},
    {"parsing_floats.cpp:169", ExternalCase::Kind::Rejected, {" val =   -0x10p-1", 17}, {}},
    {"parsing_floats.cpp:170", ExternalCase::Kind::Rejected, {" val =    +0x10p1", 17}, {}},
    {"parsing_floats.cpp:171", ExternalCase::Kind::Rejected, {" val =   +0x10p+1", 17}, {}},
    {"parsing_floats.cpp:172", ExternalCase::Kind::Rejected, {" val =   -0x10p+1", 17}, {}},
    {"parsing_floats.cpp:173", ExternalCase::Kind::Rejected, {" val =   +0x10p-1", 17}, {}},
    {"parsing_floats.cpp:174", ExternalCase::Kind::Rejected, {" val =   0x10.1p1", 17}, {}},
    {"parsing_floats.cpp:175", ExternalCase::Kind::Rejected, {" val =  0x10.1p-1", 17}, {}},
    {"parsing_floats.cpp:176", ExternalCase::Kind::Rejected, {" val =  0x10.1p+1", 17}, {}},
    {"parsing_floats.cpp:177", ExternalCase::Kind::Rejected, {" val =  -0x10.1p1", 17}, {}},
    {"parsing_floats.cpp:178", ExternalCase::Kind::Rejected, {" val = -0x10.1p-1", 17}, {}},
    {"parsing_floats.cpp:179", ExternalCase::Kind::Rejected, {" val =  +0x10.1p1", 17}, {}},
    {"parsing_floats.cpp:180", ExternalCase::Kind::Rejected, {" val = +0x10.1p+1", 17}, {}},
    {"parsing_floats.cpp:181", ExternalCase::Kind::Rejected, {" val = -0x10.1p+1", 17}, {}},
    {"parsing_floats.cpp:182", ExternalCase::Kind::Rejected, {" val = +0x10.1p-1", 17}, {}},
    {"parsing_floats.cpp:188", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\t\t\t\t\t\t# infinity\n"
         "\t\t\t\t\t\t\t\tsf1 = inf  # positive infinity\n"
         "\t\t\t\t\t\t\t\tsf2 = +inf # positive infinity\n"
         "\t\t\t\t\t\t\t\tsf3 = -inf # negative infinity\n"
         "\n"
         "\t\t\t\t\t\t\t\t# not a number\n"
         "\t\t\t\t\t\t\t\tsf4 = nan  # actual sNaN/qNaN encoding is implementation specific\n"
         "\t\t\t\t\t\t\t\tsf5 = +nan # same as `nan`\n"
         "\t\t\t\t\t\t\t\tsf6 = -nan # valid, actual encoding is implementation specific\n"
         "\t\t\t\t\t\t\t",
            348},
        {}},
    {"parsing_floats.cpp:210", ExternalCase::Kind::Rejected, {" val =     NaN ", 15}, {}},
    {"parsing_floats.cpp:211", ExternalCase::Kind::Rejected, {" val =     Nan ", 15}, {}},
    {"parsing_floats.cpp:212", ExternalCase::Kind::Rejected, {" val =     NAN ", 15}, {}},
    {"parsing_floats.cpp:213", ExternalCase::Kind::Rejected, {" val =    +NaN ", 15}, {}},
    {"parsing_floats.cpp:214", ExternalCase::Kind::Rejected, {" val =    +Nan ", 15}, {}},
    {"parsing_floats.cpp:215", ExternalCase::Kind::Rejected, {" val =    +NAN ", 15}, {}},
    {"parsing_floats.cpp:216", ExternalCase::Kind::Rejected, {" val =    -NaN ", 15}, {}},
    {"parsing_floats.cpp:217", ExternalCase::Kind::Rejected, {" val =    -Nan ", 15}, {}},
    {"parsing_floats.cpp:218", ExternalCase::Kind::Rejected, {" val =    -NAN ", 15}, {}},
    {"parsing_floats.cpp:219", ExternalCase::Kind::Rejected, {" val =   1.nan ", 15}, {}},
    {"parsing_floats.cpp:220", ExternalCase::Kind::Rejected, {" val =   1,nan ", 15}, {}},
    {"parsing_floats.cpp:221", ExternalCase::Kind::Rejected, {" val =    .nan ", 15}, {}},
    {"parsing_floats.cpp:222", ExternalCase::Kind::Rejected, {" val =    ,nan ", 15}, {}},
    {"parsing_floats.cpp:223", ExternalCase::Kind::Rejected, {" val =   nan.1 ", 15}, {}},
    {"parsing_floats.cpp:224", ExternalCase::Kind::Rejected, {" val =   nan,1 ", 15}, {}},
    {"parsing_floats.cpp:225", ExternalCase::Kind::Rejected, {" val =    nan. ", 15}, {}},
    {"parsing_floats.cpp:226", ExternalCase::Kind::Rejected, {" val =    nan, ", 15}, {}},
    {"parsing_floats.cpp:228", ExternalCase::Kind::Rejected, {" val =     Inf ", 15}, {}},
    {"parsing_floats.cpp:229", ExternalCase::Kind::Rejected, {" val =     INF ", 15}, {}},
    {"parsing_floats.cpp:230", ExternalCase::Kind::Rejected, {" val =    +Inf ", 15}, {}},
    {"parsing_floats.cpp:231", ExternalCase::Kind::Rejected, {" val =    +INF ", 15}, {}},
    {"parsing_floats.cpp:232", ExternalCase::Kind::Rejected, {" val =    -Inf ", 15}, {}},
    {"parsing_floats.cpp:233", ExternalCase::Kind::Rejected, {" val =    -INF ", 15}, {}},
    {"parsing_floats.cpp:234", ExternalCase::Kind::Rejected, {" val =   1.inf ", 15}, {}},
    {"parsing_floats.cpp:235", ExternalCase::Kind::Rejected, {" val =   1,inf ", 15}, {}},
    {"parsing_floats.cpp:236", ExternalCase::Kind::Rejected, {" val =    .inf ", 15}, {}},
    {"parsing_floats.cpp:237", ExternalCase::Kind::Rejected, {" val =    ,inf ", 15}, {}},
    {"parsing_floats.cpp:238", ExternalCase::Kind::Rejected, {" val =   inf.1 ", 15}, {}},
    {"parsing_floats.cpp:239", ExternalCase::Kind::Rejected, {" val =   inf,1 ", 15}, {}},
    {"parsing_floats.cpp:240", ExternalCase::Kind::Rejected, {" val =    inf. ", 15}, {}},
    {"parsing_floats.cpp:241", ExternalCase::Kind::Rejected, {" val =    inf, ", 15}, {}},
    {"parsing_integers.cpp:10", ExternalCase::Kind::Paths,
        {"\357\273\277\n"
         "\t\t\t\t\t\t\t\tint1 = +99\n"
         "\t\t\t\t\t\t\t\tint2 = 42\n"
         "\t\t\t\t\t\t\t\tint3 = 0\n"
         "\t\t\t\t\t\t\t\tint4 = -17\n"
         "\t\t\t\t\t\t\t\tint5 = 1_000\n"
         "\t\t\t\t\t\t\t\tint6 = 5_349_221\n"
         "\t\t\t\t\t\t\t\tint7 = 1_2_3_4_5     # VALID but discouraged\n"
         "\t\t\t\t\t\t\t",
            183},

        "{\"int1\": {\"type\": \"integer\", \"value\": \"99\"}, \"int2\": {\"type\": \"integer\", \"value\": \"42\"}, "
        "\"int3\": {\"type\": \"integer\", \"value\": \"0\"}, \"int4\": {\"type\": \"integer\", \"value\": \"-17\"}, "
        "\"int5\": {\"type\": \"integer\", \"value\": \"1000\"}, \"int6\": {\"type\": \"integer\", \"value\": "
        "\"5349221\"}, \"int7\": {\"type\": \"integer\", \"value\": \"12345\"}}"},
    {"parsing_integers.cpp:32", ExternalCase::Kind::Rejected, {"int5 = 1__000", 13}, {}},
    {"parsing_integers.cpp:33", ExternalCase::Kind::Rejected, {"int5 = _1_000", 13}, {}},
    {"parsing_integers.cpp:34", ExternalCase::Kind::Rejected, {"int5 = 1_000_", 13}, {}},
    {"parsing_integers.cpp:37", ExternalCase::Kind::Rejected, {"int1 = +099", 11}, {}},
    {"parsing_integers.cpp:38", ExternalCase::Kind::Rejected, {"int2 = 042", 10}, {}},
    {"parsing_integers.cpp:39", ExternalCase::Kind::Rejected, {"int3 = 00", 9}, {}},
    {"parsing_integers.cpp:40", ExternalCase::Kind::Rejected, {"int4 = -017", 11}, {}},
    {"parsing_integers.cpp:41", ExternalCase::Kind::Rejected, {"int5 = 01_000", 13}, {}},
    {"parsing_integers.cpp:42", ExternalCase::Kind::Rejected, {"int6 = 05_349_221", 17}, {}},
    {"parsing_integers.cpp:43", ExternalCase::Kind::Rejected, {"int7 = 01_2_3_4_5", 17}, {}},
    {"parsing_integers.cpp:46", ExternalCase::Kind::Paths, {"zeroes = [-0, +0]", 17},

        "{\"zeroes/0\": {\"type\": \"integer\", \"value\": \"0\"}, \"zeroes/1\": {\"type\": \"integer\", \"value\": "
        "\"0\"}}"},
    {"parsing_integers.cpp:55", ExternalCase::Kind::Document, {"val = 9223372036854775807", 25},

        "{\"val\": {\"type\": \"integer\", \"value\": \"9223372036854775807\"}}"},
    {"parsing_integers.cpp:56", ExternalCase::Kind::Document, {"val = -9223372036854775808", 26},

        "{\"val\": {\"type\": \"integer\", \"value\": \"-9223372036854775808\"}}"},
    {"parsing_integers.cpp:57", ExternalCase::Kind::Rejected, {"val =  9223372036854775808", 26}, {}},
    {"parsing_integers.cpp:58", ExternalCase::Kind::Rejected, {"val = -9223372036854775809", 26}, {}},
    {"parsing_integers.cpp:61", ExternalCase::Kind::Rejected, {"val = +-1", 9}, {}},
    {"parsing_integers.cpp:62", ExternalCase::Kind::Rejected, {"val = -+1", 9}, {}},
    {"parsing_integers.cpp:63", ExternalCase::Kind::Rejected, {"val = ++1", 9}, {}},
    {"parsing_integers.cpp:64", ExternalCase::Kind::Rejected, {"val = --1", 9}, {}},
    {"parsing_integers.cpp:65", ExternalCase::Kind::Rejected, {"val = 1-", 8}, {}},
    {"parsing_integers.cpp:66", ExternalCase::Kind::Rejected, {"val = 1+", 8}, {}},
    {"parsing_integers.cpp:67", ExternalCase::Kind::Rejected, {"val = -1+", 9}, {}},
    {"parsing_integers.cpp:68", ExternalCase::Kind::Rejected, {"val = +1-", 9}, {}},
    {"parsing_integers.cpp:71", ExternalCase::Kind::Document, {"val = 0", 7},

        "{\"val\": {\"type\": \"integer\", \"value\": \"0\"}}"},
    {"parsing_integers.cpp:72", ExternalCase::Kind::Document, {"val = 1", 7},

        "{\"val\": {\"type\": \"integer\", \"value\": \"1\"}}"},
    {"parsing_integers.cpp:73", ExternalCase::Kind::Document, {"val = +1", 8},

        "{\"val\": {\"type\": \"integer\", \"value\": \"1\"}}"},
    {"parsing_integers.cpp:74", ExternalCase::Kind::Document, {"val = -1", 8},

        "{\"val\": {\"type\": \"integer\", \"value\": \"-1\"}}"},
    {"parsing_integers.cpp:75", ExternalCase::Kind::Document, {"val = 1234", 10},

        "{\"val\": {\"type\": \"integer\", \"value\": \"1234\"}}"},
    {"parsing_integers.cpp:76", ExternalCase::Kind::Document, {"val = +1234", 11},

        "{\"val\": {\"type\": \"integer\", \"value\": \"1234\"}}"},
    {"parsing_integers.cpp:77", ExternalCase::Kind::Document, {"val = -1234", 11},

        "{\"val\": {\"type\": \"integer\", \"value\": \"-1234\"}}"},
    {"parsing_integers.cpp:78", ExternalCase::Kind::Document, {"val = 1_2_3_4", 13},

        "{\"val\": {\"type\": \"integer\", \"value\": \"1234\"}}"},
    {"parsing_integers.cpp:79", ExternalCase::Kind::Document, {"val = +1_2_3_4", 14},

        "{\"val\": {\"type\": \"integer\", \"value\": \"1234\"}}"},
    {"parsing_integers.cpp:80", ExternalCase::Kind::Document, {"val = -1_2_3_4", 14},

        "{\"val\": {\"type\": \"integer\", \"value\": \"-1234\"}}"},
    {"parsing_integers.cpp:81", ExternalCase::Kind::Document, {"val = 123_456_789", 17},

        "{\"val\": {\"type\": \"integer\", \"value\": \"123456789\"}}"},
    {"parsing_integers.cpp:86", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t# hexadecimal with prefix `0x`\n"
         "\t\t\t\t\t\t\t\thex1 = 0xDEADBEEF\n"
         "\t\t\t\t\t\t\t\thex2 = 0xdeadbeef\n"
         "\t\t\t\t\t\t\t\thex3 = 0xdead_beef\n"
         "\n"
         "\t\t\t\t\t\t\t\t# octal with prefix `0o`\n"
         "\t\t\t\t\t\t\t\toct1 = 0o01234567\n"
         "\t\t\t\t\t\t\t\toct2 = 0o755 # useful for Unix file permissions\n"
         "\n"
         "\t\t\t\t\t\t\t\t# binary with prefix `0b`\n"
         "\t\t\t\t\t\t\t\tbin1 = 0b11010110\n"
         "\t\t\t\t\t\t\t",
            303},

        "{\"hex1\": {\"type\": \"integer\", \"value\": \"3735928559\"}, \"hex2\": {\"type\": \"integer\", \"value\": "
        "\"3735928559\"}, \"hex3\": {\"type\": \"integer\", \"value\": \"3735928559\"}, \"oct1\": {\"type\": "
        "\"integer\", \"value\": \"342391\"}, \"oct2\": {\"type\": \"integer\", \"value\": \"493\"}, \"bin1\": "
        "{\"type\": \"integer\", \"value\": \"214\"}}"},
    {"parsing_integers.cpp:111", ExternalCase::Kind::Rejected, {"hex1 = +0xDEADBEEF", 18}, {}},
    {"parsing_integers.cpp:112", ExternalCase::Kind::Rejected, {"hex2 = +0xdeadbeef", 18}, {}},
    {"parsing_integers.cpp:113", ExternalCase::Kind::Rejected, {"hex3 = +0xdead_beef", 19}, {}},
    {"parsing_integers.cpp:114", ExternalCase::Kind::Rejected, {"oct1 = +0o01234567", 18}, {}},
    {"parsing_integers.cpp:115", ExternalCase::Kind::Rejected, {"oct2 = +0o7550", 14}, {}},
    {"parsing_integers.cpp:116", ExternalCase::Kind::Rejected, {"int6 = +05_349_221", 18}, {}},
    {"parsing_integers.cpp:117", ExternalCase::Kind::Rejected, {"bin1 = +0b11010110", 18}, {}},
    {"parsing_integers.cpp:120", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\thex1 = 0x000DEADBEEF\n"
         "\t\t\t\t\t\t\t\thex2 = 0x00000deadbeef\n"
         "\t\t\t\t\t\t\t\thex3 = 0x0dead_beef\n"
         "\t\t\t\t\t\t\t\toct1 = 0o0001234567\n"
         "\t\t\t\t\t\t\t\toct2 = 0o000755\n"
         "\t\t\t\t\t\t\t\tbin1 = 0b0000011010110\n"
         "\t\t\t\t\t\t\t",
            179},

        "{\"hex1\": {\"type\": \"integer\", \"value\": \"3735928559\"}, \"hex2\": {\"type\": \"integer\", \"value\": "
        "\"3735928559\"}, \"hex3\": {\"type\": \"integer\", \"value\": \"3735928559\"}, \"oct1\": {\"type\": "
        "\"integer\", \"value\": \"342391\"}, \"oct2\": {\"type\": \"integer\", \"value\": \"493\"}, \"bin1\": "
        "{\"type\": \"integer\", \"value\": \"214\"}}"},
    {"parsing_integers.cpp:140", ExternalCase::Kind::Rejected, {"val = -0x1", 10}, {}},
    {"parsing_integers.cpp:141", ExternalCase::Kind::Rejected, {"val = -0o1", 10}, {}},
    {"parsing_integers.cpp:142", ExternalCase::Kind::Rejected, {"val = -0b1", 10}, {}},
    {"parsing_integers.cpp:146", ExternalCase::Kind::Document, {"val = 0x7FFFFFFFFFFFFFFF", 24},

        "{\"val\": {\"type\": \"integer\", \"value\": \"9223372036854775807\"}}"},
    {"parsing_integers.cpp:147", ExternalCase::Kind::Document, {"val = 0o777777777777777777777", 29},

        "{\"val\": {\"type\": \"integer\", \"value\": \"9223372036854775807\"}}"},
    {"parsing_integers.cpp:148", ExternalCase::Kind::Document,
        {"val = 0b111111111111111111111111111111111111111111111111111111111111111", 71},

        "{\"val\": {\"type\": \"integer\", \"value\": \"9223372036854775807\"}}"},
    {"parsing_integers.cpp:151", ExternalCase::Kind::Rejected, {"val =       0x8000000000000000", 30}, {}},
    {"parsing_integers.cpp:152", ExternalCase::Kind::Rejected, {"val = 0o1000000000000000000000", 30}, {}},
    {"parsing_integers.cpp:153", ExternalCase::Kind::Rejected,
        {"val = 0b1000000000000000000000000000000000000000000000000000000000000000", 72}, {}},
    {"parsing_integers.cpp:156", ExternalCase::Kind::Rejected, {"val = 0x ", 9}, {}},
    {"parsing_integers.cpp:157", ExternalCase::Kind::Rejected, {"val = 0o ", 9}, {}},
    {"parsing_integers.cpp:158", ExternalCase::Kind::Rejected, {"val = 0b ", 9}, {}},
    {"parsing_integers.cpp:161", ExternalCase::Kind::Document, {"val = 0xDEADBEEF", 16},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"parsing_integers.cpp:162", ExternalCase::Kind::Document, {"val = 0xdeadbeef", 16},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"parsing_integers.cpp:163", ExternalCase::Kind::Document, {"val = 0xDEADbeef", 16},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"parsing_integers.cpp:164", ExternalCase::Kind::Document, {"val = 0xDEAD_BEEF", 17},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"parsing_integers.cpp:165", ExternalCase::Kind::Document, {"val = 0xdead_beef", 17},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"parsing_integers.cpp:166", ExternalCase::Kind::Document, {"val = 0xdead_BEEF", 17},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"parsing_integers.cpp:167", ExternalCase::Kind::Document, {"val = 0xFF", 10},

        "{\"val\": {\"type\": \"integer\", \"value\": \"255\"}}"},
    {"parsing_integers.cpp:168", ExternalCase::Kind::Document, {"val = 0x00FF", 12},

        "{\"val\": {\"type\": \"integer\", \"value\": \"255\"}}"},
    {"parsing_integers.cpp:169", ExternalCase::Kind::Document, {"val = 0x0000FF", 14},

        "{\"val\": {\"type\": \"integer\", \"value\": \"255\"}}"},
    {"parsing_integers.cpp:170", ExternalCase::Kind::Document, {"val = 0o777", 11},

        "{\"val\": {\"type\": \"integer\", \"value\": \"511\"}}"},
    {"parsing_integers.cpp:171", ExternalCase::Kind::Document, {"val = 0o7_7_7", 13},

        "{\"val\": {\"type\": \"integer\", \"value\": \"511\"}}"},
    {"parsing_integers.cpp:172", ExternalCase::Kind::Document, {"val = 0o007", 11},

        "{\"val\": {\"type\": \"integer\", \"value\": \"7\"}}"},
    {"parsing_integers.cpp:173", ExternalCase::Kind::Document, {"val = 0b10000", 13},

        "{\"val\": {\"type\": \"integer\", \"value\": \"16\"}}"},
    {"parsing_integers.cpp:174", ExternalCase::Kind::Document, {"val = 0b010000", 14},

        "{\"val\": {\"type\": \"integer\", \"value\": \"16\"}}"},
    {"parsing_integers.cpp:175", ExternalCase::Kind::Document, {"val = 0b01_00_00", 16},

        "{\"val\": {\"type\": \"integer\", \"value\": \"16\"}}"},
    {"parsing_integers.cpp:176", ExternalCase::Kind::Document, {"val = 0b111111", 14},

        "{\"val\": {\"type\": \"integer\", \"value\": \"63\"}}"},
    {"parsing_key_value_pairs.cpp:10", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\tkey = \"value\"\n"
         "\t\t\t\t\t\t\t\tbare_key = \"value\"\n"
         "\t\t\t\t\t\t\t\tbare-key = \"value\"\n"
         "\t\t\t\t\t\t\t\t1234 = \"value\"\n"
         "\t\t\t\t\t\t\t\t\"\" = \"blank\"\n"
         "\t\t\t\t\t\t\t",
            128},

        "{\"key\": {\"type\": \"string\", \"value\": \"value\"}, \"bare_key\": {\"type\": \"string\", \"value\": "
        "\"value\"}, \"bare-key\": {\"type\": \"string\", \"value\": \"value\"}, \"1234\": {\"type\": \"string\", "
        "\"value\": \"value\"}, \"\": {\"type\": \"string\", \"value\": \"blank\"}}"},
    {"parsing_key_value_pairs.cpp:31", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t\"127.0.0.1\" = \"value\"\n"
         "\t\t\t\t\t\t\t\t\"character encoding\" = \"value\"\n"
         "\t\t\t\t\t\t\t\t\"\312\216\307\235\312\236\" = \"value\"\n"
         "\t\t\t\t\t\t\t\t'key2' = \"value\"\n"
         "\t\t\t\t\t\t\t\t'quoted \"value\"' = \"value\"\n"
         "\t\t\t\t\t\t\t\t'' = 'blank'\n"
         "\t\t\t\t\t\t\t",
            185},

        "{\"127.0.0.1\": {\"type\": \"string\", \"value\": \"value\"}, \"character encoding\": {\"type\": \"string\", "
        "\"value\": \"value\"}, \"\\u028e\\u01dd\\u029e\": {\"type\": \"string\", \"value\": \"value\"}, \"key2\": "
        "{\"type\": \"string\", \"value\": \"value\"}, \"quoted \\\"value\\\"\": {\"type\": \"string\", \"value\": "
        "\"value\"}, \"\": {\"type\": \"string\", \"value\": \"blank\"}}"},
    {"parsing_key_value_pairs.cpp:51", ExternalCase::Kind::Rejected, {"= \"no key name\"", 15}, {}},
    {"parsing_key_value_pairs.cpp:53", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t# DO NOT DO THIS\n"
         "\t\tname = \"Tom\"\n"
         "\t\tname = \"Pradyun\"\n"
         "\t",
            55},
        {}},
    {"parsing_key_value_pairs.cpp:62", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\tname = \"Orange\"\n"
         "\t\t\t\t\t\t\t\tphysical.color = \"orange\"\n"
         "\t\t\t\t\t\t\t\tphysical.shape = \"round\"\n"
         "\t\t\t\t\t\t\t\tsite.\"google.com\" = true\n"
         "\t\t\t\t\t\t\t\t3.14159 = \"pi\"\n"
         "\t\t\t\t\t\t\t",
            155},

        "{\"name\": {\"type\": \"string\", \"value\": \"Orange\"}, \"physical/color\": {\"type\": \"string\", "
        "\"value\": \"orange\"}, \"physical/shape\": {\"type\": \"string\", \"value\": \"round\"}, "
        "\"site/google.com\": {\"type\": \"bool\", \"value\": \"true\"}, \"3/14159\": {\"type\": \"string\", "
        "\"value\": \"pi\"}}"},
    {"parsing_key_value_pairs.cpp:80", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\tfruit.apple.smooth = true\n"
         "\t\t\t\t\t\t\t\tfruit.orange = 2\n"
         "\t\t\t\t\t\t\t",
            67},

        "{\"fruit/apple/smooth\": {\"type\": \"bool\", \"value\": \"true\"}, \"fruit/orange\": {\"type\": \"integer\", "
        "\"value\": \"2\"}}"},
    {"parsing_key_value_pairs.cpp:91", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t# THIS IS INVALID\n"
         "\t\tfruit.apple = 1\n"
         "\t\tfruit.apple.smooth = true\n"
         "\t",
            68},
        {}},
    {"parsing_key_value_pairs.cpp:97", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t# VALID BUT DISCOURAGED\n"
         "\n"
         "\t\t\t\t\t\t\t\tapple.type = \"fruit\"\n"
         "\t\t\t\t\t\t\t\torange.type = \"fruit\"\n"
         "\n"
         "\t\t\t\t\t\t\t\tapple.skin = \"thin\"\n"
         "\t\t\t\t\t\t\t\torange.skin = \"thick\"\n"
         "\n"
         "\t\t\t\t\t\t\t\tapple.color = \"red\"\n"
         "\t\t\t\t\t\t\t\torange.color = \"orange\"\n"
         "\t\t\t\t\t\t\t",
            220},

        "{\"apple/type\": {\"type\": \"string\", \"value\": \"fruit\"}, \"apple/skin\": {\"type\": \"string\", "
        "\"value\": \"thin\"}, \"apple/color\": {\"type\": \"string\", \"value\": \"red\"}, \"orange/type\": "
        "{\"type\": \"string\", \"value\": \"fruit\"}, \"orange/skin\": {\"type\": \"string\", \"value\": \"thick\"}, "
        "\"orange/color\": {\"type\": \"string\", \"value\": \"orange\"}}"},
    {"parsing_key_value_pairs.cpp:120", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t# RECOMMENDED\n"
         "\n"
         "\t\t\t\t\t\t\t\tapple.type = \"fruit\"\n"
         "\t\t\t\t\t\t\t\tapple.skin = \"thin\"\n"
         "\t\t\t\t\t\t\t\tapple.color = \"red\"\n"
         "\n"
         "\t\t\t\t\t\t\t\torange.type = \"fruit\"\n"
         "\t\t\t\t\t\t\t\torange.skin = \"thick\"\n"
         "\t\t\t\t\t\t\t\torange.color = \"orange\"\n"
         "\t\t\t\t\t\t\t",
            209},

        "{\"apple/type\": {\"type\": \"string\", \"value\": \"fruit\"}, \"apple/skin\": {\"type\": \"string\", "
        "\"value\": \"thin\"}, \"apple/color\": {\"type\": \"string\", \"value\": \"red\"}, \"orange/type\": "
        "{\"type\": \"string\", \"value\": \"fruit\"}, \"orange/skin\": {\"type\": \"string\", \"value\": \"thick\"}, "
        "\"orange/color\": {\"type\": \"string\", \"value\": \"orange\"}}"},
    {"parsing_key_value_pairs.cpp:146", ExternalCase::Kind::Rejected, {"key+1 = 0", 9}, {}},
    {"parsing_key_value_pairs.cpp:160", ExternalCase::Kind::Rejected, {"\312\216\307\235\312\236 = 1", 10}, {}},
    {"parsing_key_value_pairs.cpp:161", ExternalCase::Kind::Rejected, {"Fu\303\237 = 2", 8}, {}},
    {"parsing_key_value_pairs.cpp:162", ExternalCase::Kind::Rejected, {"\360\237\230\202 = 3", 8}, {}},
    {"parsing_key_value_pairs.cpp:163", ExternalCase::Kind::Rejected,
        {"\346\261\211\350\257\255\345\244\247\345\255\227\345\205\270 = 4", 19}, {}},
    {"parsing_key_value_pairs.cpp:164", ExternalCase::Kind::Rejected, {"\350\276\255\346\272\220 = 5", 10}, {}},
    {"parsing_key_value_pairs.cpp:165", ExternalCase::Kind::Rejected,
        {"\340\256\252\340\257\206\340\256\243\340\257\215\340\256\237\340\256\277\340\256\260\340\257\207\340\256\256"
         "\340\257\215 = 6",
            34},
        {}},
    {"parsing_key_value_pairs.cpp:177", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\ta     = 2\n"
         "\t\ta = 3\n"
         "\t",
            22},
        {}},
    {"parsing_key_value_pairs.cpp:183", ExternalCase::Kind::Rejected, {"a b = 3", 7}, {}},
    {"parsing_key_value_pairs.cpp:186", ExternalCase::Kind::Accepted, {"\"a b\" = 3", 9}, {}},
    {"parsing_key_value_pairs.cpp:187", ExternalCase::Kind::Accepted, {"'a b' = 3", 9}, {}},
    {"parsing_key_value_pairs.cpp:188", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t\"a b\" = 3\n"
         "\t\t'a b' = 3\n"
         "\t",
            26},
        {}},
    {"parsing_key_value_pairs.cpp:194", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\"a b\" = 3\n"
         "\t\t'a  b' = 3\n"
         "\t",
            27},
        {}},
    {"parsing_key_value_pairs.cpp:200", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t\"a \" = 2\n"
         "\t\t'a ' = 3\n"
         "\t",
            24},
        {}},
    {"parsing_key_value_pairs.cpp:206", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\"a \" = 2\n"
         "\t\t\"a  \" = 3\n"
         "\t",
            25},
        {}},
    {"parsing_key_value_pairs.cpp:212", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\"a\\n\" = 2\n"
         "\t\t\"a\\r\" = 3\n"
         "\t\t\"a\\t\" = 3\n"
         "\t\t\"a\\f\" = 3\n"
         "\t",
            50},
        {}},
    {"parsing_key_value_pairs.cpp:220", ExternalCase::Kind::Accepted, {"a = 3", 5}, {}},
    {"parsing_key_value_pairs.cpp:221", ExternalCase::Kind::Accepted, {"'a' = 3", 7}, {}},
    {"parsing_key_value_pairs.cpp:222", ExternalCase::Kind::Accepted, {"\"a\" = 3", 7}, {}},
    {"parsing_key_value_pairs.cpp:223", ExternalCase::Kind::Accepted, {"a.b = 3", 7}, {}},
    {"parsing_key_value_pairs.cpp:224", ExternalCase::Kind::Accepted, {"'a'.b = 3", 9}, {}},
    {"parsing_key_value_pairs.cpp:225", ExternalCase::Kind::Accepted, {"\"a\".b = 3", 9}, {}},
    {"parsing_key_value_pairs.cpp:226", ExternalCase::Kind::Accepted, {"a.'b' = 3", 9}, {}},
    {"parsing_key_value_pairs.cpp:227", ExternalCase::Kind::Accepted, {"'a'.'b' = 3", 11}, {}},
    {"parsing_key_value_pairs.cpp:228", ExternalCase::Kind::Accepted, {"\"a\".'b' = 3", 11}, {}},
    {"parsing_key_value_pairs.cpp:229", ExternalCase::Kind::Accepted, {"a.\"b\" = 3", 9}, {}},
    {"parsing_key_value_pairs.cpp:230", ExternalCase::Kind::Accepted, {"'a'.\"b\" = 3", 11}, {}},
    {"parsing_key_value_pairs.cpp:231", ExternalCase::Kind::Accepted, {"\"a\".\"b\" = 3", 11}, {}},
    {"parsing_key_value_pairs.cpp:234", ExternalCase::Kind::Rejected, {"'''a''' = 3", 11}, {}},
    {"parsing_key_value_pairs.cpp:235", ExternalCase::Kind::Rejected, {"\"\"\"a\"\"\" = 3", 11}, {}},
    {"parsing_key_value_pairs.cpp:236", ExternalCase::Kind::Rejected, {"a.'''b''' = 3", 13}, {}},
    {"parsing_key_value_pairs.cpp:237", ExternalCase::Kind::Rejected, {"a.\"\"\"b\"\"\" = 3", 13}, {}},
    {"parsing_key_value_pairs.cpp:240", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\ta = \" to do \"\n"
         "\t\t\t\t\t\t\t\tb = \"to do\"\n"
         "\t\t\t\t\t\t\t",
            50},

        "{\"a\": {\"type\": \"string\", \"value\": \" to do \"}, \"b\": {\"type\": \"string\", \"value\": \"to do\"}}"},
    {"parsing_key_value_pairs.cpp:252", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\ta = to do\n"
         "\t\tb = todo\n"
         "\t",
            25},
        {}},
    {"parsing_key_value_pairs.cpp:258", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\ta = 2\n"
         "\t\t'a' = 2\n"
         "\t",
            20},
        {}},
    {"parsing_key_value_pairs.cpp:262", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t'a' = 2\n"
         "\t\t\"a\" = 2\n"
         "\t",
            22},
        {}},
    {"parsing_key_value_pairs.cpp:266", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t'a' = 2\n"
         "\t\t\"\"\"a\"\"\" = 2\n"
         "\t",
            26},
        {}},
    {"parsing_key_value_pairs.cpp:270", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t'''a''' = 2\n"
         "\t\t\"\"\"a\"\"\" = 2\n"
         "\t",
            30},
        {}},
    {"parsing_key_value_pairs.cpp:276", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\ta = 2\n"
         "\t\tA = 3\n"
         "\t",
            18},
        {}},
    {"parsing_key_value_pairs.cpp:282", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\ta = \"\\\"quoted\\\"\"\n"
         "\t\t\t\t\t\t\t\tb = \"\"\"\"quoted\"\"\"\"\n"
         "\t\t\t\t\t\t\t",
            60},

        "{\"a\": {\"type\": \"string\", \"value\": \"\\\"quoted\\\"\"}, \"b\": {\"type\": \"string\", \"value\": "
        "\"\\\"quoted\\\"\"}}"},
    {"parsing_key_value_pairs.cpp:294", ExternalCase::Kind::Rejected, {"\"a = \"test\"", 11}, {}},
    {"parsing_key_value_pairs.cpp:295", ExternalCase::Kind::Rejected, {"'a = 'test'", 11}, {}},
    {"parsing_key_value_pairs.cpp:296", ExternalCase::Kind::Rejected, {"\"a = 'test\"", 11}, {}},
    {"parsing_key_value_pairs.cpp:297", ExternalCase::Kind::Rejected, {"'a = \"test'", 11}, {}},
    {"parsing_key_value_pairs.cpp:300", ExternalCase::Kind::Rejected, {"\"a'b = 3", 8}, {}},
    {"parsing_key_value_pairs.cpp:301", ExternalCase::Kind::Rejected, {"\"a\"b = 3", 8}, {}},
    {"parsing_key_value_pairs.cpp:304", ExternalCase::Kind::Accepted, {"\"a'b\" = 2", 9}, {}},
    {"parsing_key_value_pairs.cpp:305", ExternalCase::Kind::Accepted, {"\"a\\u0027b\" = 4", 14}, {}},
    {"parsing_key_value_pairs.cpp:306", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t\"a'b\" = 2\n"
         "\t\t\"a\\u0027b\" = 4\n"
         "\t",
            31},
        {}},
    {"parsing_key_value_pairs.cpp:312", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t'a\"b' = 2\n"
         "\t\t'a\\\"b' = 4\n"
         "\t",
            27},
        {}},
    {"parsing_key_value_pairs.cpp:318", ExternalCase::Kind::Accepted, {"a = 1", 5}, {}},
    {"parsing_key_value_pairs.cpp:319", ExternalCase::Kind::Accepted, {"\"\\u0061\" = 2", 12}, {}},
    {"parsing_key_value_pairs.cpp:320", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\ta = 1\n"
         "\t\t\"\\u0061\" = 2\n"
         "\t",
            25},
        {}},
    {"parsing_key_value_pairs.cpp:326", ExternalCase::Kind::Rejected, {"\\u0061 = 2", 10}, {}},
    {"parsing_key_value_pairs.cpp:329", ExternalCase::Kind::Accepted, {"\"\" = 2", 6}, {}},
    {"parsing_key_value_pairs.cpp:330", ExternalCase::Kind::Accepted, {"'' = 3", 6}, {}},
    {"parsing_key_value_pairs.cpp:331", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t\"\" = 2\n"
         "\t\t'' = 3\n"
         "\t",
            20},
        {}},
    {"parsing_key_value_pairs.cpp:337", ExternalCase::Kind::Accepted, {"1234 = 5", 8}, {}},
    {"parsing_key_value_pairs.cpp:338", ExternalCase::Kind::Accepted, {"\"1234\" = 5", 10}, {}},
    {"parsing_key_value_pairs.cpp:339", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t1234 = 5\n"
         "\t\t\"1234\" = 5\n"
         "\t",
            26},
        {}},
    {"parsing_key_value_pairs.cpp:346", ExternalCase::Kind::Accepted, {"'1234' = 5", 10}, {}},
    {"parsing_key_value_pairs.cpp:347", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t1234 = 5\n"
         "\t\t'1234' = 5\n"
         "\t",
            26},
        {}},
    {"parsing_key_value_pairs.cpp:353", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t1234 = 5\n"
         "\t\t01234 = 5\n"
         "\t",
            25},
        {}},
    {"parsing_key_value_pairs.cpp:359", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t12e3 = 4\n"
         "\t\t12000 = 5\n"
         "\t",
            25},
        {}},
    {"parsing_key_value_pairs.cpp:365", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t1.2e3 = 4\n"
         "\t\t1200 = 5\n"
         "\t",
            25},
        {}},
    {"parsing_key_value_pairs.cpp:371", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t1.2e3 = 4\n"
         "\t\t\"1.2e3\" = 5\n"
         "\t",
            28},
        {}},
    {"parsing_key_value_pairs.cpp:377", ExternalCase::Kind::Accepted, {"12e3 = 4", 8}, {}},
    {"parsing_key_value_pairs.cpp:378", ExternalCase::Kind::Accepted, {"\"12e3\" = 5", 10}, {}},
    {"parsing_key_value_pairs.cpp:379", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t12e3 = 4\n"
         "\t\t\"12e3\" = 5\n"
         "\t",
            26},
        {}},
    {"parsing_key_value_pairs.cpp:385", ExternalCase::Kind::Accepted, {"1.2e3 = 4", 9}, {}},
    {"parsing_key_value_pairs.cpp:386", ExternalCase::Kind::Accepted, {"1.\"2e3\" = 5", 11}, {}},
    {"parsing_key_value_pairs.cpp:387", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t1.2e3 = 4\n"
         "\t\t1.\"2e3\" = 5\n"
         "\t",
            28},
        {}},
    {"parsing_key_value_pairs.cpp:394", ExternalCase::Kind::Accepted, {"\"1\".2e3 = 5", 11}, {}},
    {"parsing_key_value_pairs.cpp:395", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t1.2e3 = 4\n"
         "\t\t\"1\".2e3 = 5\n"
         "\t",
            28},
        {}},
    {"parsing_spec_example.cpp:47", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t# This is a TOML document.\n"
         "\n"
         "\t\ttitle = \"TOML Example\"\n"
         "\n"
         "\t\t[owner]\n"
         "\t\tname = \"Tom Preston-Werner\"\n"
         "\t\tdob = 1979-05-27T07:32:00-08:00 # First class dates\n"
         "\n"
         "\t\t[database]\n"
         "\t\tserver = \"192.168.1.1\"\n"
         "\t\tports = [ 8001, 8001, 8002 ]\n"
         "\t\tconnection_max = 5000\n"
         "\t\tenabled = true\n"
         "\n"
         "\t\t[servers]\n"
         "\n"
         "\t\t  # Indentation (tabs and/or spaces) is allowed but not required\n"
         "\t\t  [servers.alpha]\n"
         "\t\t  ip = \"10.0.0.1\"\n"
         "\t\t  dc = \"eqdc10\"\n"
         "\n"
         "\t\t  [servers.beta]\n"
         "\t\t  ip = \"10.0.0.2\"\n"
         "\t\t  dc = \"eqdc10\"\n"
         "\n"
         "\t\t[clients]\n"
         "\t\tdata = [ [\"gamma\", \"delta\"], [1, 2] ]\n"
         "\n"
         "\t\t# Line breaks are OK when inside arrays\n"
         "\t\thosts = [\n"
         "\t\t  \"alpha\",\n"
         "\t\t  \"omega\"\n"
         "\t\t]\n"
         "\t",
            597},

        "{\"title\": {\"type\": \"string\", \"value\": \"TOML Example\"}, \"owner/name\": {\"type\": \"string\", "
        "\"value\": \"Tom Preston-Werner\"}, \"owner/dob\": {\"type\": \"datetime\", \"value\": "
        "\"1979-05-27T07:32:00-08:00\"}, \"database/server\": {\"type\": \"string\", \"value\": \"192.168.1.1\"}, "
        "\"database/connection_max\": {\"type\": \"integer\", \"value\": \"5000\"}, \"database/enabled\": {\"type\": "
        "\"bool\", \"value\": \"true\"}, \"servers/alpha/ip\": {\"type\": \"string\", \"value\": \"10.0.0.1\"}, "
        "\"servers/alpha/dc\": {\"type\": \"string\", \"value\": \"eqdc10\"}, \"servers/beta/ip\": {\"type\": "
        "\"string\", \"value\": \"10.0.0.2\"}, \"servers/beta/dc\": {\"type\": \"string\", \"value\": \"eqdc10\"}, "
        "\"clients/data/0/0\": {\"type\": \"string\", \"value\": \"gamma\"}, \"clients/data/0/1\": {\"type\": "
        "\"string\", \"value\": \"delta\"}, \"clients/data/1/0\": {\"type\": \"integer\", \"value\": \"1\"}, "
        "\"clients/data/1/1\": {\"type\": \"integer\", \"value\": \"2\"}, \"clients/hosts/0\": {\"type\": \"string\", "
        "\"value\": \"alpha\"}, \"clients/hosts/1\": {\"type\": \"string\", \"value\": \"omega\"}}"},
    {"parsing_strings.cpp:10", ExternalCase::Kind::Paths,
        {"\n"
         "str = \"I'm a string. \\\"You can quote me\\\". Name\\tJos\\u00E9\\nLocation\\tSF.\"\n"
         "\n"
         "str1 = \"\"\"\n"
         "Roses are red\n"
         "Violets are blue\"\"\"\n"
         "\n"
         "str2 = \"\"\"\n"
         "\n"
         "Roses are red\n"
         "Violets are blue\"\"\"\n",
            169},

        "{\"str\": {\"type\": \"string\", \"value\": \"I'm a string. \\\"You can quote me\\\". "
        "Name\\tJos\\u00e9\\nLocation\\tSF.\"}, \"str1\": {\"type\": \"string\", \"value\": \"Roses are red\\nViolets "
        "are blue\"}, \"str2\": {\"type\": \"string\", \"value\": \"\\nRoses are red\\nViolets are blue\"}}"},
    {"parsing_strings.cpp:31", ExternalCase::Kind::Paths,
        {"\n"
         "# The following strings are byte-for-byte equivalent:\n"
         "str1 = \"The quick brown fox jumps over the lazy dog.\"\n"
         "\n"
         "str2 = \"\"\"\n"
         "The quick brown \\\n"
         "\n"
         "\n"
         "  fox jumps over \\\n"
         "    the lazy dog.\"\"\"\n"
         "\n"
         "str3 = \"\"\"\\\n"
         "       The quick brown \\\n"
         "       fox jumps over \\\n"
         "       the lazy dog.\\\n"
         "       \"\"\"\n"
         "\n"
         "str4 = \"\"\"Here are two quotation marks: \"\". Simple enough.\"\"\"\n"
         "# str5 = \"\"\"Here are three quotation marks: \"\"\".\"\"\"  # INVALID\n"
         "str5 = \"\"\"Here are three quotation marks: \"\"\\\".\"\"\"\n"
         "str6 = \"\"\"Here are fifteen quotation marks: \"\"\\\"\"\"\\\"\"\"\\\"\"\"\\\"\"\"\\\".\"\"\"\n"
         "\n"
         "# \"This,\" she said, \"is just a pointless statement.\"\n"
         "str7 = \"\"\"\"This,\" she said, \"is just a pointless statement.\"\"\"\"\n",
            640},

        "{\"str1\": {\"type\": \"string\", \"value\": \"The quick brown fox jumps over the lazy dog.\"}, \"str2\": "
        "{\"type\": \"string\", \"value\": \"The quick brown fox jumps over the lazy dog.\"}, \"str3\": {\"type\": "
        "\"string\", \"value\": \"The quick brown fox jumps over the lazy dog.\"}, \"str4\": {\"type\": \"string\", "
        "\"value\": \"Here are two quotation marks: \\\"\\\". Simple enough.\"}, \"str5\": {\"type\": \"string\", "
        "\"value\": \"Here are three quotation marks: \\\"\\\"\\\".\"}, \"str6\": {\"type\": \"string\", \"value\": "
        "\"Here are fifteen quotation marks: \\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\".\"}, "
        "\"str7\": {\"type\": \"string\", \"value\": \"\\\"This,\\\" she said, \\\"is just a pointless "
        "statement.\\\"\"}}"},
    {"parsing_strings.cpp:71", ExternalCase::Kind::Paths,
        {"\n"
         "# What you see is what you get.\n"
         "winpath  = 'C:\\Users\\nodejs\\templates'\n"
         "winpath2 = '\\\\ServerX\\admin$\\system32\\'\n"
         "quoted   = 'Tom \"Dubs\" Preston-Werner'\n"
         "regex    = '<\\i\\c*\\s*>'\n"
         "regex2 = '''I [dw]on't need \\d{2} apples'''\n"
         "lines  = '''\n"
         "The first newline is\n"
         "trimmed in raw strings.\n"
         "   All other whitespace\n"
         "   is preserved.\n"
         "'''\n"
         "lines2  = '''\n"
         "\n"
         "The first newline is\n"
         "trimmed in raw strings.\n"
         "   All other whitespace\n"
         "   is preserved.\n"
         "'''\n",
            427},

        "{\"winpath\": {\"type\": \"string\", \"value\": \"C:\\\\Users\\\\nodejs\\\\templates\"}, \"winpath2\": "
        "{\"type\": \"string\", \"value\": \"\\\\\\\\ServerX\\\\admin$\\\\system32\\\\\"}, \"quoted\": {\"type\": "
        "\"string\", \"value\": \"Tom \\\"Dubs\\\" Preston-Werner\"}, \"regex\": {\"type\": \"string\", \"value\": "
        "\"<\\\\i\\\\c*\\\\s*>\"}, \"regex2\": {\"type\": \"string\", \"value\": \"I [dw]on't need \\\\d{2} apples\"}, "
        "\"lines\": {\"type\": \"string\", \"value\": \"The first newline is\\ntrimmed in raw strings.\\n   All other "
        "whitespace\\n   is preserved.\\n\"}, \"lines2\": {\"type\": \"string\", \"value\": \"\\nThe first newline "
        "is\\ntrimmed in raw strings.\\n   All other whitespace\\n   is preserved.\\n\"}}"},
    {"parsing_strings.cpp:113", ExternalCase::Kind::Paths,
        {"\n"
         "quot15 = '''Here are fifteen quotation marks: \"\"\"\"\"\"\"\"\"\"\"\"\"\"\"'''\n"
         "\n"
         "# apos15 = '''Here are fifteen apostrophes: ''''''''''''''''''  # INVALID\n"
         "apos15 = \"Here are fifteen apostrophes: '''''''''''''''\"\n"
         "\n"
         "# 'That's still pointless', she said.\n"
         "str = ''''That's still pointless', she said.'''\n",
            285},

        "{\"quot15\": {\"type\": \"string\", \"value\": \"Here are fifteen quotation marks: "
        "\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\"}, \"apos15\": {\"type\": \"string\", "
        "\"value\": \"Here are fifteen apostrophes: '''''''''''''''\"}, \"str\": {\"type\": \"string\", \"value\": "
        "\"'That's still pointless', she said.\"}}"},
    {"parsing_strings.cpp:133", ExternalCase::Kind::Document,
        {"val = \"The quick brown fox jumps over the lazy dog\"", 51},

        "{\"val\": {\"type\": \"string\", \"value\": \"The quick brown fox jumps over the lazy dog\"}}"},
    {"parsing_strings.cpp:136", ExternalCase::Kind::Document,
        {"val = 'The quick brown fox jumps over the lazy dog'", 51},

        "{\"val\": {\"type\": \"string\", \"value\": \"The quick brown fox jumps over the lazy dog\"}}"},
    {"parsing_strings.cpp:139", ExternalCase::Kind::Document,
        {"val = \"\"\"The quick brown fox jumps over the lazy dog\"\"\"", 55},

        "{\"val\": {\"type\": \"string\", \"value\": \"The quick brown fox jumps over the lazy dog\"}}"},
    {"parsing_strings.cpp:142", ExternalCase::Kind::Document,
        {"val = '''The quick brown fox jumps over the lazy dog'''", 55},

        "{\"val\": {\"type\": \"string\", \"value\": \"The quick brown fox jumps over the lazy dog\"}}"},
    {"parsing_strings.cpp:147", ExternalCase::Kind::Document,
        {"val = \"\303\235\303\264\303\272'\342\204\223\342\204\223 \316\273\303\241\306\255\303\250 "
         "\342\202\245\303\250 \303\241\306\222\306\255\303\250\305\231 \306\255\316\273\303\257\306\250 - #\"",
            60},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u00dd\\u00f4\\u00fa'\\u2113\\u2113 "
        "\\u03bb\\u00e1\\u01ad\\u00e8 \\u20a5\\u00e8 \\u00e1\\u0192\\u01ad\\u00e8\\u0159 \\u01ad\\u03bb\\u00ef\\u01a8 "
        "- #\"}}"},
    {"parsing_strings.cpp:148", ExternalCase::Kind::Document,
        {"val = \" \303\202\303\261\316\264 \317\211\316\273\303\250\303\261 \\\"'\306\250 \303\241\305\231\303\250 "
         "\303\257\303\261 \306\255\316\273\303\250 \306\250\306\255\305\231\303\257\303\261\317\261, "
         "\303\241\342\204\223\303\264\303\261\317\261 \317\211\303\257\306\255\316\273 # \\\"\"",
            89},

        "{\"val\": {\"type\": \"string\", \"value\": \" \\u00c2\\u00f1\\u03b4 \\u03c9\\u03bb\\u00e8\\u00f1 "
        "\\\"'\\u01a8 \\u00e1\\u0159\\u00e8 \\u00ef\\u00f1 \\u01ad\\u03bb\\u00e8 "
        "\\u01a8\\u01ad\\u0159\\u00ef\\u00f1\\u03f1, \\u00e1\\u2113\\u00f4\\u00f1\\u03f1 \\u03c9\\u00ef\\u01ad\\u03bb "
        "# \\\"\"}}"},
    {"parsing_strings.cpp:151", ExternalCase::Kind::Document,
        {"val = \"\303\235\303\264\303\272 \316\264\303\264\303\261'\306\255 \306\255\316\273\303\257\303\261\306\231 "
         "\306\250\303\264\342\202\245\303\250 \303\272\306\250\303\250\305\231 \317\211\303\264\303\261'\306\255 "
         "\316\264\303\264 \306\255\316\273\303\241\306\255?\"",
            79},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u00dd\\u00f4\\u00fa \\u03b4\\u00f4\\u00f1'\\u01ad "
        "\\u01ad\\u03bb\\u00ef\\u00f1\\u0199 \\u01a8\\u00f4\\u20a5\\u00e8 \\u00fa\\u01a8\\u00e8\\u0159 "
        "\\u03c9\\u00f4\\u00f1'\\u01ad \\u03b4\\u00f4 \\u01ad\\u03bb\\u00e1\\u01ad?\"}}"},
    {"parsing_strings.cpp:156", ExternalCase::Kind::Document, {"val = \"\\\"\\u03B1\\u03B2\\u03B3\\\"\"", 30},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\\"\\u03b1\\u03b2\\u03b3\\\"\"}}"},
    {"parsing_strings.cpp:160", ExternalCase::Kind::Document,
        {"val = \"\\x00\\x10\\x20\\x30\\x40\\x50\\x60\\x70\\x80\\x90\\x11\\xFF\\xEE\"", 60},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u0000\\u0010 0@P`p\\u0080\\u0090\\u0011\\u00ff\\u00ee\"}}"},
    {"parsing_strings.cpp:169", ExternalCase::Kind::Document, {"val = \"\\e[31mfoo\\e[0m\"", 22},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u001b[31mfoo\\u001b[0m\"}}"},
    {"parsing_strings.cpp:172", ExternalCase::Kind::Rejected, {"\"\\e[31mfoo\\e[0m\"", 16}, {}},
    {"parsing_strings.cpp:176", ExternalCase::Kind::Rejected, {"str = \"\\U1234567\"", 17}, {}},
    {"parsing_strings.cpp:177", ExternalCase::Kind::Rejected, {"str = \"\\U123456\"", 16}, {}},
    {"parsing_strings.cpp:178", ExternalCase::Kind::Rejected, {"str = \"\\U12345\"", 15}, {}},
    {"parsing_strings.cpp:179", ExternalCase::Kind::Rejected, {"str = \"\\U1234\"", 14}, {}},
    {"parsing_strings.cpp:180", ExternalCase::Kind::Rejected, {"str = \"\\U123\"", 13}, {}},
    {"parsing_strings.cpp:181", ExternalCase::Kind::Rejected, {"str = \"\\U12\"", 12}, {}},
    {"parsing_strings.cpp:182", ExternalCase::Kind::Rejected, {"str = \"\\U1\"", 11}, {}},
    {"parsing_strings.cpp:185", ExternalCase::Kind::Rejected, {"str = \"\\u123\"", 13}, {}},
    {"parsing_strings.cpp:186", ExternalCase::Kind::Rejected, {"str = \"\\u12\"", 12}, {}},
    {"parsing_strings.cpp:187", ExternalCase::Kind::Rejected, {"str = \"\\u1\"", 11}, {}},
    {"parsing_strings.cpp:190", ExternalCase::Kind::Rejected, {"str = \"\\x1\"", 11}, {}},
    {"parsing_strings.cpp:193", ExternalCase::Kind::Document, {"val =  \"\"\" \"\"\"          ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \" \"}}"},
    {"parsing_strings.cpp:194", ExternalCase::Kind::Document, {"val =  \"\"\" \"\"\"\"         ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \" \\\"\"}}"},
    {"parsing_strings.cpp:195", ExternalCase::Kind::Document, {"val =  \"\"\" \"\"\"\"\"        ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \" \\\"\\\"\"}}"},
    {"parsing_strings.cpp:196", ExternalCase::Kind::Rejected, {"v= \"\"\" \"\"\"\"\"\"       ", 20}, {}},
    {"parsing_strings.cpp:197", ExternalCase::Kind::Document, {"val =  ''' '''          ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \" \"}}"},
    {"parsing_strings.cpp:198", ExternalCase::Kind::Document, {"val =  ''' ''''         ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \" '\"}}"},
    {"parsing_strings.cpp:199", ExternalCase::Kind::Document, {"val =  ''' '''''        ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \" ''\"}}"},
    {"parsing_strings.cpp:200", ExternalCase::Kind::Rejected, {"v= ''' ''''''       ", 20}, {}},
    {"parsing_strings.cpp:201", ExternalCase::Kind::Document, {"val =  \"\"\"\"\"\"           ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \"\"}}"},
    {"parsing_strings.cpp:202", ExternalCase::Kind::Document, {"val =  \"\"\"\" \"\"\"         ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\\" \"}}"},
    {"parsing_strings.cpp:203", ExternalCase::Kind::Document, {"val =  \"\"\"\"\" \"\"\"        ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\\"\\\" \"}}"},
    {"parsing_strings.cpp:204", ExternalCase::Kind::Rejected, {"v= \"\"\"\"\"\" \"\"\"       ", 20}, {}},
    {"parsing_strings.cpp:205", ExternalCase::Kind::Document, {"val =  ''''''           ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \"\"}}"},
    {"parsing_strings.cpp:206", ExternalCase::Kind::Document, {"val =  '''' '''         ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \"' \"}}"},
    {"parsing_strings.cpp:207", ExternalCase::Kind::Document, {"val =  ''''' '''        ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \"'' \"}}"},
    {"parsing_strings.cpp:208", ExternalCase::Kind::Rejected, {"v= '''''' '''       ", 20}, {}},
    {"parsing_strings.cpp:209", ExternalCase::Kind::Document, {"val =  \"\"\"\"\"\\\"\"\"\"\"\"     ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\\"\\\"\\\"\\\"\\\"\"}}"},
    {"parsing_strings.cpp:210", ExternalCase::Kind::Document, {"val =  \"\"\"\"\"\\\"\"\"\\\"\"\"\"\"\" ", 24},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\"}}"},
    {"parsing_tables.cpp:21", ExternalCase::Kind::Rejected, {"[]", 2}, {}},
    {"parsing_tables.cpp:25", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t[table-1]\n"
         "\t\t\t\t\t\t\t\tkey1 = \"some string\"\n"
         "\t\t\t\t\t\t\t\tkey2 = 123\n"
         "\n"
         "\t\t\t\t\t\t\t\t[table-2]\n"
         "\t\t\t\t\t\t\t\tkey1 = \"another string\"\n"
         "\t\t\t\t\t\t\t\tkey2 = 456\n"
         "\t\t\t\t\t\t\t",
            144},

        "{\"table-1/key1\": {\"type\": \"string\", \"value\": \"some string\"}, \"table-1/key2\": {\"type\": "
        "\"integer\", \"value\": \"123\"}, \"table-2/key1\": {\"type\": \"string\", \"value\": \"another string\"}, "
        "\"table-2/key2\": {\"type\": \"integer\", \"value\": \"456\"}}"},
    {"parsing_tables.cpp:49", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t[dog.\"tater.man\"]\n"
         "\t\t\t\t\t\t\t\ttype.name = \"pug\"\n"
         "\t\t\t\t\t\t\t",
            60},

        "{\"dog/tater.man/type/name\": {\"type\": \"string\", \"value\": \"pug\"}}"},
    {"parsing_tables.cpp:65", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\t\t\t\t\t\t[a.b.c]            # this is best practice\n"
         "\t\t\t\t\t\t\t\t[ d.e.f ]          # same as [d.e.f]\n"
         "\t\t\t\t\t\t\t\t[ g .  h  . i ]    # same as [g.h.i]\n"
         "\t\t\t\t\t\t\t\t[ j . \"k\" . 'l' ]  # same as [j.\"k\".'l']\n"
         "\t\t\t\t\t\t\t",
            198},
        {}},
    {"parsing_tables.cpp:92", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\t\t\t\t\t\t# [x] you\n"
         "\t\t\t\t\t\t\t\t# [x.y] don't\n"
         "\t\t\t\t\t\t\t\t# [x.y.z] need these\n"
         "\t\t\t\t\t\t\t\t[x.y.z.w] # for this to work\n"
         "\n"
         "\t\t\t\t\t\t\t\t[x] # defining a super-table afterwards is ok\n"
         "\t\t\t\t\t\t\t",
            169},
        {}},
    {"parsing_tables.cpp:110", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t# DO NOT DO THIS\n"
         "\n"
         "\t\t[fruit]\n"
         "\t\tapple = \"red\"\n"
         "\n"
         "\t\t[fruit]\n"
         "\t\torange = \"orange\"\n"
         "\t",
            79},
        {}},
    {"parsing_tables.cpp:119", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t# DO NOT DO THIS EITHER\n"
         "\n"
         "\t\t[fruit]\n"
         "\t\tapple = \"red\"\n"
         "\n"
         "\t\t[fruit.apple]\n"
         "\t\ttexture = \"smooth\"\n"
         "\t",
            93},
        {}},
    {"parsing_tables.cpp:130", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\t\t\t\t\t\t# VALID BUT DISCOURAGED\n"
         "\t\t\t\t\t\t\t\t[fruit.apple]\n"
         "\t\t\t\t\t\t\t\t[animal]\n"
         "\t\t\t\t\t\t\t\t[fruit.orange]\n"
         "\t\t\t\t\t\t\t",
            102},
        {}},
    {"parsing_tables.cpp:144", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\t\t\t\t\t\t# RECOMMENDED\n"
         "\t\t\t\t\t\t\t\t[fruit.apple]\n"
         "\t\t\t\t\t\t\t\t[fruit.orange]\n"
         "\t\t\t\t\t\t\t\t[animal]\n"
         "\t\t\t\t\t\t\t",
            92},
        {}},
    {"parsing_tables.cpp:161", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t# Top-level table begins.\n"
         "\t\t\t\t\t\t\t\tname = \"Fido\"\n"
         "\t\t\t\t\t\t\t\tbreed = \"pug\"\n"
         "\n"
         "\t\t\t\t\t\t\t\t# Top-level table ends.\n"
         "\t\t\t\t\t\t\t\t[owner]\n"
         "\t\t\t\t\t\t\t\tname = \"Regina Dogman\"\n"
         "\t\t\t\t\t\t\t\tmember_since = 1999-08-04\n"
         "\t\t\t\t\t\t\t",
            200},

        "{\"name\": {\"type\": \"string\", \"value\": \"Fido\"}, \"breed\": {\"type\": \"string\", \"value\": "
        "\"pug\"}, \"owner/name\": {\"type\": \"string\", \"value\": \"Regina Dogman\"}, \"owner/member_since\": "
        "{\"type\": \"date-local\", \"value\": \"1999-08-04\"}}"},
    {"parsing_tables.cpp:188", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\tfruit.apple.color = \"red\"\n"
         "\t\t\t\t\t\t\t\t# Defines a table named fruit\n"
         "\t\t\t\t\t\t\t\t# Defines a table named fruit.apple\n"
         "\n"
         "\t\t\t\t\t\t\t\tfruit.apple.taste.sweet = true\n"
         "\t\t\t\t\t\t\t\t# Defines a table named fruit.apple.taste\n"
         "\t\t\t\t\t\t\t\t# fruit and fruit.apple were already created\n"
         "\t\t\t\t\t\t\t",
            267},

        "{\"fruit/apple/color\": {\"type\": \"string\", \"value\": \"red\"}, \"fruit/apple/taste/sweet\": {\"type\": "
        "\"bool\", \"value\": \"true\"}}"},
    {"parsing_tables.cpp:211", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t[fruit]\n"
         "\t\tapple.color = \"red\"\n"
         "\t\tapple.taste.sweet = true\n"
         "\n"
         "\t\t[fruit.apple]  # INVALID\n"
         "\t",
            89},
        {}},
    {"parsing_tables.cpp:218", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t[fruit]\n"
         "\t\tapple.color = \"red\"\n"
         "\t\tapple.taste.sweet = true\n"
         "\n"
         "\t\t[fruit.apple.taste]  # INVALID\n"
         "\t",
            95},
        {}},
    {"parsing_tables.cpp:227", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t[fruit.apple.taste]\n"
         "\t\tsweet = true\n"
         "\n"
         "\t\t[fruit]\n"
         "\t\tapple.taste = { sweet = false }  # INVALID\n"
         "\t",
            95},
        {}},
    {"parsing_tables.cpp:234", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t[fruit.apple.taste]\n"
         "\t\tsweet = true\n"
         "\n"
         "\t\t[fruit]\n"
         "\t\tapple.taste.foo = \"bar\"  # INVALID\n"
         "\t",
            87},
        {}},
    {"parsing_tables.cpp:243", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t[fruit]\n"
         "\t\t\t\t\t\t\t\tapple.color = \"red\"\n"
         "\t\t\t\t\t\t\t\tapple.taste.sweet = true\n"
         "\n"
         "\t\t\t\t\t\t\t\t[fruit.apple.texture]  # you can add sub-tables\n"
         "\t\t\t\t\t\t\t\tsmooth = true\n"
         "\t\t\t\t\t\t\t",
            164},

        "{\"fruit/apple/color\": {\"type\": \"string\", \"value\": \"red\"}, \"fruit/apple/texture/smooth\": "
        "{\"type\": \"bool\", \"value\": \"true\"}}"},
    {"parsing_tables.cpp:263", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t[fruit]\n"
         "\t\tapple.color = \"red\"\n"
         "\t\tapple.taste.sweet = true\n"
         "\n"
         "\t\t[fruit.apple]\n"
         "\t\tshape = \"round\"\n"
         "\n"
         "\t\t[fruit.apple.texture]\n"
         "\t\tsmooth = true\n"
         "\t",
            137},
        {}},
    {"parsing_tables.cpp:277", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t[fruit.apple.texture]\n"
         "\t\t\t\t\t\t\t\tsmooth = true\n"
         "\n"
         "\t\t\t\t\t\t\t\t[fruit]\n"
         "\t\t\t\t\t\t\t\tapple.color = \"red\"\n"
         "\t\t\t\t\t\t\t\tapple.taste.sweet = true\n"
         "\t\t\t\t\t\t\t",
            138},

        "{\"fruit/apple/color\": {\"type\": \"string\", \"value\": \"red\"}, \"fruit/apple/texture/smooth\": "
        "{\"type\": \"bool\", \"value\": \"true\"}}"},
    {"parsing_tables.cpp:303", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\tname = { first = \"Tom\", last = \"Preston-Werner\" }\n"
         "\t\t\t\t\t\t\t\tpoint = { x = 1, y = 2 }\n"
         "\t\t\t\t\t\t\t\tanimal = { type.name = \"pug\" }\n"
         "\t\t\t\t\t\t\t",
            138},

        "{\"name/first\": {\"type\": \"string\", \"value\": \"Tom\"}, \"name/last\": {\"type\": \"string\", \"value\": "
        "\"Preston-Werner\"}, \"point/x\": {\"type\": \"integer\", \"value\": \"1\"}, \"point/y\": {\"type\": "
        "\"integer\", \"value\": \"2\"}, \"animal/type/name\": {\"type\": \"string\", \"value\": \"pug\"}}"},
    {"parsing_tables.cpp:333", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t[product]\n"
         "\t\ttype = { name = \"Nail\" }\n"
         "\t\ttype.edible = false  # INVALID\n"
         "\t",
            74},
        {}},
    {"parsing_tables.cpp:340", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t[product]\n"
         "\t\ttype.name = \"Nail\"\n"
         "\t\ttype = { edible = false }  # INVALID\n"
         "\t",
            74},
        {}},
    {"parsing_tables.cpp:347", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\ttest = { val1 = \"foo\", val2 = [\n"
         "\t\t\t\t\t\t\t\t\t1, 2,\n"
         "\t\t\t\t\t\t\t\t\t3\n"
         "\t\t\t\t\t\t\t\t], val3 = \"bar\" }\n"
         "\t\t\t\t\t\t\t",
            100},

        "{\"test/val1\": {\"type\": \"string\", \"value\": \"foo\"}, \"test/val2/0\": {\"type\": \"integer\", "
        "\"value\": \"1\"}, \"test/val2/1\": {\"type\": \"integer\", \"value\": \"2\"}, \"test/val2/2\": {\"type\": "
        "\"integer\", \"value\": \"3\"}, \"test/val3\": {\"type\": \"string\", \"value\": \"bar\"}}"},
    {"parsing_tables.cpp:370", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\t\t\tname = {\n"
         "\t\t\t\t\t\t\t\t\t\tfirst = \"Tom\",\n"
         "\t\t\t\t\t\t\t\t\t\tlast = \"Preston-Werner\",\n"
         "\t\t\t\t\t\t\t\t\t}\n"
         "\t\t\t\t\t\t\t\t",
            98},

        "{\"name/first\": {\"type\": \"string\", \"value\": \"Tom\"}, \"name/last\": {\"type\": \"string\", \"value\": "
        "\"Preston-Werner\"}}"},
    {"parsing_tables.cpp:404", ExternalCase::Kind::Paths,
        {"\n"
         "\t\t\t\t\t\t\tpoints = [ { x = 1, y = 2, z = 3 },\n"
         "\t\t\t\t\t\t\t\t\t   { x = 7, y = 8, z = 9 },\n"
         "\t\t\t\t\t\t\t\t\t   { x = 2, y = 4, z = 8 } ]\n"
         "\n"
         "\t\t\t\t\t\t\t[[products]]\n"
         "\t\t\t\t\t\t\tname = \"Hammer\"\n"
         "\t\t\t\t\t\t\tsku = 738594937\n"
         "\n"
         "\t\t\t\t\t\t\t[[products]]\n"
         "\n"
         "\t\t\t\t\t\t\t[[products]]\n"
         "\t\t\t\t\t\t\tname = \"Nail\"\n"
         "\t\t\t\t\t\t\tsku = 284758393\n"
         "\n"
         "\t\t\t\t\t\t\tcolor = \"gray\"\n"
         "\n"
         "\t\t\t\t\t\t\t[[fruit]]\n"
         "\t\t\t\t\t\t\t  name = \"apple\"\n"
         "\n"
         "\t\t\t\t\t\t\t  [fruit.physical]  # subtable\n"
         "\t\t\t\t\t\t\t\tcolor = \"red\"\n"
         "\t\t\t\t\t\t\t\tshape = \"round\"\n"
         "\n"
         "\t\t\t\t\t\t\t  [[fruit.variety]]  # nested array of tables\n"
         "\t\t\t\t\t\t\t\tname = \"red delicious\"\n"
         "\n"
         "\t\t\t\t\t\t\t  [[fruit.variety]]\n"
         "\t\t\t\t\t\t\t\tname = \"granny smith\"\n"
         "\n"
         "\t\t\t\t\t\t\t[[fruit]]\n"
         "\t\t\t\t\t\t\t  name = \"banana\"\n"
         "\n"
         "\t\t\t\t\t\t\t  [[fruit.variety]]\n"
         "\t\t\t\t\t\t\t\tname = \"plantain\"\n"
         "\n"
         "\t\t\t\t\t\t\t",
            670},

        "{\"points/0/x\": {\"type\": \"integer\", \"value\": \"1\"}, \"points/0/y\": {\"type\": \"integer\", "
        "\"value\": \"2\"}, \"points/0/z\": {\"type\": \"integer\", \"value\": \"3\"}, \"points/1/x\": {\"type\": "
        "\"integer\", \"value\": \"7\"}, \"points/1/y\": {\"type\": \"integer\", \"value\": \"8\"}, \"points/1/z\": "
        "{\"type\": \"integer\", \"value\": \"9\"}, \"points/2/x\": {\"type\": \"integer\", \"value\": \"2\"}, "
        "\"points/2/y\": {\"type\": \"integer\", \"value\": \"4\"}, \"points/2/z\": {\"type\": \"integer\", \"value\": "
        "\"8\"}, \"products/0/name\": {\"type\": \"string\", \"value\": \"Hammer\"}, \"products/0/sku\": {\"type\": "
        "\"integer\", \"value\": \"738594937\"}, \"products/1\": {}, \"products/2/name\": {\"type\": \"string\", "
        "\"value\": \"Nail\"}, \"products/2/sku\": {\"type\": \"integer\", \"value\": \"284758393\"}, "
        "\"products/2/color\": {\"type\": \"string\", \"value\": \"gray\"}, \"fruit/0/name\": {\"type\": \"string\", "
        "\"value\": \"apple\"}, \"fruit/0/physical/color\": {\"type\": \"string\", \"value\": \"red\"}, "
        "\"fruit/0/physical/shape\": {\"type\": \"string\", \"value\": \"round\"}, \"fruit/0/variety/0/name\": "
        "{\"type\": \"string\", \"value\": \"red delicious\"}, \"fruit/0/variety/1/name\": {\"type\": \"string\", "
        "\"value\": \"granny smith\"}, \"fruit/1/name\": {\"type\": \"string\", \"value\": \"banana\"}, "
        "\"fruit/1/variety/0/name\": {\"type\": \"string\", \"value\": \"plantain\"}}"},
    {"parsing_tables.cpp:509", ExternalCase::Kind::Rejected,
        {"\n"
         "# INVALID TOML DOC\n"
         "[fruit.physical]  # subtable, but to which parent element should it belong?\n"
         "  color = \"red\"\n"
         "  shape = \"round\"\n"
         "\n"
         "[[fruit]]  # parser must throw an error upon discovering that \"fruit\" is\n"
         "           # an array rather than a table\n"
         "  name = \"apple\"\n",
            263},
        {}},
    {"parsing_tables.cpp:520", ExternalCase::Kind::Rejected,
        {"\n"
         "# INVALID TOML DOC\n"
         "fruit = []\n"
         "\n"
         "[[fruit]] # Not allowed\n",
            56},
        {}},
    {"parsing_tables.cpp:527", ExternalCase::Kind::Rejected,
        {"\n"
         "# INVALID TOML DOC\n"
         "[[fruit]]\n"
         "  name = \"apple\"\n"
         "\n"
         "  [[fruit.variety]]\n"
         "    name = \"red delicious\"\n"
         "\n"
         "  # INVALID: This table conflicts with the previous array of tables\n"
         "  [fruit.variety]\n"
         "    name = \"granny smith\"\n",
            208},
        {}},
    {"parsing_tables.cpp:540", ExternalCase::Kind::Rejected,
        {"\n"
         "# INVALID TOML DOC\n"
         "[[fruit]]\n"
         "  name = \"apple\"\n"
         "\n"
         "  [fruit.physical]\n"
         "    color = \"red\"\n"
         "    shape = \"round\"\n"
         "\n"
         "  # INVALID: This array of tables conflicts with the previous table\n"
         "  [[fruit.physical]]\n"
         "    color = \"green\"\n",
            215},
        {}},
    {"parsing_tables.cpp:557", ExternalCase::Kind::Accepted,
        {"\n"
         "[a.b]\n"
         "c = \"10.0.0.1\"\n"
         "d = \"frontend\"\n"
         "e = { f.g = 79.5, h = 72.0 }\n"
         "\t\t\t\t\t\t\t",
            73},
        {}},
    {"user_feedback.cpp:85", ExternalCase::Kind::Rejected, {"#\361c", 3}, {}},
    {"user_feedback.cpp:86", ExternalCase::Kind::Rejected, {"1= 0x6cA#+\361", 11}, {}},
    {"user_feedback.cpp:87", ExternalCase::Kind::Rejected, {"p=06:06:06#\013\377", 13}, {}},
    {"user_feedback.cpp:88", ExternalCase::Kind::Rejected,
        {"''''d' 't' '+o\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\r"
         "\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014"
         "\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014op1\014\014\014\014\014"
         "\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014"
         "\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014\014' 'ml'\n"
         "\n"
         "%\207",
            143},
        {}},
    {"user_feedback.cpp:105", ExternalCase::Kind::Accepted, {"array=[\"v1\", \"v2\", \"v3\"]", 24}, {}},
    {"user_feedback.cpp:146", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\ta = { \"key\" = 1 } # inline table\n"
         "\t\t\tb = []            # array value\n"
         "\t\t\t[[c]]             # array-of-tables with a single, empty table element\n"
         "\t\t",
            148},
        {}},
    {"user_feedback.cpp:165", ExternalCase::Kind::Rejected,
        {"fl =[ [[[[[[[[[[[[[[[6\200\206\000\000\000-6\237 \000", 32}, {}},
    {"user_feedback.cpp:175", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t\t[a.b.c.d]\n"
         "\t\t\t  u = 6\n"
         "\t\t\t[a]\n"
         "\t\t\t  b.t = 8\n"
         "\t\t\t[a.b] # should cause redefinition error here\n"
         "\t\t\t  u = 0\n"
         "\t\t",
            106},
        {}},
    {"user_feedback.cpp:186", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t\t[a]\n"
         "\t\t\t  b.t = 8\n"
         "\t\t\t[a.b] # should cause redefinition error here\n"
         "\t\t\t  u = 0\n"
         "\t\t",
            82},
        {}},
    {"user_feedback.cpp:198", ExternalCase::Kind::Document, {"val = \"\\u0800\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u0800\"}}"},
    {"user_feedback.cpp:199", ExternalCase::Kind::Document, {"val = \"\\u7840\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u7840\"}}"},
    {"user_feedback.cpp:200", ExternalCase::Kind::Document, {"val = \"\\uAA23\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\uaa23\"}}"},
    {"user_feedback.cpp:201", ExternalCase::Kind::Document, {"val = \"\\uA928\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\ua928\"}}"},
    {"user_feedback.cpp:202", ExternalCase::Kind::Document, {"val = \"\\u9CBF\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u9cbf\"}}"},
    {"user_feedback.cpp:203", ExternalCase::Kind::Document, {"val = \"\\u2247\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u2247\"}}"},
    {"user_feedback.cpp:204", ExternalCase::Kind::Document, {"val = \"\\u13D9\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u13d9\"}}"},
    {"user_feedback.cpp:205", ExternalCase::Kind::Document, {"val = \"\\u69FC\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u69fc\"}}"},
    {"user_feedback.cpp:206", ExternalCase::Kind::Document, {"val = \"\\u8DE5\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u8de5\"}}"},
    {"user_feedback.cpp:207", ExternalCase::Kind::Document, {"val = \"\\u699C\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u699c\"}}"},
    {"user_feedback.cpp:208", ExternalCase::Kind::Document, {"val = \"\\u8CD4\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u8cd4\"}}"},
    {"user_feedback.cpp:209", ExternalCase::Kind::Document, {"val = \"\\u4ED4\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u4ed4\"}}"},
    {"user_feedback.cpp:210", ExternalCase::Kind::Document, {"val = \"\\u2597\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u2597\"}}"},
    {"user_feedback.cpp:215", ExternalCase::Kind::Document, {"val = 12:34:56.11122233345678", 29},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"12:34:56.111222333\"}}"},
    {"user_feedback.cpp:227", ExternalCase::Kind::Rejected, {"\014", 1}, {}},
    {"user_feedback.cpp:228", ExternalCase::Kind::Rejected, {"\013", 1}, {}},
    {"user_feedback.cpp:229", ExternalCase::Kind::Accepted, {" ", 1}, {}},
    {"user_feedback.cpp:230", ExternalCase::Kind::Accepted, {"\t", 1}, {}},
    {"user_feedback.cpp:231", ExternalCase::Kind::Accepted, {"\n", 1}, {}},
    {"user_feedback.cpp:236", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t\thex = 0x\n"
         "\t\t\toct = 0o\n"
         "\t\t\tbin = 0b\n"
         "\t\t",
            39},
        {}},
    {"user_feedback.cpp:245", ExternalCase::Kind::Document, {"val = 0400-01-01 00:00:00", 25},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"0400-01-01T00:00:00\"}}"},
    {"user_feedback.cpp:246", ExternalCase::Kind::Document, {"val = 0400-01-01         ", 25},

        "{\"val\": {\"type\": \"date-local\", \"value\": \"0400-01-01\"}}"},
    {"user_feedback.cpp:247", ExternalCase::Kind::Document, {"val = 0400-01-01T00:00:00", 25},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"0400-01-01T00:00:00\"}}"},
    {"user_feedback.cpp:248", ExternalCase::Kind::Document, {"val = 1000-01-01 00:00:00", 25},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1000-01-01T00:00:00\"}}"},
    {"user_feedback.cpp:253", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t\ta={}\n"
         "\t\t\t[a.b]\n"
         "\t\t",
            20},
        {}},
    {"user_feedback.cpp:261", ExternalCase::Kind::Rejected, {"#\r", 2}, {}},
    {"user_feedback.cpp:267", ExternalCase::Kind::Rejected,
        {"val = 0b11111111_11111111_11111111_11111111_11111111_11111111_11111111_11111111", 79}, {}},
    {"user_feedback.cpp:271", ExternalCase::Kind::Rejected,
        {"val = 0b10000000_00000000_00000000_00000000_00000000_00000000_00000000_00000000", 79}, {}},
    {"user_feedback.cpp:276", ExternalCase::Kind::Document,
        {"val = 0b01111111_11111111_11111111_11111111_11111111_11111111_11111111_11111111", 79},

        "{\"val\": {\"type\": \"integer\", \"value\": \"9223372036854775807\"}}"},
    {"user_feedback.cpp:281", ExternalCase::Kind::Rejected, {" val = 0o1777777777777777777777", 31}, {}},
    {"user_feedback.cpp:282", ExternalCase::Kind::Rejected, {" val = 0o1000000000000000000000", 31}, {}},
    {"user_feedback.cpp:283", ExternalCase::Kind::Document, {"val =       0o0777777777777777777777", 36},

        "{\"val\": {\"type\": \"integer\", \"value\": \"9223372036854775807\"}}"},
    {"user_feedback.cpp:286", ExternalCase::Kind::Rejected, {" val =  100000000000000000000", 29}, {}},
    {"user_feedback.cpp:287", ExternalCase::Kind::Rejected, {" val =   18446744073709551615", 29}, {}},
    {"user_feedback.cpp:288", ExternalCase::Kind::Rejected, {" val =   10000000000000000000", 29}, {}},
    {"user_feedback.cpp:289", ExternalCase::Kind::Rejected, {" val =    9999999999999999999", 29}, {}},
    {"user_feedback.cpp:290", ExternalCase::Kind::Rejected, {" val =    9223372036854775808", 29}, {}},
    {"user_feedback.cpp:291", ExternalCase::Kind::Document, {"val =          9223372036854775807", 34},

        "{\"val\": {\"type\": \"integer\", \"value\": \"9223372036854775807\"}}"},
    {"user_feedback.cpp:292", ExternalCase::Kind::Document, {"val =          1000000000000000000", 34},

        "{\"val\": {\"type\": \"integer\", \"value\": \"1000000000000000000\"}}"},
    {"user_feedback.cpp:293", ExternalCase::Kind::Document, {"val =         -1000000000000000000", 34},

        "{\"val\": {\"type\": \"integer\", \"value\": \"-1000000000000000000\"}}"},
    {"user_feedback.cpp:294", ExternalCase::Kind::Document, {"val =         -9223372036854775808", 34},

        "{\"val\": {\"type\": \"integer\", \"value\": \"-9223372036854775808\"}}"},
    {"user_feedback.cpp:295", ExternalCase::Kind::Rejected, {" val =   -9223372036854775809", 29}, {}},
    {"user_feedback.cpp:296", ExternalCase::Kind::Rejected, {" val =  -10000000000000000000", 29}, {}},
    {"user_feedback.cpp:297", ExternalCase::Kind::Rejected, {" val =  -18446744073709551615", 29}, {}},
    {"user_feedback.cpp:298", ExternalCase::Kind::Rejected, {" val = -100000000000000000000", 29}, {}},
    {"user_feedback.cpp:301", ExternalCase::Kind::Rejected, {" val = 0xFFFFFFFFFFFFFFFF", 25}, {}},
    {"user_feedback.cpp:302", ExternalCase::Kind::Rejected, {" val = 0x8000000000000000", 25}, {}},
    {"user_feedback.cpp:303", ExternalCase::Kind::Document, {"val =       0x7FFFFFFFFFFFFFFF", 30},

        "{\"val\": {\"type\": \"integer\", \"value\": \"9223372036854775807\"}}"},
    {"user_feedback.cpp:308", ExternalCase::Kind::Accepted, {"0=0", 3}, {}},
    {"user_feedback.cpp:309", ExternalCase::Kind::Accepted, {"1=1", 3}, {}},
    {"user_feedback.cpp:310", ExternalCase::Kind::Accepted, {"2=2", 3}, {}},
    {"user_feedback.cpp:312", ExternalCase::Kind::Accepted,
        {"0=0\n"
         "1=1\n"
         "2=2\n",
            12},
        {}},
    {"user_feedback.cpp:317", ExternalCase::Kind::Rejected,
        {"0=0\n"
         "\342\200\200\342\200\200\n"
         "1=1\n"
         "2=2\n",
            19},
        {}},
    {"user_feedback.cpp:332", ExternalCase::Kind::Accepted,
        {"[shaders.room_darker]\n"
         "file = \"room_darker.frag\"\n"
         "args = { n = \"integer\", ambientLightLevel = \"float\" }",
            101},
        {}},
    {"user_feedback.cpp:356", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t\ta = [{ b = 1 }]\n"
         "\t\t\t[a.c]\n"
         "\t\t\tfoo = 1\n"
         "\t\t",
            42},
        {}},
    {"user_feedback.cpp:362", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\t[[a]]\n"
         "\t\t\tb = 1\n"
         "\n"
         "\t\t\t[a.c]\n"
         "\t\t\tfoo = 1\n"
         "\t\t",
            42},
        {}},
    {"user_feedback.cpp:373", ExternalCase::Kind::Rejected,
        {"\n"
         "\t\t\t[a]\n"
         "\t\t\tb = [c\"]\n"
         "\t\t",
            22},
        {}},
    {"user_feedback.cpp:381", ExternalCase::Kind::Document, {"val = 0.848213", 14},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.848213\"}}"},
    {"user_feedback.cpp:382", ExternalCase::Kind::Document, {"val = 6.9342", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"6.9342\"}}"},
    {"user_feedback.cpp:383", ExternalCase::Kind::Document, {"val = -995.9214", 15},

        "{\"val\": {\"type\": \"float\", \"value\": \"-995.9214\"}}"},
    {"user_feedback.cpp:388", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\t[[a.b]]\n"
         "\t\t\tx = 1\n"
         "\n"
         "\t\t\t[a]\n"
         "\t\t\ty = 2\n"
         "\t\t",
            40},
        {}},
    {"user_feedback.cpp:407", ExternalCase::Kind::Accepted, {"val = 2\n", 8}, {}},
    {"user_feedback.cpp:418", ExternalCase::Kind::Accepted, {"  a      = \"x\\ty\"", 17}, {}},
    {"user_feedback.cpp:419", ExternalCase::Kind::Accepted, {"\"a\"    = \"x\\ty\"", 15}, {}},
    {"user_feedback.cpp:420", ExternalCase::Kind::Accepted, {"\"a\tb\" = \"x\\ty\"", 14}, {}},
    {"user_feedback.cpp:421", ExternalCase::Kind::Rejected,
        {"\"a\n"
         "b\" = \"x\\ty\"",
            14},
        {}},
    {"user_feedback.cpp:434", ExternalCase::Kind::Accepted,
        {"\n"
         "\t\t\t\t\t\t\t\t\"a\"    = \"x\\ty\"\n"
         "\t\t\t\t\t\t\t\t\"a\\tb\" = \"x\\ty\"\n"
         "\t\t\t\t\t\t\t\t\"a\\nb\" = \"x\\ty\"\n"
         "\t\t\t\t\t\t\t\t",
            81},
        {}},
    {"user_feedback.cpp:170", ExternalCase::Kind::Rejected,
        {"fl =[ "
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
         "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[",
            2048},
        {}},
};

auto tomlplusplus() -> Slice<const ExternalCase>
{
    return TOMLPLUSPLUS;
}

}  // namespace ib::toml_parser::testdata
