// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: the values a switch takes are the ones of Google Benchmark's test/commandlineflags_gtest.cc, ported
// to the ib standard library (no STL); the tests of the options are new. See docs/THIRD_PARTY.md.

#include "ib/bench/cli.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

static auto parse(Slice<const Str> args, ib::test::Loc loc = ib::test::Loc::current()) -> Options
{
    auto res = bench::parse_options(args);
    if (const auto error = res.as_err())
    {
        ib::assert_(false, "the options are expected to parse, but: {} (from {})", *error, loc);
    }
    return res.unwrap_unchecked();
}

static auto parse_one(Str arg, ib::test::Loc loc = ib::test::Loc::current()) -> Options
{
    const Str args[] = {arg};
    return parse(args, loc);
}

// the message `arg` is turned down with
static auto parse_error(Str arg, ib::test::Loc loc = ib::test::Loc::current()) -> String
{
    const Str args[] = {arg};
    auto res = bench::parse_options(args);
    ib::assert_(res.is_err(), "`{}` is expected to be turned down (from {})", arg, loc);
    return mem::move(res).err().unwrap();
}

// MARK: the values of a switch (commandlineflags_gtest.cc)

IB_TEST(cli_truthy_flag_value_false)
{
    const Str values[] = {"0", "N", "n", "NO", "No", "no", "F", "f", "FALSE", "False", "false", "OFF", "Off", "off"};
    for (const auto value : values)
    {
        ib::assert_(!detail::is_truthy_flag_value(value), "`{}` reads as false", value);
    }
}

IB_TEST(cli_truthy_flag_value_true)
{
    const Str values[] = {"1", "Y", "y", "YES", "Yes", "yes", "T", "t", "TRUE", "True", "true", "ON", "On", "on"};
    for (const auto value : values)
    {
        ib::assert_(detail::is_truthy_flag_value(value), "`{}` reads as true", value);
    }
}

IB_TEST(cli_truthy_flag_value_edge_cases)
{
    // a switch without a value is on
    ib::assert_(detail::is_truthy_flag_value(""), "the empty value reads as true");

    // a single character has to be a letter or a digit
    ib::assert_(!detail::is_truthy_flag_value("-"), "`-` reads as false");
    ib::assert_(!detail::is_truthy_flag_value("?"), "`?` reads as false");

    // anything longer is true unless it is one of the three words
    ib::assert_(detail::is_truthy_flag_value("maybe"), "`maybe` reads as true");
    ib::assert_(detail::is_truthy_flag_value("00"), "`00` reads as true");
    ib::assert_(!detail::is_truthy_flag_value("oFF"), "`oFF` reads as false");
}

// MARK: parse_options

IB_TEST(cli_defaults)
{
    const auto opts = parse({});

    ib::assert_(!opts.help, "no help");
    ib::assert_(!opts.list_tests, "the benchmarks run");
    ib::assert_eq(opts.filter, Str{""});
    ib::assert_(opts.run.min_time.tag == BenchTime::Tag::Time, "the least time is a time");
    ib::assert_flt_eq(opts.run.min_time.time, 0.5);
    ib::assert_flt_eq(opts.run.min_warmup_time, 0.0);
    ib::assert_eq(opts.run.repetitions, 1);
    ib::assert_(!opts.run.report_aggregates_only, "every repetition is reported");
    ib::assert_(!opts.run.display_aggregates_only, "every repetition is displayed");
    ib::assert_(opts.format == Format::Console, "the console format");
    ib::assert_eq(opts.out, Str{""});
    ib::assert_(opts.out_format == Format::Json, "a file is JSON");
    ib::assert_(opts.color == ColorMode::No, "no colors");
    ib::assert_(!opts.counters_tabular, "counters follow the row");
    ib::assert_(opts.time_unit == TimeUnit::Nanosecond, "nanoseconds");
    ib::assert_eq(opts.context.len(), 0U);
    ib::assert_eq(opts.run.stack_offset, usize{0});
}

