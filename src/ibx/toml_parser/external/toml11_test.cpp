// Copyright (c) 2017 Toru Niina
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: the inputs of toml11's tests with the results they expect, taken out of its C++ test sources.
// See docs/THIRD_PARTY.md.

#include "toml_parser/external.hpp"

// left out: cases of the extensions of toml11 (null, hexadecimal floats, suffixes of numbers), and
// cases that TOML 1.0 rejects and TOML 1.1 accepts (trailing commas and line breaks in inline tables)

namespace ib::toml_parser::testdata
{

static constexpr ExternalCase TOML11[] = {
    {"test_literal.cpp:13", ExternalCase::Kind::Paths, {"val = true", 10},

        "{\"val\": {\"type\": \"bool\", \"value\": \"true\"}}"},
    {"test_literal.cpp:14", ExternalCase::Kind::Paths, {"val = false", 11},

        "{\"val\": {\"type\": \"bool\", \"value\": \"false\"}}"},
    {"test_literal.cpp:22", ExternalCase::Kind::Paths, {"val = 123_456", 13},

        "{\"val\": {\"type\": \"integer\", \"value\": \"123456\"}}"},
    {"test_literal.cpp:23", ExternalCase::Kind::Paths, {"val = 0b0010", 12},

        "{\"val\": {\"type\": \"integer\", \"value\": \"2\"}}"},
    {"test_literal.cpp:24", ExternalCase::Kind::Paths, {"val = 0xDEADBEEF", 16},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"test_literal.cpp:34", ExternalCase::Kind::Paths, {"val = 3.1415", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"3.1415\"}}"},
    {"test_literal.cpp:35", ExternalCase::Kind::Paths, {"val = 6.02e+23", 14},

        "{\"val\": {\"type\": \"float\", \"value\": \"6.02e+23\"}}"},
    {"test_literal.cpp:43", ExternalCase::Kind::Paths, {"val = \"foo\"", 11},

        "{\"val\": {\"type\": \"string\", \"value\": \"foo\"}}"},
    {"test_literal.cpp:44", ExternalCase::Kind::Paths, {"val = 'foo'", 11},

        "{\"val\": {\"type\": \"string\", \"value\": \"foo\"}}"},
    {"test_literal.cpp:45", ExternalCase::Kind::Paths, {"val = \"\"\"foo\"\"\"", 15},

        "{\"val\": {\"type\": \"string\", \"value\": \"foo\"}}"},
    {"test_literal.cpp:46", ExternalCase::Kind::Paths, {"val = '''foo'''", 15},

        "{\"val\": {\"type\": \"string\", \"value\": \"foo\"}}"},
    {"test_literal.cpp:59", ExternalCase::Kind::Paths, {"val = [1,2,3]", 13},

        "{\"val/0\": {\"type\": \"integer\", \"value\": \"1\"}, \"val/1\": {\"type\": \"integer\", \"value\": \"2\"}, "
        "\"val/2\": {\"type\": \"integer\", \"value\": \"3\"}}"},
    {"test_literal.cpp:67", ExternalCase::Kind::Paths, {"val = [1,]", 10},

        "{\"val/0\": {\"type\": \"integer\", \"value\": \"1\"}}"},
    {"test_literal.cpp:73", ExternalCase::Kind::Paths, {"val = [[1,]]", 12},

        "{\"val/0/0\": {\"type\": \"integer\", \"value\": \"1\"}}"},
    {"test_literal.cpp:80", ExternalCase::Kind::Paths, {"val = [[1],]", 12},

        "{\"val/0/0\": {\"type\": \"integer\", \"value\": \"1\"}}"},
    {"test_literal.cpp:88", ExternalCase::Kind::Paths, {"val = {a = 42}", 14},

        "{\"val/a\": {\"type\": \"integer\", \"value\": \"42\"}}"},
    {"test_literal.cpp:95", ExternalCase::Kind::Paths, {"val = 1979-05-27", 16},

        "{\"val\": {\"type\": \"date-local\", \"value\": \"1979-05-27\"}}"},
    {"test_literal.cpp:101", ExternalCase::Kind::Paths, {"val = 12:00:00", 14},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"12:00:00\"}}"},
    {"test_literal.cpp:107", ExternalCase::Kind::Paths, {"val = 1979-05-27T07:32:00", 25},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1979-05-27T07:32:00\"}}"},
    {"test_literal.cpp:114", ExternalCase::Kind::Paths, {"val = 1979-05-27T07:32:00Z", 26},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00Z\"}}"},
    {"test_parse_array.cpp:22", ExternalCase::Kind::Document, {"val = []", 8},

        "{\"val\": []}"},
    {"test_parse_array.cpp:23", ExternalCase::Kind::Document, {"val = [1]", 9},

        "{\"val\": [{\"type\": \"integer\", \"value\": \"1\"}]}"},
    {"test_parse_array.cpp:24", ExternalCase::Kind::Document, {"val = [1, 2]", 12},

        "{\"val\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}]}"},
    {"test_parse_array.cpp:25", ExternalCase::Kind::Document, {"val = [1, 2, ]", 14},

        "{\"val\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}]}"},
    {"test_parse_array.cpp:27", ExternalCase::Kind::Document,
        {"val = [\n"
         "  1,\n"
         "  2,\n"
         "]",
            19},

        "{\"val\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}]}"},
    {"test_parse_array.cpp:28", ExternalCase::Kind::Document,
        {"val = [\n"
         "  1,\n"
         "  2,\n"
         "  ]",
            21},

        "{\"val\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}]}"},
    {"test_parse_array.cpp:29", ExternalCase::Kind::Document,
        {"val = [\n"
         "\t1,\n"
         "\t2,\n"
         "]",
            17},

        "{\"val\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}]}"},
    {"test_parse_array.cpp:30", ExternalCase::Kind::Document,
        {"val = [\n"
         "\t1,\n"
         "\t2,\n"
         "\t]",
            18},

        "{\"val\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}]}"},
    {"test_parse_array.cpp:33", ExternalCase::Kind::Document,
        {"val = [\n"
         "    1, # comment 1\n"
         "    2, # comment 2\n"
         "# comment 3\n"
         "  # comment 4\n"
         "# comment 5\n"
         "]",
            85},

        "{\"val\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}]}"},
    {"test_parse_array.cpp:46", ExternalCase::Kind::Document,
        {"val = [\n"
         "    1, # comment 1\n"
         "    2, # comment 2\n"
         "# comment 3\n"
         "  # comment 4\n"
         "# comment 5\n"
         "  ]",
            87},

        "{\"val\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}]}"},
    {"test_parse_array.cpp:59", ExternalCase::Kind::Document,
        {"val = [1 # comment 1\n"
         ", 2 # comment 2\n"
         "# comment 3\n"
         ", # comment 4\n"
         "# comment 5 (free comment)\n"
         "]",
            91},

        "{\"val\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}]}"},
    {"test_parse_array.cpp:71", ExternalCase::Kind::Document,
        {"val = [1 # comment 1\n"
         ", # comment 2\n"
         "# comment 3\n"
         "# ditto\n"
         "\n"
         "# comment 4\n"
         "2 # comment 5\n"
         "# comment 6\n"
         ", 3\n"
         "# comment 7\n"
         "]",
            111},

        "{\"val\": [{\"type\": \"integer\", \"value\": \"1\"}, {\"type\": \"integer\", \"value\": \"2\"}, {\"type\": "
        "\"integer\", \"value\": \"3\"}]}"},
    {"test_parse_array.cpp:94", ExternalCase::Kind::Rejected, {"val = [ 1, hoge ]", 17}, {}},
    {"test_parse_array.cpp:106", ExternalCase::Kind::Rejected, {"val = [ 1, 2", 12}, {}},
    {"test_parse_array.cpp:119", ExternalCase::Kind::Rejected, {"val = [", 7}, {}},
    {"test_parse_array.cpp:132", ExternalCase::Kind::Rejected,
        {"val = [ 1, 2, 3\n"
         " a = b",
            22},
        {}},
    {"test_parse_boolean.cpp:40", ExternalCase::Kind::Rejected, {"val = True", 10}, {}},
    {"test_parse_boolean.cpp:41", ExternalCase::Kind::Rejected, {"val = TRUE", 10}, {}},
    {"test_parse_boolean.cpp:42", ExternalCase::Kind::Rejected, {"val = False", 11}, {}},
    {"test_parse_boolean.cpp:43", ExternalCase::Kind::Rejected, {"val = FALSE", 11}, {}},
    {"test_parse_datetime.cpp:32", ExternalCase::Kind::Document, {"val = 1979-05-27T07:32:00-07:00", 31},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00-07:00\"}}"},
    {"test_parse_datetime.cpp:43", ExternalCase::Kind::Document, {"val = 1979-05-27T07:32:00.999999-07:00", 38},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00.999999-07:00\"}}"},
    {"test_parse_datetime.cpp:56", ExternalCase::Kind::Document, {"val = 1979-05-27 07:32:00Z", 26},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00Z\"}}"},
    {"test_parse_datetime.cpp:67", ExternalCase::Kind::Document, {"val = 1979-05-27 07:32:00-07:00", 31},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00-07:00\"}}"},
    {"test_parse_datetime.cpp:78", ExternalCase::Kind::Document, {"val = 1979-05-27 07:32:00.999999-07:00", 38},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00.999999-07:00\"}}"},
    {"test_parse_datetime.cpp:94", ExternalCase::Kind::Document, {"val = 1979-05-27T07:32Z", 23},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00Z\"}}"},
    {"test_parse_datetime.cpp:139", ExternalCase::Kind::Document, {"val = 1979-05-27 07:32Z", 23},

        "{\"val\": {\"type\": \"datetime\", \"value\": \"1979-05-27T07:32:00Z\"}}"},
    {"test_parse_datetime.cpp:202", ExternalCase::Kind::Document, {"val = 1979-05-27T07:32:00.9999", 30},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1979-05-27T07:32:00.9999\"}}"},
    {"test_parse_datetime.cpp:207", ExternalCase::Kind::Document, {"val = 1979-05-27 07:32:00", 25},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1979-05-27T07:32:00\"}}"},
    {"test_parse_datetime.cpp:211", ExternalCase::Kind::Document, {"val = 1979-05-27 07:32:00.9999", 30},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1979-05-27T07:32:00.9999\"}}"},
    {"test_parse_datetime.cpp:221", ExternalCase::Kind::Document, {"val = 1979-05-27T07:32", 22},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1979-05-27T07:32:00\"}}"},
    {"test_parse_datetime.cpp:234", ExternalCase::Kind::Document, {"val = 1979-05-27 07:32", 22},

        "{\"val\": {\"type\": \"datetime-local\", \"value\": \"1979-05-27T07:32:00\"}}"},
    {"test_parse_datetime.cpp:254", ExternalCase::Kind::Document, {"val = 0979-12-27", 16},

        "{\"val\": {\"type\": \"date-local\", \"value\": \"0979-12-27\"}}"},
    {"test_parse_datetime.cpp:256", ExternalCase::Kind::Rejected, {"val = 1979-00-27", 16}, {}},
    {"test_parse_datetime.cpp:257", ExternalCase::Kind::Rejected, {"val = 1979-13-27", 16}, {}},
    {"test_parse_datetime.cpp:258", ExternalCase::Kind::Rejected, {"val = 1979-05-00", 16}, {}},
    {"test_parse_datetime.cpp:259", ExternalCase::Kind::Rejected, {"val = 1979-05-32", 16}, {}},
    {"test_parse_datetime.cpp:261", ExternalCase::Kind::Rejected, {"val = 1979-05-2", 15}, {}},
    {"test_parse_datetime.cpp:262", ExternalCase::Kind::Rejected, {"val = 1979-5-02", 15}, {}},
    {"test_parse_datetime.cpp:263", ExternalCase::Kind::Rejected, {"val = 1979-5-2", 14}, {}},
    {"test_parse_datetime.cpp:264", ExternalCase::Kind::Rejected, {"val = 979-5-2", 13}, {}},
    {"test_parse_datetime.cpp:265", ExternalCase::Kind::Rejected, {"val = 12345-05-27", 17}, {}},
    {"test_parse_datetime.cpp:280", ExternalCase::Kind::Document, {"val = 01:02:03", 14},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"01:02:03\"}}"},
    {"test_parse_datetime.cpp:281", ExternalCase::Kind::Document, {"val = 01:23:45", 14},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"01:23:45\"}}"},
    {"test_parse_datetime.cpp:282", ExternalCase::Kind::Document, {"val = 01:23:45.1", 16},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"01:23:45.1\"}}"},
    {"test_parse_datetime.cpp:283", ExternalCase::Kind::Document, {"val = 01:23:45.12", 17},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"01:23:45.12\"}}"},
    {"test_parse_datetime.cpp:284", ExternalCase::Kind::Document, {"val = 01:23:45.123", 18},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"01:23:45.123\"}}"},
    {"test_parse_datetime.cpp:285", ExternalCase::Kind::Document, {"val = 01:23:45.1234", 19},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"01:23:45.1234\"}}"},
    {"test_parse_datetime.cpp:286", ExternalCase::Kind::Document, {"val = 01:23:45.1234567", 22},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"01:23:45.1234567\"}}"},
    {"test_parse_datetime.cpp:287", ExternalCase::Kind::Document, {"val = 01:23:45.123456789", 24},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"01:23:45.123456789\"}}"},
    {"test_parse_datetime.cpp:296", ExternalCase::Kind::Document, {"val = 01:23", 11},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"01:23:00\"}}"},
    {"test_parse_datetime.cpp:297", ExternalCase::Kind::Document, {"val = 01:02", 11},

        "{\"val\": {\"type\": \"time-local\", \"value\": \"01:02:00\"}}"},
    {"test_parse_floating.cpp:20", ExternalCase::Kind::Document, {"val = 1.0", 9},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.0\"}}"},
    {"test_parse_floating.cpp:21", ExternalCase::Kind::Document, {"val = 0.1", 9},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.1\"}}"},
    {"test_parse_floating.cpp:22", ExternalCase::Kind::Document, {"val = 0.001", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.001\"}}"},
    {"test_parse_floating.cpp:23", ExternalCase::Kind::Document, {"val = 0.100", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.1\"}}"},
    {"test_parse_floating.cpp:24", ExternalCase::Kind::Document, {"val = +3.14", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"3.14\"}}"},
    {"test_parse_floating.cpp:25", ExternalCase::Kind::Document, {"val = -3.14", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"-3.14\"}}"},
    {"test_parse_floating.cpp:26", ExternalCase::Kind::Document, {"val = 3.1415_9265_3589", 22},

        "{\"val\": {\"type\": \"float\", \"value\": \"3.141592653589\"}}"},
    {"test_parse_floating.cpp:27", ExternalCase::Kind::Document, {"val = +3.1415_9265_3589", 23},

        "{\"val\": {\"type\": \"float\", \"value\": \"3.141592653589\"}}"},
    {"test_parse_floating.cpp:28", ExternalCase::Kind::Document, {"val = -3.1415_9265_3589", 23},

        "{\"val\": {\"type\": \"float\", \"value\": \"-3.141592653589\"}}"},
    {"test_parse_floating.cpp:29", ExternalCase::Kind::Document, {"val = 123_456.789", 17},

        "{\"val\": {\"type\": \"float\", \"value\": \"123456.789\"}}"},
    {"test_parse_floating.cpp:30", ExternalCase::Kind::Document, {"val = +123_456.789", 18},

        "{\"val\": {\"type\": \"float\", \"value\": \"123456.789\"}}"},
    {"test_parse_floating.cpp:31", ExternalCase::Kind::Document, {"val = -123_456.789", 18},

        "{\"val\": {\"type\": \"float\", \"value\": \"-123456.789\"}}"},
    {"test_parse_floating.cpp:32", ExternalCase::Kind::Document, {"val = +0.0", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.0\"}}"},
    {"test_parse_floating.cpp:33", ExternalCase::Kind::Document, {"val = -0.0", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"-0.0\"}}"},
    {"test_parse_floating.cpp:47", ExternalCase::Kind::Document, {"val = 1e10", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"test_parse_floating.cpp:48", ExternalCase::Kind::Document, {"val = 1e+10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"test_parse_floating.cpp:49", ExternalCase::Kind::Document, {"val = 1e-10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"1e-10\"}}"},
    {"test_parse_floating.cpp:50", ExternalCase::Kind::Document, {"val = +1e10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"test_parse_floating.cpp:51", ExternalCase::Kind::Document, {"val = +1e+10", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"test_parse_floating.cpp:52", ExternalCase::Kind::Document, {"val = +1e-10", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"1e-10\"}}"},
    {"test_parse_floating.cpp:53", ExternalCase::Kind::Document, {"val = -1e10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"-10000000000.0\"}}"},
    {"test_parse_floating.cpp:54", ExternalCase::Kind::Document, {"val = -1e+10", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"-10000000000.0\"}}"},
    {"test_parse_floating.cpp:55", ExternalCase::Kind::Document, {"val = -1e-10", 12},

        "{\"val\": {\"type\": \"float\", \"value\": \"-1e-10\"}}"},
    {"test_parse_floating.cpp:56", ExternalCase::Kind::Document, {"val = 123e-10", 13},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.23e-08\"}}"},
    {"test_parse_floating.cpp:57", ExternalCase::Kind::Document, {"val = 1E10", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"test_parse_floating.cpp:58", ExternalCase::Kind::Document, {"val = 1E+10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"10000000000.0\"}}"},
    {"test_parse_floating.cpp:59", ExternalCase::Kind::Document, {"val = 1E-10", 11},

        "{\"val\": {\"type\": \"float\", \"value\": \"1e-10\"}}"},
    {"test_parse_floating.cpp:60", ExternalCase::Kind::Document, {"val = 123E-10", 13},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.23e-08\"}}"},
    {"test_parse_floating.cpp:61", ExternalCase::Kind::Document, {"val = 1_2_3E-10", 15},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.23e-08\"}}"},
    {"test_parse_floating.cpp:62", ExternalCase::Kind::Document, {"val = 1_2_3E-1_0", 16},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.23e-08\"}}"},
    {"test_parse_floating.cpp:63", ExternalCase::Kind::Document, {"val = +0e0", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"0.0\"}}"},
    {"test_parse_floating.cpp:64", ExternalCase::Kind::Document, {"val = -0e0", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"-0.0\"}}"},
    {"test_parse_floating.cpp:78", ExternalCase::Kind::Document, {"val = 6.02e23", 13},

        "{\"val\": {\"type\": \"float\", \"value\": \"6.02e+23\"}}"},
    {"test_parse_floating.cpp:80", ExternalCase::Kind::Document, {"val = 1.112_650_06e-17", 22},

        "{\"val\": {\"type\": \"float\", \"value\": \"1.11265006e-17\"}}"},
    {"test_parse_floating.cpp:88", ExternalCase::Kind::Document, {"val = inf", 9},

        "{\"val\": {\"type\": \"float\", \"value\": \"inf\"}}"},
    {"test_parse_floating.cpp:98", ExternalCase::Kind::Document, {"val = +inf", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"inf\"}}"},
    {"test_parse_floating.cpp:108", ExternalCase::Kind::Document, {"val = -inf", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"-inf\"}}"},
    {"test_parse_floating.cpp:124", ExternalCase::Kind::Document, {"val = nan", 9},

        "{\"val\": {\"type\": \"float\", \"value\": \"nan\"}}"},
    {"test_parse_floating.cpp:133", ExternalCase::Kind::Document, {"val = +nan", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"nan\"}}"},
    {"test_parse_floating.cpp:142", ExternalCase::Kind::Document, {"val = -nan", 10},

        "{\"val\": {\"type\": \"float\", \"value\": \"nan\"}}"},
    {"test_parse_inline_table.cpp:23", ExternalCase::Kind::Document, {"val = {}", 8},

        "{\"val\": {}}"},
    {"test_parse_inline_table.cpp:24", ExternalCase::Kind::Document, {"val = {a = 1}", 13},

        "{\"val\": {\"a\": {\"type\": \"integer\", \"value\": \"1\"}}}"},
    {"test_parse_inline_table.cpp:25", ExternalCase::Kind::Document, {"val = {a = 1, b = 2}", 20},

        "{\"val\": {\"a\": {\"type\": \"integer\", \"value\": \"1\"}, \"b\": {\"type\": \"integer\", \"value\": "
        "\"2\"}}}"},
    {"test_parse_inline_table.cpp:26", ExternalCase::Kind::Document, {"val = {a.b = 1}", 15},

        "{\"val\": {\"a\": {\"b\": {\"type\": \"integer\", \"value\": \"1\"}}}}"},
    {"test_parse_inline_table.cpp:27", ExternalCase::Kind::Document, {"val = {a.b = 1, a.c = 2}", 24},

        "{\"val\": {\"a\": {\"b\": {\"type\": \"integer\", \"value\": \"1\"}, \"c\": {\"type\": \"integer\", "
        "\"value\": \"2\"}}}}"},
    {"test_parse_inline_table.cpp:34", ExternalCase::Kind::Rejected, {"val = { 1, 2 }", 14}, {}},
    {"test_parse_inline_table.cpp:36", ExternalCase::Kind::Rejected, {"val = { a = 1, b = 2", 20}, {}},
    {"test_parse_inline_table.cpp:37", ExternalCase::Kind::Rejected, {"val = {", 7}, {}},
    {"test_parse_inline_table.cpp:38", ExternalCase::Kind::Rejected,
        {"val = { a = 1, b = 2\n"
         " a = b",
            27},
        {}},
    {"test_parse_inline_table.cpp:39", ExternalCase::Kind::Rejected, {"val = { a.b = 1, a.b.c = 2}", 27}, {}},
    {"test_parse_inline_table.cpp:61", ExternalCase::Kind::Document, {"val = {a = 1,}", 14},

        "{\"val\": {\"a\": {\"type\": \"integer\", \"value\": \"1\"}}}"},
    {"test_parse_inline_table.cpp:62", ExternalCase::Kind::Document, {"val = {a = 1, b = 2,}", 21},

        "{\"val\": {\"a\": {\"type\": \"integer\", \"value\": \"1\"}, \"b\": {\"type\": \"integer\", \"value\": "
        "\"2\"}}}"},
    {"test_parse_inline_table.cpp:111", ExternalCase::Kind::Document,
        {"val = {\n"
         "}",
            9},

        "{\"val\": {}}"},
    {"test_parse_inline_table.cpp:112", ExternalCase::Kind::Document,
        {"val = {\n"
         "a = 1\n"
         "}",
            15},

        "{\"val\": {\"a\": {\"type\": \"integer\", \"value\": \"1\"}}}"},
    {"test_parse_inline_table.cpp:114", ExternalCase::Kind::Document,
        {"val = {\n"
         "  a = 1, \n"
         "  b = 2\n"
         "}",
            27},

        "{\"val\": {\"a\": {\"type\": \"integer\", \"value\": \"1\"}, \"b\": {\"type\": \"integer\", \"value\": "
        "\"2\"}}}"},
    {"test_parse_inline_table.cpp:116", ExternalCase::Kind::Document,
        {"val = {\n"
         "  a.b = 1\n"
         "  }",
            21},

        "{\"val\": {\"a\": {\"b\": {\"type\": \"integer\", \"value\": \"1\"}}}}"},
    {"test_parse_inline_table.cpp:118", ExternalCase::Kind::Document,
        {"val = {a.b = 1,\n"
         "  a.c = 2}",
            26},

        "{\"val\": {\"a\": {\"b\": {\"type\": \"integer\", \"value\": \"1\"}, \"c\": {\"type\": \"integer\", "
        "\"value\": \"2\"}}}}"},
    {"test_parse_inline_table.cpp:120", ExternalCase::Kind::Document,
        {"val = {# this table is empty.\n"
         "}",
            31},

        "{\"val\": {}}"},
    {"test_parse_inline_table.cpp:121", ExternalCase::Kind::Document,
        {"val = {\n"
         "a = 1 # com\n"
         "}",
            21},

        "{\"val\": {\"a\": {\"type\": \"integer\", \"value\": \"1\"}}}"},
    {"test_parse_inline_table.cpp:123", ExternalCase::Kind::Document,
        {"val = {\n"
         "  a = 1, # com-a\n"
         "  b = 2 # com-b\n"
         "}",
            42},

        "{\"val\": {\"a\": {\"type\": \"integer\", \"value\": \"1\"}, \"b\": {\"type\": \"integer\", \"value\": "
        "\"2\"}}}"},
    {"test_parse_inline_table.cpp:124", ExternalCase::Kind::Document,
        {"val = {# com-a-b\n"
         "  a.b = 1\n"
         "  }",
            30},

        "{\"val\": {\"a\": {\"b\": {\"type\": \"integer\", \"value\": \"1\"}}}}"},
    {"test_parse_inline_table.cpp:125", ExternalCase::Kind::Document,
        {"val = {a.b = 1,\n"
         "  a.c = 2 # com-a-c\n"
         "}",
            37},

        "{\"val\": {\"a\": {\"b\": {\"type\": \"integer\", \"value\": \"1\"}, \"c\": {\"type\": \"integer\", "
        "\"value\": \"2\"}}}}"},
    {"test_parse_integer.cpp:21", ExternalCase::Kind::Document, {"val = 0", 7},

        "{\"val\": {\"type\": \"integer\", \"value\": \"0\"}}"},
    {"test_parse_integer.cpp:22", ExternalCase::Kind::Document, {"val = +0", 8},

        "{\"val\": {\"type\": \"integer\", \"value\": \"0\"}}"},
    {"test_parse_integer.cpp:23", ExternalCase::Kind::Document, {"val = -0", 8},

        "{\"val\": {\"type\": \"integer\", \"value\": \"0\"}}"},
    {"test_parse_integer.cpp:24", ExternalCase::Kind::Document, {"val = 1234", 10},

        "{\"val\": {\"type\": \"integer\", \"value\": \"1234\"}}"},
    {"test_parse_integer.cpp:25", ExternalCase::Kind::Document, {"val = +1234", 11},

        "{\"val\": {\"type\": \"integer\", \"value\": \"1234\"}}"},
    {"test_parse_integer.cpp:26", ExternalCase::Kind::Document, {"val = -1234", 11},

        "{\"val\": {\"type\": \"integer\", \"value\": \"-1234\"}}"},
    {"test_parse_integer.cpp:28", ExternalCase::Kind::Document, {"val = 1_2_3_4", 13},

        "{\"val\": {\"type\": \"integer\", \"value\": \"1234\"}}"},
    {"test_parse_integer.cpp:29", ExternalCase::Kind::Document, {"val = +1_2_3_4", 14},

        "{\"val\": {\"type\": \"integer\", \"value\": \"1234\"}}"},
    {"test_parse_integer.cpp:30", ExternalCase::Kind::Document, {"val = -1_2_3_4", 14},

        "{\"val\": {\"type\": \"integer\", \"value\": \"-1234\"}}"},
    {"test_parse_integer.cpp:31", ExternalCase::Kind::Document, {"val = 123_456_789", 17},

        "{\"val\": {\"type\": \"integer\", \"value\": \"123456789\"}}"},
    {"test_parse_integer.cpp:47", ExternalCase::Kind::Document, {"val = 0xdeadbeef", 16},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"test_parse_integer.cpp:48", ExternalCase::Kind::Document, {"val = 0xDEADbeef", 16},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"test_parse_integer.cpp:49", ExternalCase::Kind::Document, {"val = 0xDEAD_BEEF", 17},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"test_parse_integer.cpp:50", ExternalCase::Kind::Document, {"val = 0xdead_beef", 17},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"test_parse_integer.cpp:51", ExternalCase::Kind::Document, {"val = 0xdead_BEEF", 17},

        "{\"val\": {\"type\": \"integer\", \"value\": \"3735928559\"}}"},
    {"test_parse_integer.cpp:52", ExternalCase::Kind::Document, {"val = 0xFF", 10},

        "{\"val\": {\"type\": \"integer\", \"value\": \"255\"}}"},
    {"test_parse_integer.cpp:53", ExternalCase::Kind::Document, {"val = 0x00FF", 12},

        "{\"val\": {\"type\": \"integer\", \"value\": \"255\"}}"},
    {"test_parse_integer.cpp:54", ExternalCase::Kind::Document, {"val = 0x0000FF", 14},

        "{\"val\": {\"type\": \"integer\", \"value\": \"255\"}}"},
    {"test_parse_integer.cpp:55", ExternalCase::Kind::Document, {"val = 0xff", 10},

        "{\"val\": {\"type\": \"integer\", \"value\": \"255\"}}"},
    {"test_parse_integer.cpp:56", ExternalCase::Kind::Document, {"val = 0x00ff", 12},

        "{\"val\": {\"type\": \"integer\", \"value\": \"255\"}}"},
    {"test_parse_integer.cpp:57", ExternalCase::Kind::Document, {"val = 0x0000ff", 14},

        "{\"val\": {\"type\": \"integer\", \"value\": \"255\"}}"},
    {"test_parse_integer.cpp:58", ExternalCase::Kind::Document, {"val = 0x00", 10},

        "{\"val\": {\"type\": \"integer\", \"value\": \"0\"}}"},
    {"test_parse_integer.cpp:59", ExternalCase::Kind::Document, {"val = 0x12345", 13},

        "{\"val\": {\"type\": \"integer\", \"value\": \"74565\"}}"},
    {"test_parse_integer.cpp:73", ExternalCase::Kind::Document, {"val = 0o777", 11},

        "{\"val\": {\"type\": \"integer\", \"value\": \"511\"}}"},
    {"test_parse_integer.cpp:74", ExternalCase::Kind::Document, {"val = 0o7_7_7", 13},

        "{\"val\": {\"type\": \"integer\", \"value\": \"511\"}}"},
    {"test_parse_integer.cpp:75", ExternalCase::Kind::Document, {"val = 0o007", 11},

        "{\"val\": {\"type\": \"integer\", \"value\": \"7\"}}"},
    {"test_parse_integer.cpp:89", ExternalCase::Kind::Document, {"val = 0b10000", 13},

        "{\"val\": {\"type\": \"integer\", \"value\": \"16\"}}"},
    {"test_parse_integer.cpp:90", ExternalCase::Kind::Document, {"val = 0b010000", 14},

        "{\"val\": {\"type\": \"integer\", \"value\": \"16\"}}"},
    {"test_parse_integer.cpp:91", ExternalCase::Kind::Document, {"val = 0b01_00_00", 16},

        "{\"val\": {\"type\": \"integer\", \"value\": \"16\"}}"},
    {"test_parse_integer.cpp:92", ExternalCase::Kind::Document, {"val = 0b111111", 14},

        "{\"val\": {\"type\": \"integer\", \"value\": \"63\"}}"},
    {"test_parse_integer.cpp:94", ExternalCase::Kind::Document,
        {"val = 0b1000_1000_1000_1000_1000_1000_1000_1000_1000_1000_1000_1000_1000_1000_1000", 82},

        "{\"val\": {\"type\": \"integer\", \"value\": \"614891469123651720\"}}"},
    {"test_parse_integer.cpp:97", ExternalCase::Kind::Document,
        {"val = 0b01111111_11111111_11111111_11111111_11111111_11111111_11111111_11111111", 79},

        "{\"val\": {\"type\": \"integer\", \"value\": \"9223372036854775807\"}}"},
    {"test_parse_integer.cpp:100", ExternalCase::Kind::Document,
        {"val = 0b00000000_01111111_11111111_11111111_11111111_11111111_11111111_11111111_11111111", 88},

        "{\"val\": {\"type\": \"integer\", \"value\": \"9223372036854775807\"}}"},
    {"test_parse_integer.cpp:109", ExternalCase::Kind::Rejected, {"val = 9223372036854775808", 25}, {}},
    {"test_parse_integer.cpp:114", ExternalCase::Kind::Rejected, {"val = 0x1_00000000_00000000", 27}, {}},
    {"test_parse_integer.cpp:119", ExternalCase::Kind::Rejected, {"val = 0o1_000_000_000_000_000_000_000", 37}, {}},
    {"test_parse_integer.cpp:125", ExternalCase::Kind::Rejected,
        {"val = 0b10000000_00000000_00000000_00000000_00000000_00000000_00000000_00000000", 79}, {}},
    {"test_parse_string.cpp:20", ExternalCase::Kind::Document,
        {"val = \"GitHub Cofounder & CEO\\nLikes tater tots and beer.\"", 58},

        "{\"val\": {\"type\": \"string\", \"value\": \"GitHub Cofounder & CEO\\nLikes tater tots and beer.\"}}"},
    {"test_parse_string.cpp:24", ExternalCase::Kind::Document, {"val = \"192.168.1.1\"", 19},

        "{\"val\": {\"type\": \"string\", \"value\": \"192.168.1.1\"}}"},
    {"test_parse_string.cpp:29", ExternalCase::Kind::Document, {"val = \"\344\270\255\345\233\275\"", 14},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\u4e2d\\u56fd\"}}"},
    {"test_parse_string.cpp:34", ExternalCase::Kind::Document, {"val = \"You'll hate me after this - #\"", 37},

        "{\"val\": {\"type\": \"string\", \"value\": \"You'll hate me after this - #\"}}"},
    {"test_parse_string.cpp:38", ExternalCase::Kind::Document,
        {"val = \" And when \\\"'s are in the parse_ml_basic_string, along with # \\\"\"", 72},

        "{\"val\": {\"type\": \"string\", \"value\": \" And when \\\"'s are in the parse_ml_basic_string, along with # "
        "\\\"\"}}"},
    {"test_parse_string.cpp:80", ExternalCase::Kind::Document,
        {"val = \"\"\"\n"
         "The quick brown \\\n"
         "\n"
         "  fox jumps over \\\n"
         "  the lazy dog.\"\"\"",
            66},

        "{\"val\": {\"type\": \"string\", \"value\": \"The quick brown fox jumps over the lazy dog.\"}}"},
    {"test_parse_string.cpp:88", ExternalCase::Kind::Document,
        {"val = \"\"\"\\\n"
         "  The quick brown \\\n"
         "\n"
         "  fox jumps over \\\n"
         "  the lazy dog.\\\n"
         "  \"\"\"",
            73},

        "{\"val\": {\"type\": \"string\", \"value\": \"The quick brown fox jumps over the lazy dog.\"}}"},
    {"test_parse_string.cpp:96", ExternalCase::Kind::Document,
        {"val = \"\"\"Here are two quotation marks: \"\". Simple enough.\"\"\"", 60},

        "{\"val\": {\"type\": \"string\", \"value\": \"Here are two quotation marks: \\\"\\\". Simple enough.\"}}"},
    {"test_parse_string.cpp:102", ExternalCase::Kind::Document,
        {"val = \"\"\"Here are three quotation marks: \"\"\\\".\"\"\"", 49},

        "{\"val\": {\"type\": \"string\", \"value\": \"Here are three quotation marks: \\\"\\\"\\\".\"}}"},
    {"test_parse_string.cpp:108", ExternalCase::Kind::Document,
        {"val = \"\"\"Here are fifteen quotation marks: \"\"\\\"\"\"\\\"\"\"\\\"\"\"\\\"\"\"\\\".\"\"\"", 67},

        "{\"val\": {\"type\": \"string\", \"value\": \"Here are fifteen quotation marks: "
        "\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\".\"}}"},
    {"test_parse_string.cpp:114", ExternalCase::Kind::Document,
        {"val = \"\"\"\"This,\" she said, \"is just a pointless statement.\"\"\"\"", 62},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\\"This,\\\" she said, \\\"is just a pointless "
        "statement.\\\"\"}}"},
    {"test_parse_string.cpp:174", ExternalCase::Kind::Document, {"val = 'C:\\Users\\nodejs\\templates'", 33},

        "{\"val\": {\"type\": \"string\", \"value\": \"C:\\\\Users\\\\nodejs\\\\templates\"}}"},
    {"test_parse_string.cpp:178", ExternalCase::Kind::Document, {"val = '\\\\ServerX\\admin$\\system32\\'", 34},

        "{\"val\": {\"type\": \"string\", \"value\": \"\\\\\\\\ServerX\\\\admin$\\\\system32\\\\\"}}"},
    {"test_parse_string.cpp:182", ExternalCase::Kind::Document, {"val = 'Tom \"Dubs\" Preston-Werner'", 33},

        "{\"val\": {\"type\": \"string\", \"value\": \"Tom \\\"Dubs\\\" Preston-Werner\"}}"},
    {"test_parse_string.cpp:186", ExternalCase::Kind::Document, {"val = '<\\i\\c*\\s*>'", 18},

        "{\"val\": {\"type\": \"string\", \"value\": \"<\\\\i\\\\c*\\\\s*>\"}}"},
    {"test_parse_string.cpp:222", ExternalCase::Kind::Document, {"val = '''I [dw]on't need \\d{2} apples'''", 40},

        "{\"val\": {\"type\": \"string\", \"value\": \"I [dw]on't need \\\\d{2} apples\"}}"},
    {"test_parse_string.cpp:226", ExternalCase::Kind::Document,
        {"val = '''\n"
         "The first newline is\n"
         "trimmed in raw strings.\n"
         "   All other whitespace\n"
         "   is preserved.\n"
         "'''",
            99},

        "{\"val\": {\"type\": \"string\", \"value\": \"The first newline is\\ntrimmed in raw strings.\\n   All other "
        "whitespace\\n   is preserved.\\n\"}}"},
    {"test_parse_string.cpp:231", ExternalCase::Kind::Document, {"val = ''''That's still pointless', she said.'''", 47},

        "{\"val\": {\"type\": \"string\", \"value\": \"'That's still pointless', she said.\"}}"},
    {"test_parse_string.cpp:236", ExternalCase::Kind::Document,
        {"val = '''Here are fifteen quotation marks: \"\"\"\"\"\"\"\"\"\"\"\"\"\"\".'''", 62},

        "{\"val\": {\"type\": \"string\", \"value\": \"Here are fifteen quotation marks: "
        "\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\"\\\".\"}}"},
    {"test_parse_string.cpp:241", ExternalCase::Kind::Document,
        {"val = ''''This,' she said, 'is just a pointless statement.''''", 62},

        "{\"val\": {\"type\": \"string\", \"value\": \"'This,' she said, 'is just a pointless statement.'\"}}"},
    {"test_parse_table.cpp:15", ExternalCase::Kind::Paths, {"a = \"foo\"", 9},

        "{\"a\": {\"type\": \"string\", \"value\": \"foo\"}}"},
    {"test_parse_table.cpp:36", ExternalCase::Kind::Paths, {"  a = \"foo\"", 11},

        "{\"a\": {\"type\": \"string\", \"value\": \"foo\"}}"},
    {"test_parse_table.cpp:57", ExternalCase::Kind::Paths, {"\ta = \"foo\"", 10},

        "{\"a\": {\"type\": \"string\", \"value\": \"foo\"}}"},
    {"test_parse_table.cpp:78", ExternalCase::Kind::Paths,
        {"a = \"foo\"\n"
         "b = \"bar\"\n"
         "c.c1 = \"baz\"\n"
         "c.c2 = \"qux\"\n",
            46},

        "{\"a\": {\"type\": \"string\", \"value\": \"foo\"}, \"b\": {\"type\": \"string\", \"value\": \"bar\"}, "
        "\"c/c1\": {\"type\": \"string\", \"value\": \"baz\"}, \"c/c2\": {\"type\": \"string\", \"value\": \"qux\"}}"},
    {"test_parse_table.cpp:108", ExternalCase::Kind::Paths,
        {"a = \"foo\"\n"
         "b = \"bar\"\n"
         "c.c1 = \"baz\"\n"
         "[next.table]\n"
         "c.c2 = \"qux\"\n",
            59},

        "{\"a\": {\"type\": \"string\", \"value\": \"foo\"}, \"b\": {\"type\": \"string\", \"value\": \"bar\"}, "
        "\"c/c1\": {\"type\": \"string\", \"value\": \"baz\"}}"},
    {"test_parse_table.cpp:137", ExternalCase::Kind::Paths,
        {"\n"
         "    a = \"foo\"\n"
         "    b = \"bar\"\n"
         "    c.c1 = \"baz\"\n"
         "  [next.table]\n"
         "    c.c2 = \"qux\"\n",
            78},

        "{\"a\": {\"type\": \"string\", \"value\": \"foo\"}, \"b\": {\"type\": \"string\", \"value\": \"bar\"}, "
        "\"c/c1\": {\"type\": \"string\", \"value\": \"baz\"}}"},
    {"test_parse_table_keys.cpp:14", ExternalCase::Kind::Document, {"[one-key]", 9},

        "{\"one-key\": {}}"},
    {"test_parse_table_keys.cpp:24", ExternalCase::Kind::Document, {"[many.keys]", 11},

        "{\"many\": {\"keys\": {}}}"},
    {"test_parse_table_keys.cpp:35", ExternalCase::Kind::Document, {"[ many . keys . with . spaces ]", 31},

        "{\"many\": {\"keys\": {\"with\": {\"spaces\": {}}}}}"},
    {"test_parse_table_keys.cpp:48", ExternalCase::Kind::Document, {"[ \"one.long.key\" ]", 18},

        "{\"one.long.key\": {}}"},
    {"test_parse_table_keys.cpp:62", ExternalCase::Kind::Document, {"[[one-key]]", 11},

        "{\"one-key\": [{}]}"},
    {"test_parse_table_keys.cpp:72", ExternalCase::Kind::Document, {"[[many.keys]]", 13},

        "{\"many\": {\"keys\": [{}]}}"},
    {"test_parse_table_keys.cpp:83", ExternalCase::Kind::Document, {"[[ many . keys . with . spaces ]]", 33},

        "{\"many\": {\"keys\": {\"with\": {\"spaces\": [{}]}}}}"},
    {"test_parse_table_keys.cpp:96", ExternalCase::Kind::Document, {"[[ \"one.long.key\" ]]", 20},

        "{\"one.long.key\": [{}]}"},
    {"test_syntax_boolean.cpp:12", ExternalCase::Kind::Accepted, {"val = true", 10}, {}},
    {"test_syntax_boolean.cpp:13", ExternalCase::Kind::Accepted, {"val = false", 11}, {}},
    {"test_syntax_boolean.cpp:14", ExternalCase::Kind::Accepted, {"val = true  # comment", 21}, {}},
    {"test_syntax_boolean.cpp:15", ExternalCase::Kind::Accepted, {"val = false # comment", 21}, {}},
    {"test_syntax_boolean.cpp:26", ExternalCase::Kind::Rejected, {"val = T", 7}, {}},
    {"test_syntax_boolean.cpp:27", ExternalCase::Kind::Rejected, {"val = F", 7}, {}},
    {"test_syntax_comment.cpp:12", ExternalCase::Kind::Accepted, {"#   hoge", 8}, {}},
    {"test_syntax_comment.cpp:13", ExternalCase::Kind::Accepted, {"#   \n", 5}, {}},
    {"test_syntax_comment.cpp:14", ExternalCase::Kind::Accepted, {"#   \r\n", 6}, {}},
    {"test_syntax_comment.cpp:15", ExternalCase::Kind::Accepted, {"# # \n", 5}, {}},
    {"test_syntax_datetime.cpp:13", ExternalCase::Kind::Accepted, {"val = 1979-05-27T07:32:00Z", 26}, {}},
    {"test_syntax_datetime.cpp:16", ExternalCase::Kind::Accepted, {"val = 1979-05-27T07:32:00-07:00", 31}, {}},
    {"test_syntax_datetime.cpp:19", ExternalCase::Kind::Accepted, {"val = 1979-05-27T07:32:00.999999-07:00", 38}, {}},
    {"test_syntax_datetime.cpp:23", ExternalCase::Kind::Accepted, {"val = 1979-05-27 07:32:00Z", 26}, {}},
    {"test_syntax_datetime.cpp:26", ExternalCase::Kind::Accepted, {"val = 1979-05-27 07:32:00-07:00", 31}, {}},
    {"test_syntax_datetime.cpp:29", ExternalCase::Kind::Accepted, {"val = 1979-05-27 07:32:00.999999-07:00", 38}, {}},
    {"test_syntax_datetime.cpp:38", ExternalCase::Kind::Accepted, {"val = 1979-05-27T07:32Z", 23}, {}},
    {"test_syntax_datetime.cpp:52", ExternalCase::Kind::Accepted, {"val = 1979-05-27 07:32Z", 23}, {}},
    {"test_syntax_datetime.cpp:73", ExternalCase::Kind::Accepted, {"val = 1979-05-27T07:32:00", 25}, {}},
    {"test_syntax_datetime.cpp:76", ExternalCase::Kind::Accepted, {"val = 1979-05-27T07:32:00.999999", 32}, {}},
    {"test_syntax_datetime.cpp:80", ExternalCase::Kind::Accepted, {"val = 1979-05-27 07:32:00", 25}, {}},
    {"test_syntax_datetime.cpp:83", ExternalCase::Kind::Accepted, {"val = 1979-05-27 07:32:00.999999", 32}, {}},
    {"test_syntax_datetime.cpp:92", ExternalCase::Kind::Accepted, {"val = 1979-05-27T07:32", 22}, {}},
    {"test_syntax_datetime.cpp:114", ExternalCase::Kind::Accepted, {"val = 1979-05-27", 16}, {}},
    {"test_syntax_datetime.cpp:121", ExternalCase::Kind::Accepted, {"val = 07:32:00", 14}, {}},
    {"test_syntax_datetime.cpp:122", ExternalCase::Kind::Accepted, {"val = 07:32:00.999999", 21}, {}},
    {"test_syntax_datetime.cpp:131", ExternalCase::Kind::Accepted, {"val = 07:32", 11}, {}},
    {"test_syntax_floating.cpp:11", ExternalCase::Kind::Accepted, {"val = 1.0", 9}, {}},
    {"test_syntax_floating.cpp:12", ExternalCase::Kind::Accepted, {"val = 0.1", 9}, {}},
    {"test_syntax_floating.cpp:13", ExternalCase::Kind::Accepted, {"val = 0.001", 11}, {}},
    {"test_syntax_floating.cpp:14", ExternalCase::Kind::Accepted, {"val = 0.100", 11}, {}},
    {"test_syntax_floating.cpp:15", ExternalCase::Kind::Accepted, {"val = +3.14", 11}, {}},
    {"test_syntax_floating.cpp:16", ExternalCase::Kind::Accepted, {"val = -3.14", 11}, {}},
    {"test_syntax_floating.cpp:17", ExternalCase::Kind::Accepted, {"val = 3.1415_9265_3589", 22}, {}},
    {"test_syntax_floating.cpp:18", ExternalCase::Kind::Accepted, {"val = +3.1415_9265_3589", 23}, {}},
    {"test_syntax_floating.cpp:19", ExternalCase::Kind::Accepted, {"val = -3.1415_9265_3589", 23}, {}},
    {"test_syntax_floating.cpp:20", ExternalCase::Kind::Accepted, {"val = 123_456.789", 17}, {}},
    {"test_syntax_floating.cpp:21", ExternalCase::Kind::Accepted, {"val = +123_456.789", 18}, {}},
    {"test_syntax_floating.cpp:22", ExternalCase::Kind::Accepted, {"val = -123_456.789", 18}, {}},
    {"test_syntax_floating.cpp:28", ExternalCase::Kind::Rejected, {"val = 0.", 8}, {}},
    {"test_syntax_floating.cpp:29", ExternalCase::Kind::Rejected, {"val = .0", 8}, {}},
    {"test_syntax_floating.cpp:30", ExternalCase::Kind::Rejected, {"val = 01.0", 10}, {}},
    {"test_syntax_floating.cpp:31", ExternalCase::Kind::Rejected, {"val = 3,14", 10}, {}},
    {"test_syntax_floating.cpp:32", ExternalCase::Kind::Rejected, {"val = +-1.0", 11}, {}},
    {"test_syntax_floating.cpp:33", ExternalCase::Kind::Rejected, {"val = 1._0", 10}, {}},
    {"test_syntax_floating.cpp:39", ExternalCase::Kind::Accepted, {"val = 1e10", 10}, {}},
    {"test_syntax_floating.cpp:40", ExternalCase::Kind::Accepted, {"val = 1e+10", 11}, {}},
    {"test_syntax_floating.cpp:41", ExternalCase::Kind::Accepted, {"val = 1e-10", 11}, {}},
    {"test_syntax_floating.cpp:42", ExternalCase::Kind::Accepted, {"val = +1e10", 11}, {}},
    {"test_syntax_floating.cpp:43", ExternalCase::Kind::Accepted, {"val = +1e+10", 12}, {}},
    {"test_syntax_floating.cpp:44", ExternalCase::Kind::Accepted, {"val = +1e-10", 12}, {}},
    {"test_syntax_floating.cpp:45", ExternalCase::Kind::Accepted, {"val = -1e10", 11}, {}},
    {"test_syntax_floating.cpp:46", ExternalCase::Kind::Accepted, {"val = -1e+10", 12}, {}},
    {"test_syntax_floating.cpp:47", ExternalCase::Kind::Accepted, {"val = -1e-10", 12}, {}},
    {"test_syntax_floating.cpp:48", ExternalCase::Kind::Accepted, {"val = 123e-10", 13}, {}},
    {"test_syntax_floating.cpp:49", ExternalCase::Kind::Accepted, {"val = 1E10", 10}, {}},
    {"test_syntax_floating.cpp:50", ExternalCase::Kind::Accepted, {"val = 1E+10", 11}, {}},
    {"test_syntax_floating.cpp:51", ExternalCase::Kind::Accepted, {"val = 1E-10", 11}, {}},
    {"test_syntax_floating.cpp:52", ExternalCase::Kind::Accepted, {"val = 123E-10", 13}, {}},
    {"test_syntax_floating.cpp:53", ExternalCase::Kind::Accepted, {"val = 1_2_3E-10", 15}, {}},
    {"test_syntax_floating.cpp:54", ExternalCase::Kind::Accepted, {"val = 1_2_3E-1_0", 16}, {}},
    {"test_syntax_floating.cpp:56", ExternalCase::Kind::Accepted, {"val = 1_2_3E-01", 15}, {}},
    {"test_syntax_floating.cpp:57", ExternalCase::Kind::Accepted, {"val = 1_2_3E-0_1", 16}, {}},
    {"test_syntax_floating.cpp:64", ExternalCase::Kind::Rejected, {"val = 1e1E0", 11}, {}},
    {"test_syntax_floating.cpp:65", ExternalCase::Kind::Rejected, {"val = 1E1e0", 11}, {}},
    {"test_syntax_floating.cpp:71", ExternalCase::Kind::Accepted, {"val = 6.02e23", 13}, {}},
    {"test_syntax_floating.cpp:72", ExternalCase::Kind::Accepted, {"val = 6.02e+23", 14}, {}},
    {"test_syntax_floating.cpp:73", ExternalCase::Kind::Accepted, {"val = 1.112_650_06e-17", 22}, {}},
    {"test_syntax_floating.cpp:75", ExternalCase::Kind::Accepted, {"val = 1.0e-07", 13}, {}},
    {"test_syntax_floating.cpp:81", ExternalCase::Kind::Rejected, {"val = 01e1.0", 12}, {}},
    {"test_syntax_floating.cpp:83", ExternalCase::Kind::Rejected, {"val = 1e1.0", 11}, {}},
    {"test_syntax_floating.cpp:85", ExternalCase::Kind::Rejected, {"val = 1.0e_01", 13}, {}},
    {"test_syntax_floating.cpp:86", ExternalCase::Kind::Rejected, {"val = 1.0e0__1", 14}, {}},
    {"test_syntax_floating.cpp:92", ExternalCase::Kind::Accepted, {"val = inf", 9}, {}},
    {"test_syntax_floating.cpp:93", ExternalCase::Kind::Accepted, {"val = +inf", 10}, {}},
    {"test_syntax_floating.cpp:94", ExternalCase::Kind::Accepted, {"val = -inf", 10}, {}},
    {"test_syntax_floating.cpp:96", ExternalCase::Kind::Accepted, {"val = nan", 9}, {}},
    {"test_syntax_floating.cpp:97", ExternalCase::Kind::Accepted, {"val = +nan", 10}, {}},
    {"test_syntax_floating.cpp:98", ExternalCase::Kind::Accepted, {"val = -nan", 10}, {}},
    {"test_syntax_integer.cpp:12", ExternalCase::Kind::Accepted, {"val = 1234", 10}, {}},
    {"test_syntax_integer.cpp:13", ExternalCase::Kind::Accepted, {"val = +1234", 11}, {}},
    {"test_syntax_integer.cpp:14", ExternalCase::Kind::Accepted, {"val = -1234", 11}, {}},
    {"test_syntax_integer.cpp:15", ExternalCase::Kind::Accepted, {"val = 0", 7}, {}},
    {"test_syntax_integer.cpp:16", ExternalCase::Kind::Accepted, {"val = 1_2_3_4", 13}, {}},
    {"test_syntax_integer.cpp:17", ExternalCase::Kind::Accepted, {"val = +1_2_3_4", 14}, {}},
    {"test_syntax_integer.cpp:18", ExternalCase::Kind::Accepted, {"val = -1_2_3_4", 14}, {}},
    {"test_syntax_integer.cpp:19", ExternalCase::Kind::Accepted, {"val = 123_456_789", 17}, {}},
    {"test_syntax_integer.cpp:26", ExternalCase::Kind::Rejected, {"val = 123+45", 12}, {}},
    {"test_syntax_integer.cpp:27", ExternalCase::Kind::Rejected, {"val = 123-45", 12}, {}},
    {"test_syntax_integer.cpp:28", ExternalCase::Kind::Rejected, {"val = 01234", 11}, {}},
    {"test_syntax_integer.cpp:29", ExternalCase::Kind::Rejected, {"val = 123__45", 13}, {}},
    {"test_syntax_integer.cpp:31", ExternalCase::Kind::Rejected, {"val = _1234", 11}, {}},
    {"test_syntax_integer.cpp:38", ExternalCase::Kind::Accepted, {"val = 0xDEADBEEF", 16}, {}},
    {"test_syntax_integer.cpp:39", ExternalCase::Kind::Accepted, {"val = 0xdeadbeef", 16}, {}},
    {"test_syntax_integer.cpp:40", ExternalCase::Kind::Accepted, {"val = 0xDEADbeef", 16}, {}},
    {"test_syntax_integer.cpp:41", ExternalCase::Kind::Accepted, {"val = 0xDEAD_BEEF", 17}, {}},
    {"test_syntax_integer.cpp:42", ExternalCase::Kind::Accepted, {"val = 0xdead_beef", 17}, {}},
    {"test_syntax_integer.cpp:43", ExternalCase::Kind::Accepted, {"val = 0xdead_BEEF", 17}, {}},
    {"test_syntax_integer.cpp:45", ExternalCase::Kind::Accepted, {"val = 0xFF", 10}, {}},
    {"test_syntax_integer.cpp:46", ExternalCase::Kind::Accepted, {"val = 0x00FF", 12}, {}},
    {"test_syntax_integer.cpp:47", ExternalCase::Kind::Accepted, {"val = 0x0000FF", 14}, {}},
    {"test_syntax_integer.cpp:55", ExternalCase::Kind::Rejected, {"val = 0xAPPLE", 13}, {}},
    {"test_syntax_integer.cpp:56", ExternalCase::Kind::Rejected, {"val = 0xDEAD+BEEF", 17}, {}},
    {"test_syntax_integer.cpp:57", ExternalCase::Kind::Rejected, {"val = 0xDEAD__BEEF", 18}, {}},
    {"test_syntax_integer.cpp:59", ExternalCase::Kind::Rejected, {"val = 0x_DEADBEEF", 17}, {}},
    {"test_syntax_integer.cpp:60", ExternalCase::Kind::Rejected, {"val = 0x+DEADBEEF", 17}, {}},
    {"test_syntax_integer.cpp:61", ExternalCase::Kind::Rejected, {"val = -0xFF", 11}, {}},
    {"test_syntax_integer.cpp:62", ExternalCase::Kind::Rejected, {"val = -0x00FF", 13}, {}},
    {"test_syntax_integer.cpp:74", ExternalCase::Kind::Accepted, {"val = 0o777", 11}, {}},
    {"test_syntax_integer.cpp:75", ExternalCase::Kind::Accepted, {"val = 0o7_7_7", 13}, {}},
    {"test_syntax_integer.cpp:76", ExternalCase::Kind::Accepted, {"val = 0o007", 11}, {}},
    {"test_syntax_integer.cpp:84", ExternalCase::Kind::Rejected, {"val = 0o77+7", 12}, {}},
    {"test_syntax_integer.cpp:85", ExternalCase::Kind::Rejected, {"val = 0o1__0", 12}, {}},
    {"test_syntax_integer.cpp:87", ExternalCase::Kind::Rejected, {"val = 0o800", 11}, {}},
    {"test_syntax_integer.cpp:88", ExternalCase::Kind::Rejected, {"val = -0o777", 12}, {}},
    {"test_syntax_integer.cpp:89", ExternalCase::Kind::Rejected, {"val = 0o+777", 12}, {}},
    {"test_syntax_integer.cpp:90", ExternalCase::Kind::Rejected, {"val = 0o_10", 11}, {}},
    {"test_syntax_integer.cpp:102", ExternalCase::Kind::Accepted, {"val = 0b10000", 13}, {}},
    {"test_syntax_integer.cpp:103", ExternalCase::Kind::Accepted, {"val = 0b010000", 14}, {}},
    {"test_syntax_integer.cpp:104", ExternalCase::Kind::Accepted, {"val = 0b01_00_00", 16}, {}},
    {"test_syntax_integer.cpp:105", ExternalCase::Kind::Accepted, {"val = 0b111111", 14}, {}},
    {"test_syntax_integer.cpp:112", ExternalCase::Kind::Rejected, {"val = 0b11__11", 14}, {}},
    {"test_syntax_integer.cpp:113", ExternalCase::Kind::Rejected, {"val = 0b11+11", 13}, {}},
    {"test_syntax_integer.cpp:115", ExternalCase::Kind::Rejected, {"val = -0b10000", 14}, {}},
    {"test_syntax_integer.cpp:116", ExternalCase::Kind::Rejected, {"val = 0b_1111", 13}, {}},
    {"test_syntax_key.cpp:12", ExternalCase::Kind::Accepted, {"barekey = 1", 11}, {}},
    {"test_syntax_key.cpp:13", ExternalCase::Kind::Accepted, {"bare-key = 1", 12}, {}},
    {"test_syntax_key.cpp:14", ExternalCase::Kind::Accepted, {"bare_key = 1", 12}, {}},
    {"test_syntax_key.cpp:15", ExternalCase::Kind::Accepted, {"1234 = 1", 8}, {}},
    {"test_syntax_key.cpp:22", ExternalCase::Kind::Accepted, {"\"127.0.0.1\" = 1", 15}, {}},
    {"test_syntax_key.cpp:23", ExternalCase::Kind::Accepted, {"\"character encoding\" = 1", 24}, {}},
    {"test_syntax_key.cpp:26", ExternalCase::Kind::Accepted, {"\"\312\216\307\235\312\236\" = 1", 12}, {}},
    {"test_syntax_key.cpp:29", ExternalCase::Kind::Accepted, {"'key2' = 1", 10}, {}},
    {"test_syntax_key.cpp:30", ExternalCase::Kind::Accepted, {"'quoted \"value\"' = 1", 20}, {}},
    {"test_syntax_key.cpp:37", ExternalCase::Kind::Accepted, {"physical.color = 1", 18}, {}},
    {"test_syntax_key.cpp:38", ExternalCase::Kind::Accepted, {"physical.shape = 1", 18}, {}},
    {"test_syntax_key.cpp:39", ExternalCase::Kind::Accepted, {"x.y = 1", 7}, {}},
    {"test_syntax_key.cpp:40", ExternalCase::Kind::Accepted, {"x . y = 1", 9}, {}},
    {"test_syntax_key.cpp:41", ExternalCase::Kind::Accepted, {"x.y.z = 1", 9}, {}},
    {"test_syntax_key.cpp:42", ExternalCase::Kind::Accepted, {"x. y .z = 1", 11}, {}},
    {"test_syntax_key.cpp:43", ExternalCase::Kind::Accepted, {"x .y. z = 1", 11}, {}},
    {"test_syntax_key.cpp:44", ExternalCase::Kind::Accepted, {"x . y . z = 1", 13}, {}},
    {"test_syntax_key.cpp:45", ExternalCase::Kind::Accepted, {"x.y.z.w = 1", 11}, {}},
    {"test_syntax_key.cpp:46", ExternalCase::Kind::Accepted, {"x. y .z. w = 1", 14}, {}},
    {"test_syntax_key.cpp:47", ExternalCase::Kind::Accepted, {"x . y . z . w = 1", 17}, {}},
    {"test_syntax_key.cpp:48", ExternalCase::Kind::Accepted, {"site.\"google.com\" = 1", 21}, {}},
    {"test_syntax_string.cpp:14", ExternalCase::Kind::Accepted,
        {"val = \"The quick brown fox jumps over the lazy dog\"", 51}, {}},
    {"test_syntax_string.cpp:17", ExternalCase::Kind::Accepted,
        {"val = 'The quick brown fox jumps over the lazy dog'", 51}, {}},
    {"test_syntax_string.cpp:20", ExternalCase::Kind::Accepted,
        {"val = \"\"\"The quick brown fox jumps over the lazy dog\"\"\"", 55}, {}},
    {"test_syntax_string.cpp:23", ExternalCase::Kind::Accepted,
        {"val = \"\"\"The quick brown fox \\\n"
         "jumps over the lazy dog\"\"\"",
            57},
        {}},
    {"test_syntax_string.cpp:26", ExternalCase::Kind::Accepted,
        {"val = '''The quick brown fox jumps over the lazy dog'''", 55}, {}},
    {"test_syntax_string.cpp:29", ExternalCase::Kind::Accepted,
        {"val = '''The quick brown fox \n"
         "jumps over the lazy dog'''",
            56},
        {}},
    {"test_syntax_string.cpp:38", ExternalCase::Kind::Accepted,
        {"val = \"GitHub Cofounder & CEO\\nLikes tater tots and beer.\"", 58}, {}},
    {"test_syntax_string.cpp:41", ExternalCase::Kind::Accepted, {"val = \"192.168.1.1\"", 19}, {}},
    {"test_syntax_string.cpp:45", ExternalCase::Kind::Accepted, {"val = \"\344\270\255\345\233\275\"", 14}, {}},
    {"test_syntax_string.cpp:49", ExternalCase::Kind::Accepted, {"val = \"You'll hate me after this - #\"", 37}, {}},
    {"test_syntax_string.cpp:52", ExternalCase::Kind::Accepted,
        {"val = \" And when \\\"'s are in the string, along with # \\\"\"", 57}, {}},
    {"test_syntax_string.cpp:61", ExternalCase::Kind::Accepted,
        {"val = \"\"\"\n"
         "The quick brown \\\n"
         "\n"
         "  fox jumps over \\\n"
         "  the lazy dog.\"\"\"",
            66},
        {}},
    {"test_syntax_string.cpp:64", ExternalCase::Kind::Accepted,
        {"val = \"\"\"\\\n"
         "  The quick brown \\\n"
         "\n"
         "  fox jumps over \\\n"
         "  the lazy dog.\\\n"
         "  \"\"\"",
            73},
        {}},
    {"test_syntax_string.cpp:68", ExternalCase::Kind::Accepted,
        {"val = \"\"\"Here are two quotation marks: \"\". Simple enough.\"\"\"", 60}, {}},
    {"test_syntax_string.cpp:72", ExternalCase::Kind::Accepted,
        {"val = \"\"\"Here are three quotation marks: \"\"\\\".\"\"\"", 49}, {}},
    {"test_syntax_string.cpp:76", ExternalCase::Kind::Accepted,
        {"val = \"\"\"Here are fifteen quotation marks: \"\"\\\"\"\"\\\"\"\"\\\"\"\"\\\"\"\"\\\".\"\"\"", 67}, {}},
    {"test_syntax_string.cpp:80", ExternalCase::Kind::Accepted,
        {"val = \"\"\"\"This,\" she said, \"is just a pointless statement.\"\"\"\"", 62}, {}},
    {"test_syntax_string.cpp:89", ExternalCase::Kind::Accepted, {"val = 'C:\\Users\\nodejs\\templates'", 33}, {}},
    {"test_syntax_string.cpp:92", ExternalCase::Kind::Accepted, {"val = '\\\\ServerX\\admin$\\system32\\'", 34}, {}},
    {"test_syntax_string.cpp:95", ExternalCase::Kind::Accepted, {"val = 'Tom \"Dubs\" Preston-Werner'", 33}, {}},
    {"test_syntax_string.cpp:98", ExternalCase::Kind::Accepted, {"val = '<\\i\\c*\\s*>'", 18}, {}},
    {"test_syntax_string.cpp:107", ExternalCase::Kind::Accepted, {"val = '''I [dw]on't need \\d{2} apples'''", 40}, {}},
    {"test_syntax_string.cpp:110", ExternalCase::Kind::Accepted,
        {"val = '''\n"
         "The first newline is\n"
         "trimmed in raw strings.\n"
         "   All other whitespace\n"
         "   is preserved.\n"
         "'''",
            99},
        {}},
    {"test_syntax_string.cpp:114", ExternalCase::Kind::Accepted,
        {"val = ''''That's still pointless', she said.'''", 47}, {}},
    {"test_syntax_string.cpp:118", ExternalCase::Kind::Accepted,
        {"val = '''Here are fifteen quotation marks: \"\"\"\"\"\"\"\"\"\"\"\"\"\"\".'''", 62}, {}},
    {"test_syntax_string.cpp:122", ExternalCase::Kind::Accepted,
        {"val = ''''This,' she said, 'is just a pointless statement.''''", 62}, {}},
    {"test_serialize.cpp:12", ExternalCase::Kind::Accepted,
        {"# This is a TOML document\n"
         "\n"
         "title = \"TOML Example\"\n"
         "\n"
         "[owner]\n"
         "name = \"Tom Preston-Werner\"\n"
         "dob = 1979-05-27T07:32:00-08:00\n"
         "\n"
         "[database]\n"
         "enabled = true\n"
         "ports = [ 8000, 8001, 8002 ]\n"
         "data = [ [\"delta\", \"phi\"], [3.14] ]\n"
         "temp_targets = { cpu = 79.5, case = 72.0 }\n"
         "\n"
         "[servers]\n"
         "\n"
         "[servers.alpha]\n"
         "ip = \"10.0.0.1\"\n"
         "role = \"frontend\"\n"
         "\n"
         "[servers.beta]\n"
         "ip = \"10.0.0.2\"\n"
         "role = \"backend\"",
            364},
        {}},
    {"test_serialize.cpp:46", ExternalCase::Kind::Accepted,
        {"\n"
         "[keys]\n"
         "\n"
         "key = \"value\"\n"
         "bare_key = \"value\"\n"
         "bare-key = \"value\"\n"
         "1234 = \"value\"\n"
         "\n"
         "\"127.0.0.1\"          = \"value\"\n"
         "\"character encoding\" = \"value\"\n"
         "\"\312\216\307\235\312\236\"                = \"value\"\n"
         "'key2'               = \"value\"\n"
         "'quoted \"value\"'     = \"value\"\n"
         "\n"
         "\"\" = \"blank\"\n"
         "\n"
         "fruits.apple.skin = \"thin\"\n"
         "fruits.apple.color = \"red\"\n"
         "\n"
         "fruits.orange.skin = \"thick\"\n"
         "fruits.orange.color = \"orange\"\n"
         "\n"
         "site.\"google.com\" = true\n"
         "3.14159 = \"pi\"\n",
            406},
        {}},
    {"test_serialize.cpp:82", ExternalCase::Kind::Accepted,
        {"\n"
         "points = [ { x = 1, y = 2, z = 3 },\n"
         "           { x = 7, y = 8, z = 9 },\n"
         "           { x = 2, y = 4, z = 8 } ]\n"
         "\n"
         "[[products]]\n"
         "name = \"Hammer\"\n"
         "sku = 738594937\n"
         "\n"
         "[[products]]  # empty table within the array\n"
         "\n"
         "[[products]]\n"
         "name = \"Nail\"\n"
         "sku = 284758393\n"
         "\n"
         "color = \"gray\"\n"
         "\n"
         "[[fruits]]\n"
         "name = \"apple\"\n"
         "\n"
         "[fruits.physical]  # subtable\n"
         "color = \"red\"\n"
         "shape = \"round\"\n"
         "\n"
         "[[fruits.varieties]]  # nested array of tables\n"
         "name = \"red delicious\"\n"
         "\n"
         "[[fruits.varieties]]\n"
         "name = \"granny smith\"\n"
         "\n"
         "[[fruits]]\n"
         "name = \"banana\"\n"
         "\n"
         "[[fruits.varieties]]\n"
         "name = \"plantain\"\n",
            533},
        {}},
};

auto toml11() -> Slice<const ExternalCase>
{
    return TOML11;
}

}  // namespace ib::toml_parser::testdata
