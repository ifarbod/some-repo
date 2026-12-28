// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/tests/testsuite/parse_value.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_parser/event_results.hpp"

namespace ib::toml_parser::test
{

static void t(Str input, Str snapshot)
{
    test::check_events(toml_parser::parse_value, input, snapshot);
}

IB_TEST(value_empty)
{
    t("", "testsuite__parse_value__value_empty.txt");
}

IB_TEST(value_datetime)
{
    t("1979-05-27T00:32:00.999999", "testsuite__parse_value__value_datetime.txt");
}

IB_TEST(value_negative_integer)
{
    t("-239", "testsuite__parse_value__value_negative_integer.txt");
}

IB_TEST(value_float)
{
    t("1e200", "testsuite__parse_value__value_float.txt");
}

IB_TEST(value_integer_with_seps)
{
    t("9_224_617.445_991_228_313", "testsuite__parse_value__value_integer_with_seps.txt");
}

IB_TEST(value_ml_string_literal_single_line)
{
    t("'''I [dw]on't need \\d{2} apples'''", "testsuite__parse_value__value_ml_string_literal_single_line.txt");
}

IB_TEST(value_ml_string_literal_multiline)
{
    t("'''\n"
      "The first newline is\n"
      "trimmed in raw strings.\n"
      "   All other whitespace\n"
      "   is preserved.\n"
      "'''",
        "testsuite__parse_value__value_ml_string_literal_multiline.txt");
}

IB_TEST(value_string_escaped_unicode)
{
    t("\"Jos\\u00E9\\n\"", "testsuite__parse_value__value_string_escaped_unicode.txt");
}

IB_TEST(value_string_escaped)
{
    t("\"\\\\\\\"\\b/\\f\\n\\r\\t\\u00E9\\U000A0000\"", "testsuite__parse_value__value_string_escaped.txt");
}

IB_TEST(value_inline_table)
{
    t("{ hello = \"world\", a = 1}", "testsuite__parse_value__value_inline_table.txt");
}

IB_TEST(value_array)
{
    t("[ { x = 1, a = \"2\" }, {a = \"a\",b = \"b\",     c =    \"c\"} ]", "testsuite__parse_value__value_array.txt");
}

IB_TEST(array_empty)
{
    t("[]", "testsuite__parse_value__array_empty.txt");
}

IB_TEST(array_whitespace)
{
    t("[   ]", "testsuite__parse_value__array_whitespace.txt");
}

IB_TEST(array_integers_newlines)
{
    t("[\n"
      "1, 2, 3\n"
      "]",
        "testsuite__parse_value__array_integers_newlines.txt");
}

IB_TEST(array_integers_trailing_comment)
{
    t("[\n"
      "1,\n"
      "2, # this is ok\n"
      "]",
        "testsuite__parse_value__array_integers_trailing_comment.txt");
}

IB_TEST(array_comments_only)
{
    t("[# comment\n"
      "# comment2\n"
      "\n"
      "\n"
      "]",
        "testsuite__parse_value__array_comments_only.txt");
}

IB_TEST(array_integers_surrounded_comment)
{
    t("[# comment\n"
      "# comment2\n"
      "    1\n"
      "\n"
      "#sd\n"
      ",\n"
      "# comment3\n"
      "\n"
      "]",
        "testsuite__parse_value__array_integers_surrounded_comment.txt");
}

IB_TEST(array_integer)
{
    t("[1]", "testsuite__parse_value__array_integer.txt");
}

IB_TEST(array_trailing_comma)
{
    t("[1,]", "testsuite__parse_value__array_trailing_comma.txt");
}

IB_TEST(array_string_types)
{
    t("[ \"all\", 'strings', \"\"\"are the same\"\"\", '''type''']", "testsuite__parse_value__array_string_types.txt");
}

IB_TEST(array_integers_trailing_comma)
{
    t("[ 100, -2,]", "testsuite__parse_value__array_integers_trailing_comma.txt");
}

IB_TEST(array_integers)
{
    t("[1, 2, 3]", "testsuite__parse_value__array_integers.txt");
}

IB_TEST(array_floats)
{
    t("[1.1, 2.1, 3.1]", "testsuite__parse_value__array_floats.txt");
}

IB_TEST(array_strings)
{
    t("[\"a\", \"b\", \"c\"]", "testsuite__parse_value__array_strings.txt");
}

IB_TEST(array_nested_same_type)
{
    t("[ [ 1, 2 ], [3, 4, 5] ]", "testsuite__parse_value__array_nested_same_type.txt");
}

IB_TEST(array_nested_multiple_types)
{
    t("[ [ 1, 2 ], [\"a\", \"b\", \"c\"] ]", "testsuite__parse_value__array_nested_multiple_types.txt");
}

IB_TEST(array_inline_table)
{
    t("[ { x = 1, a = \"2\" }, {a = \"a\",b = \"b\",     c =    \"c\"} ]",
        "testsuite__parse_value__array_inline_table.txt");
}

IB_TEST(array_no_close)
{
    t("[", "testsuite__parse_value__array_no_close.txt");
}

IB_TEST(array_only_comma)
{
    t("[,]", "testsuite__parse_value__array_only_comma.txt");
}

IB_TEST(array_leading_comma)
{
    t("[,2]", "testsuite__parse_value__array_leading_comma.txt");
}

IB_TEST(array_extra_trailing_comma)
{
    t("[1e165,,]", "testsuite__parse_value__array_extra_trailing_comma.txt");
}

IB_TEST(datetime_offset_lower_t)
{
    t("1979-05-27t07:32:00Z", "testsuite__parse_value__datetime_offset_lower_t.txt");
}

IB_TEST(datetime_offset_space)
{
    t("1979-05-27 07:32:00Z", "testsuite__parse_value__datetime_offset_space.txt");
}

IB_TEST(datetime_offset_z)
{
    t("1979-05-27T07:32:00Z", "testsuite__parse_value__datetime_offset_z.txt");
}

IB_TEST(datetime_offset_lower_z)
{
    t("1979-05-27T07:32:00z", "testsuite__parse_value__datetime_offset_lower_z.txt");
}

IB_TEST(datetime_offset_hour)
{
    t("1979-05-27T00:32:00-07:00", "testsuite__parse_value__datetime_offset_hour.txt");
}

IB_TEST(datetime_offset_minutes)
{
    t("1979-05-27T00:32:00-00:36", "testsuite__parse_value__datetime_offset_minutes.txt");
}

IB_TEST(datetime_local)
{
    t("1979-05-27T07:32:00", "testsuite__parse_value__datetime_local.txt");
}

IB_TEST(datetime_local_fractional_seconds)
{
    t("1979-05-27T00:32:00.999999", "testsuite__parse_value__datetime_local_fractional_seconds.txt");
}

IB_TEST(datetime_local_fractional_seconds_truncated)
{
    t("1987-07-05T17:45:00.123456789012345Z",
        "testsuite__parse_value__datetime_local_fractional_seconds_truncated.txt");
}

IB_TEST(datetime_date)
{
    t("1979-05-27", "testsuite__parse_value__datetime_date.txt");
}

IB_TEST(datetime_time)
{
    t("07:32:00", "testsuite__parse_value__datetime_time.txt");
}

IB_TEST(datetime_time_fractional_seconds)
{
    t("00:32:00.999999", "testsuite__parse_value__datetime_time_fractional_seconds.txt");
}

IB_TEST(inline_table_empty)
{
    t("{}", "testsuite__parse_value__inline_table_empty.txt");
}

IB_TEST(inline_table_ws)
{
    t("{   }", "testsuite__parse_value__inline_table_ws.txt");
}

IB_TEST(inline_table_key_value)
{
    t("{a = 1e165}", "testsuite__parse_value__inline_table_key_value.txt");
}

IB_TEST(inline_table_multiple_key_values)
{
    t("{ hello = \"world\", a = 1}", "testsuite__parse_value__inline_table_multiple_key_values.txt");
}

IB_TEST(inline_table_dotted_key)
{
    t("{ hello.world = \"a\" }", "testsuite__parse_value__inline_table_dotted_key.txt");
}

IB_TEST(inline_table_only_comma)
{
    t("{,}", "testsuite__parse_value__inline_table_only_comma.txt");
}

IB_TEST(inline_table_leading_comma)
{
    t("{ , hello  = \"a\" }", "testsuite__parse_value__inline_table_leading_comma.txt");
}

IB_TEST(inline_table_trailing_comma)
{
    t("{ hello  = \"a\", }", "testsuite__parse_value__inline_table_trailing_comma.txt");
}

IB_TEST(inline_table_no_comma)
{
    t("{ hello = \"a\" world = \"b\" }", "testsuite__parse_value__inline_table_no_comma.txt");
}

IB_TEST(inline_table_no_eq)
{
    t("{ hello  \"a\" }", "testsuite__parse_value__inline_table_no_eq.txt");
}

IB_TEST(inline_table_no_close)
{
    t("{a = 1e165", "testsuite__parse_value__inline_table_no_close.txt");
}

IB_TEST(inline_table_repeated_key)
{
    t("{ hello = \"world\", a = 2, hello = 1}", "testsuite__parse_value__inline_table_repeated_key.txt");
}

IB_TEST(integer)
{
    t("42", "testsuite__parse_value__integer.txt");
}

IB_TEST(integer_positive)
{
    t("+99", "testsuite__parse_value__integer_positive.txt");
}

IB_TEST(integer_zero)
{
    t("0", "testsuite__parse_value__integer_zero.txt");
}

IB_TEST(integer_negative)
{
    t("-17", "testsuite__parse_value__integer_negative.txt");
}

IB_TEST(integer_one_sep)
{
    t("1_000", "testsuite__parse_value__integer_one_sep.txt");
}

IB_TEST(integer_multiple_seps)
{
    t("5_349_221", "testsuite__parse_value__integer_multiple_seps.txt");
}

IB_TEST(integer_every_other_sep)
{
    t("1_2_3_4_5", "testsuite__parse_value__integer_every_other_sep.txt");
}

IB_TEST(integer_neg_sep)
{
    t("-_1", "testsuite__parse_value__integer_neg_sep.txt");
}

IB_TEST(integer_pos_sep)
{
    t("+_1", "testsuite__parse_value__integer_pos_sep.txt");
}

IB_TEST(integer_leading_sep)
{
    t("_1", "testsuite__parse_value__integer_leading_sep.txt");
}

IB_TEST(integer_trailing_sep)
{
    t("1_", "testsuite__parse_value__integer_trailing_sep.txt");
}

IB_TEST(integer_hex)
{
    t("0xF", "testsuite__parse_value__integer_hex.txt");
}

IB_TEST(integer_hex_neg)
{
    t("0x-F", "testsuite__parse_value__integer_hex_neg.txt");
}

IB_TEST(integer_neg_hex)
{
    t("-0xF", "testsuite__parse_value__integer_neg_hex.txt");
}

IB_TEST(integer_oct_sep)
{
    t("0o0_755", "testsuite__parse_value__integer_oct_sep.txt");
}

IB_TEST(integer_bin_sep)
{
    t("0b1_0_1", "testsuite__parse_value__integer_bin_sep.txt");
}

IB_TEST(integer_i64_min)
{
    t("-9223372036854775808", "testsuite__parse_value__integer_i64_min.txt");
}

IB_TEST(integer_i64_max)
{
    t("9223372036854775807", "testsuite__parse_value__integer_i64_max.txt");
}

IB_TEST(integer_exceed_i64)
{
    t("1000000000000000000000000000000000", "testsuite__parse_value__integer_exceed_i64.txt");
}

IB_TEST(float)
{
    t("3.1419", "testsuite__parse_value__float.txt");
}

IB_TEST(float_positive)
{
    t("+1.0", "testsuite__parse_value__float_positive.txt");
}

IB_TEST(float_negative)
{
    t("-0.01", "testsuite__parse_value__float_negative.txt");
}

IB_TEST(float_pos)
{
    t("1e6", "testsuite__parse_value__float_pos.txt");
}

IB_TEST(float_exp_positive)
{
    t("5e+22", "testsuite__parse_value__float_exp_positive.txt");
}

IB_TEST(float_exp_negative)
{
    t("6.626e-34", "testsuite__parse_value__float_exp_negative.txt");
}

IB_TEST(float_negative_exp_negative)
{
    t("-2E-2", "testsuite__parse_value__float_negative_exp_negative.txt");
}

IB_TEST(float_sep)
{
    t("9_224_617.445_991_228_313e1_000", "testsuite__parse_value__float_sep.txt");
}

IB_TEST(float_sep_bad)
{
    t("-_1_._0_e_-_1_", "testsuite__parse_value__float_sep_bad.txt");
}

IB_TEST(float_f64_min)
{
    t("-1.7976931348623157e+308", "testsuite__parse_value__float_f64_min.txt");
}

IB_TEST(float_f64_max)
{
    t("1.7976931348623157e+308", "testsuite__parse_value__float_f64_max.txt");
}

IB_TEST(float_nan)
{
    t("nan", "testsuite__parse_value__float_nan.txt");
}

IB_TEST(float_nan_positive)
{
    t("+nan", "testsuite__parse_value__float_nan_positive.txt");
}

IB_TEST(float_nan_negative)
{
    t("-nan", "testsuite__parse_value__float_nan_negative.txt");
}

IB_TEST(float_inf)
{
    t("inf", "testsuite__parse_value__float_inf.txt");
}

IB_TEST(float_inf_positive)
{
    t("+inf", "testsuite__parse_value__float_inf_positive.txt");
}

IB_TEST(float_inf_negative)
{
    t("-inf", "testsuite__parse_value__float_inf_negative.txt");
}

IB_TEST(float_exceed_f64)
{
    t("1e+400", "testsuite__parse_value__float_exceed_f64.txt");
}

IB_TEST(string_escaped)
{
    t("\"I'm a string. \\\"You can quote me\\\". Name\\tJos\\u00E9\\nLocation\\tSF. \\U0002070E\"",
        "testsuite__parse_value__string_escaped.txt");
}

IB_TEST(string_escaped_escape)
{
    t("\"\\e There is no escape! \\e\"", "testsuite__parse_value__string_escaped_escape.txt");
}

IB_TEST(hex_escape)
{
    t("\"\\x20 \\x09 \\x1b \\x0d\\x0a\"", "testsuite__parse_value__hex_escape.txt");
}

IB_TEST(string_ml_string_multiple_lines)
{
    t("\"\"\"\n"
      "Roses are red\n"
      "Violets are blue\"\"\"",
        "testsuite__parse_value__string_ml_string_multiple_lines.txt");
}

IB_TEST(string_confusing_quotes_1)
{
    t("\"\"\" \\\"\"\" \"\"\"", "testsuite__parse_value__string_confusing_quotes_1.txt");
}

IB_TEST(string_confusing_quotes_2)
{
    t("\"\"\" \\\\\"\"\"", "testsuite__parse_value__string_confusing_quotes_2.txt");
}

IB_TEST(string_confusing_quotes_3)
{
    t("\"\"\"  \"\"", "testsuite__parse_value__string_confusing_quotes_3.txt");
}

IB_TEST(string_confusing_quotes_4)
{
    t("\"\"\"  \\\"\"\"", "testsuite__parse_value__string_confusing_quotes_4.txt");
}

IB_TEST(string)
{
    t("\"\"\"\n"
      "The quick brown \\\n"
      "\n"
      "\n"
      "  fox jumps over \\\n"
      "    the lazy dog.\"\"\"",
        "testsuite__parse_value__string.txt");
}

IB_TEST(string_trailing_slash_1)
{
    t("\"\"\"\\\n"
      "       \"\"\"",
        "testsuite__parse_value__string_trailing_slash_1.txt");
}

IB_TEST(string_trailing_slash_2)
{
    t("\"\"\"\n"
      "\\\n"
      "  \\\n"
      "\"\"\"",
        "testsuite__parse_value__string_trailing_slash_2.txt");
}

IB_TEST(string_trailing_slash_3)
{
    t("\"\"\"\\\n"
      "       The quick brown \\\n"
      "       fox jumps over \\\n"
      "       the lazy dog.\\\n"
      "       \"\"\"",
        "testsuite__parse_value__string_trailing_slash_3.txt");
}

IB_TEST(string_literal_path_1)
{
    t("'C:\\Users\\nodejs\\templates'", "testsuite__parse_value__string_literal_path_1.txt");
}

IB_TEST(string_literal_path_2)
{
    t("'\\\\ServerX\\admin$\\system32\\'", "testsuite__parse_value__string_literal_path_2.txt");
}

IB_TEST(string_literal_quotes)
{
    t("'Tom \"Dubs\" Preston-Werner'", "testsuite__parse_value__string_literal_quotes.txt");
}

IB_TEST(string_literal_escaped_1)
{
    t("'<\\i\\c*\\s*>'", "testsuite__parse_value__string_literal_escaped_1.txt");
}

IB_TEST(string_literal_escaped_2)
{
    t("'''I [dw]on't need \\d{2} apples'''", "testsuite__parse_value__string_literal_escaped_2.txt");
}

IB_TEST(string_literal_confusing_quotes)
{
    t("''''one_quote''''", "testsuite__parse_value__string_literal_confusing_quotes.txt");
}

IB_TEST(string_ml_string_literal_multiple_lines)
{
    t("'''\n"
      "The first newline is\n"
      "trimmed in raw strings.\n"
      "   All other whitespace\n"
      "   is preserved.\n"
      "'''",
        "testsuite__parse_value__string_ml_string_literal_multiple_lines.txt");
}

IB_TEST(string_missing_opening)
{
    t("invalid url to tqdm-4.66.0-py3-none-any.whl\"", "testsuite__parse_value__string_missing_opening.txt");
}

}  // namespace ib::toml_parser::test