IB_TEST(cli_list_tests)
{
    ib::assert_(parse_one("--benchmark_list_tests").list_tests, "the bare switch is on");
    ib::assert_(parse_one("--benchmark_list_tests=true").list_tests, "=true is on");
    ib::assert_(parse_one("--benchmark_list_tests=1").list_tests, "=1 is on");
    ib::assert_(!parse_one("--benchmark_list_tests=false").list_tests, "=false is off");
    ib::assert_(!parse_one("--benchmark_list_tests=0").list_tests, "=0 is off");
    ib::assert_(!parse_one("--benchmark_list_tests=no").list_tests, "=no is off");
}

IB_TEST(cli_filter)
{
    ib::assert_eq(parse_one("--benchmark_filter=alloc/*").filter, Str{"alloc/*"});
    ib::assert_eq(parse_one("--benchmark_filter=-vec").filter, Str{"-vec"});
    ib::assert_eq(parse_one("--benchmark_filter=").filter, Str{""});

    // everything after the first '=' is the value
    ib::assert_eq(parse_one("--benchmark_filter=a=b").filter, Str{"a=b"});
}

IB_TEST(cli_min_time)
{
    {
        const auto opts = parse_one("--benchmark_min_time=2.5s");
        ib::assert_(opts.run.min_time.tag == BenchTime::Tag::Time, "`2.5s` is a time");
        ib::assert_flt_eq(opts.run.min_time.time, 2.5);
    }
    {
        // without the suffix it still is a number of seconds
        const auto opts = parse_one("--benchmark_min_time=0.25");
        ib::assert_(opts.run.min_time.tag == BenchTime::Tag::Time, "`0.25` is a time");
        ib::assert_flt_eq(opts.run.min_time.time, 0.25);
    }
    {
        const auto opts = parse_one("--benchmark_min_time=4x");
        ib::assert_(opts.run.min_time.tag == BenchTime::Tag::Iters, "`4x` is a number of iterations");
        ib::assert_eq(opts.run.min_time.iters, IterationCount{4});
    }
}

IB_TEST(cli_min_warmup_time)
{
    ib::assert_flt_eq(parse_one("--benchmark_min_warmup_time=0.75").run.min_warmup_time, 0.75);
    ib::assert_flt_eq(parse_one("--benchmark_min_warmup_time=3").run.min_warmup_time, 3.0);
    ib::assert_flt_eq(parse_one("--benchmark_min_warmup_time=0").run.min_warmup_time, 0.0);
}

IB_TEST(cli_repetitions)
{
    ib::assert_eq(parse_one("--benchmark_repetitions=1").run.repetitions, 1);
    ib::assert_eq(parse_one("--benchmark_repetitions=10").run.repetitions, 10);
    ib::assert_eq(parse_one("--benchmark_repetitions=2147483647").run.repetitions, num::I32::MAX);
}

IB_TEST(cli_aggregates_only)
{
    {
        const auto opts = parse_one("--benchmark_report_aggregates_only");
        ib::assert_(opts.run.report_aggregates_only, "the bare switch is on");
        ib::assert_(!opts.run.display_aggregates_only, "the other switch stays off");
    }
    {
        const auto opts = parse_one("--benchmark_display_aggregates_only=true");
        ib::assert_(opts.run.display_aggregates_only, "=true is on");
        ib::assert_(!opts.run.report_aggregates_only, "the other switch stays off");
    }
    ib::assert_(!parse_one("--benchmark_report_aggregates_only=false").run.report_aggregates_only, "=false is off");
    ib::assert_(!parse_one("--benchmark_display_aggregates_only=off").run.display_aggregates_only, "=off is off");
}

IB_TEST(cli_format)
{
    ib::assert_(parse_one("--benchmark_format=console").format == Format::Console, "console");
    ib::assert_(parse_one("--benchmark_format=json").format == Format::Json, "json");
    ib::assert_(parse_one("--benchmark_format=csv").format == Format::Csv, "csv");

    // the format of the file is a flag of its own
    ib::assert_(parse_one("--benchmark_format=csv").out_format == Format::Json, "the file stays JSON");
}

IB_TEST(cli_out)
{
    ib::assert_eq(parse_one("--benchmark_out=build/bench.json").out, Str{"build/bench.json"});
    ib::assert_eq(parse_one("--benchmark_out=C:\\tmp\\a b.csv").out, Str{"C:\\tmp\\a b.csv"});

    ib::assert_(parse_one("--benchmark_out_format=console").out_format == Format::Console, "console");
    ib::assert_(parse_one("--benchmark_out_format=json").out_format == Format::Json, "json");
    ib::assert_(parse_one("--benchmark_out_format=csv").out_format == Format::Csv, "csv");
    ib::assert_(parse_one("--benchmark_out_format=csv").format == Format::Console, "the display stays a console");
}

IB_TEST(cli_color)
{
    ib::assert_(parse_one("--benchmark_color=auto").color == ColorMode::Auto, "auto");
    ib::assert_(parse_one("--benchmark_color=yes").color == ColorMode::Yes, "yes");
    ib::assert_(parse_one("--benchmark_color=true").color == ColorMode::Yes, "true");
    ib::assert_(parse_one("--benchmark_color=1").color == ColorMode::Yes, "1");
    ib::assert_(parse_one("--benchmark_color=no").color == ColorMode::No, "no");
    ib::assert_(parse_one("--benchmark_color=false").color == ColorMode::No, "false");
    ib::assert_(parse_one("--benchmark_color=0").color == ColorMode::No, "0");
}

IB_TEST(cli_counters_tabular)
{
    ib::assert_(parse_one("--benchmark_counters_tabular").counters_tabular, "the bare switch is on");
    ib::assert_(parse_one("--benchmark_counters_tabular=true").counters_tabular, "=true is on");
    ib::assert_(!parse_one("--benchmark_counters_tabular=false").counters_tabular, "=false is off");
}

IB_TEST(cli_time_unit)
{
    ib::assert_(parse_one("--benchmark_time_unit=ns").time_unit == TimeUnit::Nanosecond, "ns");
    ib::assert_(parse_one("--benchmark_time_unit=us").time_unit == TimeUnit::Microsecond, "us");
    ib::assert_(parse_one("--benchmark_time_unit=ms").time_unit == TimeUnit::Millisecond, "ms");
    ib::assert_(parse_one("--benchmark_time_unit=s").time_unit == TimeUnit::Second, "s");
}

IB_TEST(cli_context)
{
    const auto opts = parse_one("--benchmark_context=branch=main");
    ib::assert_eq(opts.context.len(), 1U);
    ib::assert_eq(opts.context[0].key, Str{"branch"});
    ib::assert_eq(opts.context[0].value, Str{"main"});
}

IB_TEST(cli_context_takes_a_list_and_repeats)
{
    const Str args[] = {"--benchmark_context=os=linux,compiler=clang", "--benchmark_context=arch=x86_64"};
    const auto opts = parse(args);

    // sorted by key, wherever the pair came from
    ib::assert_eq(opts.context.len(), 3U);
    ib::assert_eq(opts.context[0].key, Str{"arch"});
    ib::assert_eq(opts.context[0].value, Str{"x86_64"});
    ib::assert_eq(opts.context[1].key, Str{"compiler"});
    ib::assert_eq(opts.context[1].value, Str{"clang"});
    ib::assert_eq(opts.context[2].key, Str{"os"});
    ib::assert_eq(opts.context[2].value, Str{"linux"});
}

IB_TEST(cli_context_key_and_value_may_be_empty)
{
    // one '=' is all a pair needs, as upstream has it
    {
        const auto opts = parse_one("--benchmark_context=note=");
        ib::assert_eq(opts.context.len(), 1U);
        ib::assert_eq(opts.context[0].key, Str{"note"});
        ib::assert_eq(opts.context[0].value, Str{""});
    }
    {
        const auto opts = parse_one("--benchmark_context==main");
        ib::assert_eq(opts.context.len(), 1U);
        ib::assert_eq(opts.context[0].key, Str{""});
        ib::assert_eq(opts.context[0].value, Str{"main"});
    }

    // and an empty list adds nothing
    ib::assert_eq(parse_one("--benchmark_context=").context.len(), 0U);
}

IB_TEST(cli_context_keeps_the_first_value_of_a_key)
{
    {
        const auto opts = parse_one("--benchmark_context=a=1,b=2,a=3");
        ib::assert_eq(opts.context.len(), 2U);
        ib::assert_eq(opts.context[0].key, Str{"a"});
        ib::assert_eq(opts.context[0].value, Str{"1"});
        ib::assert_eq(opts.context[1].key, Str{"b"});
        ib::assert_eq(opts.context[1].value, Str{"2"});
    }
    {
        const Str args[] = {"--benchmark_context=branch=main", "--benchmark_context=branch=dev"};
        const auto opts = parse(args);
        ib::assert_eq(opts.context.len(), 1U);
        ib::assert_eq(opts.context[0].value, Str{"main"});
    }
}

IB_TEST(cli_stack_offset)
{
    ib::assert_eq(parse_one("--benchmark_stack_offset=0").run.stack_offset, usize{0});
    ib::assert_eq(parse_one("--benchmark_stack_offset=48").run.stack_offset, usize{48});

    // any number of bytes will do, the stack rounds it up to what it is aligned to
    ib::assert_eq(parse_one("--benchmark_stack_offset=7").run.stack_offset, usize{7});

    // a page is the most
    ib::assert_eq(parse_one("--benchmark_stack_offset=4096").run.stack_offset, MAX_STACK_OFFSET);
}

IB_TEST(cli_help)
{
    ib::assert_(parse_one("--help").help, "--help asks for the flags");
    ib::assert_(!parse_one("--benchmark_list_tests").help, "nothing else does");
}

IB_TEST(cli_all_flags_together)
{
    const Str args[] = {
        "--benchmark_list_tests=false",
        "--benchmark_filter=alloc/*",
        "--benchmark_min_time=1s",
        "--benchmark_min_warmup_time=0.5",
        "--benchmark_repetitions=10",
        "--benchmark_report_aggregates_only",
        "--benchmark_display_aggregates_only",
        "--benchmark_format=json",
        "--benchmark_out=build/bench.csv",
        "--benchmark_out_format=csv",
        "--benchmark_color=auto",
        "--benchmark_counters_tabular",
        "--benchmark_time_unit=us",
        "--benchmark_context=branch=main",
        "--benchmark_stack_offset=32",
    };
    const auto opts = parse(args);

    ib::assert_(!opts.help, "no help");
    ib::assert_(!opts.list_tests, "the benchmarks run");
    ib::assert_eq(opts.filter, Str{"alloc/*"});
    ib::assert_(opts.run.min_time.tag == BenchTime::Tag::Time, "the least time is a time");
    ib::assert_flt_eq(opts.run.min_time.time, 1.0);
    ib::assert_flt_eq(opts.run.min_warmup_time, 0.5);
    ib::assert_eq(opts.run.repetitions, 10);
    ib::assert_(opts.run.report_aggregates_only, "only the aggregates are reported");
    ib::assert_(opts.run.display_aggregates_only, "only the aggregates are displayed");
    ib::assert_(opts.format == Format::Json, "the JSON format");
    ib::assert_eq(opts.out, Str{"build/bench.csv"});
    ib::assert_(opts.out_format == Format::Csv, "a CSV file");
    ib::assert_(opts.color == ColorMode::Auto, "colors on a terminal");
    ib::assert_(opts.counters_tabular, "counters in columns");
    ib::assert_(opts.time_unit == TimeUnit::Microsecond, "microseconds");
    ib::assert_eq(opts.context.len(), 1U);
    ib::assert_eq(opts.run.stack_offset, usize{32});
}

IB_TEST(cli_the_last_value_of_a_flag_wins)
{
    const Str args[] = {
        "--benchmark_repetitions=3", "--benchmark_format=csv", "--benchmark_repetitions=7", "--benchmark_format=json"};
    const auto opts = parse(args);
    ib::assert_eq(opts.run.repetitions, 7);
    ib::assert_(opts.format == Format::Json, "the later format");
}

// MARK: what is turned down

IB_TEST(cli_rejects_an_unknown_flag)
{
    ib::assert_eq(parse_error("--benchmark_fitler=x"), Str{"unrecognized command-line flag: --benchmark_fitler=x"});
    ib::assert_eq(parse_error("--v=2"), Str{"unrecognized command-line flag: --v=2"});
    ib::assert_eq(parse_error("alloc"), Str{"unrecognized command-line flag: alloc"});
    ib::assert_eq(parse_error("-benchmark_filter=x"), Str{"unrecognized command-line flag: -benchmark_filter=x"});
    ib::assert_eq(parse_error(""), Str{"unrecognized command-line flag: "});
}

IB_TEST(cli_rejects_a_flag_that_only_starts_like_one)
{
    // the name has to end where the flag's does
    ib::assert_eq(parse_error("--benchmark_filters=x"), Str{"unrecognized command-line flag: --benchmark_filters=x"});
    ib::assert_eq(
        parse_error("--benchmark_list_tests_now"), Str{"unrecognized command-line flag: --benchmark_list_tests_now"});
    ib::assert_eq(parse_error("--helpme"), Str{"unrecognized command-line flag: --helpme"});
}

IB_TEST(cli_rejects_a_flag_without_its_value)
{
    // only a switch may stand alone
    ib::assert_eq(parse_error("--benchmark_filter"), Str{"unrecognized command-line flag: --benchmark_filter"});
    ib::assert_eq(parse_error("--benchmark_out"), Str{"unrecognized command-line flag: --benchmark_out"});
    ib::assert_eq(
        parse_error("--benchmark_repetitions"), Str{"unrecognized command-line flag: --benchmark_repetitions"});
}

IB_TEST(cli_rejects_a_malformed_min_time)
{
    ib::assert_eq(parse_error("--benchmark_min_time=abc"),
        Str{"Malformed value passed to --benchmark_min_time: `abc`. Expected --benchmark_min_time=<integer>x or "
            "--benchmark_min_time=<float>s."});
    ib::assert_(parse_error("--benchmark_min_time=123ms").starts_with("Malformed value"), "`123ms` is no time");
    ib::assert_(parse_error("--benchmark_min_time=1z").starts_with("Malformed value"), "`1z` is no time");
    ib::assert_(parse_error("--benchmark_min_time=1hs").starts_with("Malformed value"), "`1hs` is no time");
}

IB_TEST(cli_rejects_a_bad_min_warmup_time)
{
    ib::assert_eq(parse_error("--benchmark_min_warmup_time=soon"),
        Str{"The value of flag --benchmark_min_warmup_time is expected to be a number of seconds that is not "
            "negative, but actually has value \"soon\"."});
    ib::assert_(parse_error("--benchmark_min_warmup_time=-1").starts_with("The value of flag"), "a negative time");
    ib::assert_(parse_error("--benchmark_min_warmup_time=").starts_with("The value of flag"), "no time at all");
}

IB_TEST(cli_rejects_bad_repetitions)
{
    ib::assert_eq(parse_error("--benchmark_repetitions=abc"),
        Str{"The value of flag --benchmark_repetitions is expected to be a 32-bit integer, but actually has value "
            "\"abc\"."});
    ib::assert_eq(parse_error("--benchmark_repetitions=0"),
        Str{"The value of flag --benchmark_repetitions is expected to be at least 1, but actually has value \"0\"."});

    ib::assert_(parse_error("--benchmark_repetitions=-3").ends_with("at least 1, but actually has value \"-3\"."),
        "a negative count");
    ib::assert_(parse_error("--benchmark_repetitions=1.5").contains("a 32-bit integer"), "a fraction");
    ib::assert_(parse_error("--benchmark_repetitions=").contains("a 32-bit integer"), "no count at all");
    ib::assert_(parse_error("--benchmark_repetitions=3x").contains("a 32-bit integer"), "a count with a suffix");

    // one more than fits
    ib::assert_(parse_error("--benchmark_repetitions=2147483648").contains("a 32-bit integer"), "an overflow");
    ib::assert_(parse_error("--benchmark_repetitions=99999999999").contains("a 32-bit integer"), "a large overflow");
}

IB_TEST(cli_rejects_an_unknown_format)
{
    ib::assert_eq(parse_error("--benchmark_format=xml"),
        Str{"The value of flag --benchmark_format is expected to be console, json or csv, but actually has value "
            "\"xml\"."});
    ib::assert_eq(parse_error("--benchmark_out_format=yaml"),
        Str{"The value of flag --benchmark_out_format is expected to be console, json or csv, but actually has "
            "value \"yaml\"."});

    // the names are lower case
    ib::assert_(parse_error("--benchmark_format=JSON").contains("console, json or csv"), "an upper case format");
    ib::assert_(parse_error("--benchmark_format=").contains("console, json or csv"), "no format at all");
}

IB_TEST(cli_rejects_an_empty_color)
{
    ib::assert_eq(parse_error("--benchmark_color="),
        Str{"The value of flag --benchmark_color is expected to be auto, yes or no, but actually has value \"\"."});
}

IB_TEST(cli_rejects_an_unknown_time_unit)
{
    ib::assert_eq(parse_error("--benchmark_time_unit=min"),
        Str{"The value of flag --benchmark_time_unit is expected to be ns, us, ms or s, but actually has value "
            "\"min\"."});
    ib::assert_(parse_error("--benchmark_time_unit=").contains("ns, us, ms or s"), "no unit at all");
    ib::assert_(parse_error("--benchmark_time_unit=NS").contains("ns, us, ms or s"), "an upper case unit");
}

IB_TEST(cli_rejects_a_malformed_context)
{
    ib::assert_eq(parse_error("--benchmark_context=branch"),
        Str{"The value of flag --benchmark_context is expected to be a comma-separated list of <key>=<value> "
            "strings, but actually has value \"branch\"."});

    const auto expected = Str{"The value of flag --benchmark_context is expected to be a comma-separated list"};
    ib::assert_(parse_error("--benchmark_context=a=1,b").starts_with(expected), "a list that ends in a bare key");
    ib::assert_(parse_error("--benchmark_context=a=1,").starts_with(expected), "a list that ends in a comma");
    ib::assert_(parse_error("--benchmark_context=,a=1").starts_with(expected), "a list that starts with a comma");
    ib::assert_(parse_error("--benchmark_context=a=b=c").starts_with(expected), "a pair with two '='");
}

IB_TEST(cli_rejects_a_bad_stack_offset)
{
    ib::assert_eq(parse_error("--benchmark_stack_offset=far"),
        Str{"The value of flag --benchmark_stack_offset is expected to be a number of bytes from 0 to 4096, but "
            "actually has value \"far\"."});

    const auto expected = Str{"The value of flag --benchmark_stack_offset is expected to be a number of bytes"};
    ib::assert_(parse_error("--benchmark_stack_offset=-16").starts_with(expected), "the stack does not move up");
    ib::assert_(parse_error("--benchmark_stack_offset=4097").starts_with(expected), "more than a page");
    ib::assert_(parse_error("--benchmark_stack_offset=").starts_with(expected), "no offset at all");
    ib::assert_(parse_error("--benchmark_stack_offset=1.5").starts_with(expected), "a fraction");
    ib::assert_(parse_error("--benchmark_stack_offset=16b").starts_with(expected), "an offset with a suffix");
    ib::assert_(parse_error("--benchmark_stack_offset=99999999999").starts_with(expected), "an overflow");
}

IB_TEST(cli_stops_at_the_first_bad_flag)
{
    const Str args[] = {"--benchmark_repetitions=3", "--nope", "--benchmark_format=xml"};
    auto res = bench::parse_options(args);
    ib::assert_(res.is_err(), "the unknown flag is turned down");
    ib::assert_eq(mem::move(res).err().unwrap(), Str{"unrecognized command-line flag: --nope"});
}

// MARK: usage

IB_TEST(cli_usage_names_every_flag)
{
    const auto text = bench::usage("ib-bench");

    const Str flags[] = {
        "--benchmark_list_tests",
        "--benchmark_filter",
        "--benchmark_min_time",
        "--benchmark_min_warmup_time",
        "--benchmark_repetitions",
        "--benchmark_report_aggregates_only",
        "--benchmark_display_aggregates_only",
        "--benchmark_format",
        "--benchmark_out",
        "--benchmark_out_format",
        "--benchmark_color",
        "--benchmark_counters_tabular",
        "--benchmark_context",
        "--benchmark_time_unit",
        "--benchmark_stack_offset",
    };
    for (const auto flag : flags)
    {
        ib::assert_(text.contains(flag), "the usage names {}", flag);
    }
}

IB_TEST(cli_usage_lines_up_under_the_program_name)
{
    const auto text = bench::usage("bench");

    ib::assert_(text.starts_with("bench [--benchmark_list_tests={true|false}]\n"
                                 "      [--benchmark_filter=<substring>|<glob>]\n"),
        "the flags line up: {}", text);
    ib::assert_(text.ends_with("      [--benchmark_time_unit={ns|us|ms|s}]\n"
                               "      [--benchmark_stack_offset=<bytes>]\n"),
        "the last lines end the text: {}", text);
}

}  // namespace ib::bench::test
