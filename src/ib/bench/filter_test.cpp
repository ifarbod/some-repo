// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: the filter cases are ported from Google Benchmark's test/filter_test.cc, and from the filters that
// test/CMakeLists.txt runs it with, to the ib standard library (no STL). Upstream filters with a regular
// expression, `ib::bench` with a substring or a glob, so every expression was rewritten as the pattern that
// selects the same names. The tests of `Filter` and of the glob matcher are new. See docs/THIRD_PARTY.md.

#include "ib/bench/bench.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

// MARK: the glob matcher

IB_TEST(glob_literal_matches_only_itself)
{
    ib::assert_(detail::glob_match("abc", "abc"), "the same text");
    ib::assert_(!detail::glob_match("abc", "abd"), "another last character");
    ib::assert_(!detail::glob_match("abc", "ab"), "a text that is too short");
    ib::assert_(!detail::glob_match("abc", "abcd"), "a text that is too long");
    ib::assert_(!detail::glob_match("abc", "xabc"), "a text with something in front");
    ib::assert_(!detail::glob_match("abc", "ABC"), "another case");
}

IB_TEST(glob_empty_pattern_matches_only_the_empty_text)
{
    ib::assert_(detail::glob_match("", ""), "nothing matches nothing");
    ib::assert_(!detail::glob_match("", "a"), "nothing does not match something");
}

IB_TEST(glob_question_mark_is_exactly_one_character)
{
    ib::assert_(detail::glob_match("a?c", "abc"), "one character in the middle");
    ib::assert_(detail::glob_match("a?c", "a/c"), "any character will do");
    ib::assert_(!detail::glob_match("a?c", "ac"), "no character in the middle");
    ib::assert_(!detail::glob_match("a?c", "abbc"), "two characters in the middle");
    ib::assert_(detail::glob_match("???", "abc"), "three of them");
    ib::assert_(!detail::glob_match("???", "ab"), "one too many");
    ib::assert_(!detail::glob_match("?", ""), "it does not match nothing");
}

IB_TEST(glob_star_is_any_run_of_characters)
{
    ib::assert_(detail::glob_match("*", ""), "the empty run");
    ib::assert_(detail::glob_match("*", "anything at all"), "any run");
    ib::assert_(detail::glob_match("a*", "a"), "nothing after the prefix");
    ib::assert_(detail::glob_match("a*", "abc"), "something after the prefix");
    ib::assert_(!detail::glob_match("a*", "ba"), "the prefix has to be in front");
    ib::assert_(detail::glob_match("*c", "c"), "nothing before the suffix");
    ib::assert_(detail::glob_match("*c", "abc"), "something before the suffix");
    ib::assert_(!detail::glob_match("*c", "cb"), "the suffix has to be at the end");
    ib::assert_(detail::glob_match("a*c", "ac"), "nothing in between");
    ib::assert_(detail::glob_match("a*c", "abbbc"), "something in between");
    ib::assert_(!detail::glob_match("a*c", "abbb"), "the end is missing");
}

IB_TEST(glob_star_crosses_the_slashes_of_a_name)
{
    // a benchmark name is no path: "alloc/*" is everything below "alloc/"
    ib::assert_(detail::glob_match("alloc/*", "alloc/vec/push/4096"), "the whole rest of the name");
    ib::assert_(detail::glob_match("*/push/*", "alloc/vec/push/4096"), "a part in the middle");
    ib::assert_(!detail::glob_match("alloc/*", "collections/alloc/x"), "the prefix has to be in front");
}

IB_TEST(glob_star_tries_again_after_a_false_start)
{
    // the first "b" after the star is not the one the pattern ends with
    ib::assert_(detail::glob_match("a*b", "abab"), "the star grows past the first b");
    ib::assert_(detail::glob_match("*ab", "aaab"), "the star grows until the rest fits");
    ib::assert_(detail::glob_match("a*b*c", "aXbXbXc"), "two stars");
    ib::assert_(!detail::glob_match("a*b*c", "aXbXbX"), "two stars and no end");
    ib::assert_(detail::glob_match("*a*b*c*", "__a__b__c__"), "stars all around");
    ib::assert_(!detail::glob_match("*a*b*c*", "__a__c__b__"), "the order matters");
    ib::assert_(detail::glob_match("*?c", "abc"), "a star and then a single character");
    ib::assert_(!detail::glob_match("*?c", "c"), "the single character needs one");
}

IB_TEST(glob_stars_in_a_row_are_one)
{
    ib::assert_(detail::glob_match("**", ""), "two stars and nothing");
    ib::assert_(detail::glob_match("a**c", "abc"), "two stars in the middle");
    ib::assert_(detail::glob_match("ab***", "ab"), "stars at the end match nothing");
}

// MARK: Filter

IB_TEST(filter_default_selects_everything)
{
    const auto filter = Filter{};
    ib::assert_(filter.matches("BM_Foo"), "a name");
    ib::assert_(filter.matches(""), "even the empty one");
}

IB_TEST(filter_empty_and_all_select_everything)
{
    ib::assert_(Filter::parse("").matches("BM_Foo"), "the empty pattern");
    ib::assert_(Filter::parse("all").matches("BM_Foo"), "`all`");

    // only the whole word is special
    ib::assert_(!Filter::parse("alls").matches("BM_Foo"), "`alls` is a substring like any other");
    ib::assert_(Filter::parse("alls").matches("walls"), "and matches where it occurs");
}

IB_TEST(filter_without_a_wildcard_is_a_substring)
{
    const auto filter = Filter::parse("vec");
    ib::assert_(filter.matches("vec"), "the pattern itself");
    ib::assert_(filter.matches("alloc/vec/push"), "in the middle");
    ib::assert_(filter.matches("vector"), "in front");
    ib::assert_(filter.matches("my_vec"), "at the end");
    ib::assert_(!filter.matches("alloc/string/push"), "not there");
    ib::assert_(!filter.matches("alloc/Vec/push"), "the case matters");
}

IB_TEST(filter_with_a_wildcard_matches_the_whole_name)
{
    const auto star = Filter::parse("alloc/*");
    ib::assert_(star.matches("alloc/vec/push"), "the prefix");
    ib::assert_(!star.matches("bench/alloc/vec"), "not anywhere else");

    const auto question = Filter::parse("vec/?");
    ib::assert_(question.matches("vec/8"), "one character");
    ib::assert_(!question.matches("vec/64"), "not two");
    ib::assert_(!question.matches("alloc/vec/8"), "and nothing in front");
}

IB_TEST(filter_leading_minus_turns_the_selection_around)
{
    const auto substring = Filter::parse("-vec");
    ib::assert_(!substring.matches("alloc/vec/push"), "what has the substring is left out");
    ib::assert_(substring.matches("alloc/string/push"), "what does not have it is selected");

    const auto glob = Filter::parse("-alloc/*");
    ib::assert_(!glob.matches("alloc/vec/push"), "what the glob matches is left out");
    ib::assert_(glob.matches("sync/mutex/lock"), "what it does not match is selected");

    // the negation of everything is nothing
    ib::assert_(!Filter::parse("-").matches("BM_Foo"), "`-` selects nothing");
    ib::assert_(!Filter::parse("-*").matches("BM_Foo"), "`-*` selects nothing");

    // only the first minus is the negation
    ib::assert_(Filter::parse("--x").matches("a"), "`--x` leaves out the names with `-x`");
    ib::assert_(!Filter::parse("--x").matches("a-x"), "`--x` leaves out the names with `-x`");
}

IB_TEST(filter_minus_all_is_no_special_word)
{
    // as upstream: `-all` leaves out the names with "all" in them
    const auto filter = Filter::parse("-all");
    ib::assert_(!filter.matches("alloc/vec/push"), "a name with `all`");
    ib::assert_(filter.matches("sync/mutex/lock"), "a name without");
}

// MARK: Registry::find with a filter

static void noop(State&) {}

static auto select(const Registry& reg, Str filter) -> Vec<Instance>
{
    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err, TimeUnit::Nanosecond, Filter::parse(filter)), "the registry expands");
    return instances;
}

IB_TEST(filter_applies_to_the_full_name_of_an_instance)
{
    auto reg = Registry{};
    reg.add("vec/push", noop).arg(8).arg(64).arg(512);
    reg.add("vec/pop", noop).arg(8).arg(64);

    {
        const auto instances = select(reg, "*/64");
        ib::assert_eq(instances.len(), 2U);
        ib::assert_eq(instances[0].name().str(), Str{"vec/push/64"});
        ib::assert_eq(instances[1].name().str(), Str{"vec/pop/64"});
    }
    {
        const auto instances = select(reg, "push");
        ib::assert_eq(instances.len(), 3U);
    }
    {
        const auto instances = select(reg, "-push");
        ib::assert_eq(instances.len(), 2U);
        ib::assert_eq(instances[0].name().str(), Str{"vec/pop/8"});
    }
}

IB_TEST(filter_numbers_what_is_left)
{
    auto reg = Registry{};
    reg.add("first", noop).arg(1).arg(2).arg(3);
    reg.add("second", noop).arg(1).arg(2).arg(3);
    reg.add("third", noop).arg(1).arg(2).arg(3);

    // an instance is numbered by its place among the selected instances of its family
    const auto tail = select(reg, "-*/1");
    ib::assert_eq(tail.len(), 6U);
    ib::assert_eq(tail[0].name().str(), Str{"first/2"});
    ib::assert_eq(tail[0].family_index(), 0);
    ib::assert_eq(tail[0].per_family_instance_index(), 0);
    ib::assert_eq(tail[1].name().str(), Str{"first/3"});
    ib::assert_eq(tail[1].family_index(), 0);
    ib::assert_eq(tail[1].per_family_instance_index(), 1);

    // a family is numbered once it is known to run: without the first one, the second is family 0
    const auto last_two = select(reg, "-first");
    ib::assert_eq(last_two.len(), 6U);
    ib::assert_eq(last_two[0].name().str(), Str{"second/1"});
    ib::assert_eq(last_two[0].family_index(), 0);
    ib::assert_eq(last_two[3].name().str(), Str{"third/1"});
    ib::assert_eq(last_two[3].family_index(), 1);
}

IB_TEST(filter_sees_the_suffix_of_a_duplicate_name)
{
    auto reg = Registry{};
    reg.add("same", noop);
    reg.add("same", noop);
    reg.add("same", noop);

    const auto instances = select(reg, "same#2");
    ib::assert_eq(instances.len(), 1U);
    ib::assert_eq(instances[0].name().str(), Str{"same#2"});
}

IB_TEST(filter_does_not_bring_back_a_disabled_benchmark)
{
    auto reg = Registry{};
    reg.add("DISABLED_slow", noop);
    reg.add("fast", noop);

    ib::assert_eq(select(reg, "DISABLED_*").len(), 0U);
    ib::assert_eq(select(reg, "slow").len(), 0U);
    ib::assert_eq(select(reg, "-fast").len(), 0U);
}

// MARK: filter_test.cc

// counts what it is handed, and hands it on to a console reporter
struct FilterTestReporter
{
    ConsoleReporter console;
    usize count = 0;
    i64 max_family_index = 0;

public:
    auto report_context(const Context& context) -> bool { return console.report_context(context); }

    void report_runs(Slice<const Run> reports)
    {
        count += 1;
        max_family_index = cmp::max(max_family_index, reports[0].family_index);
        console.report_runs(reports);
    }

    void finalize() { console.finalize(); }

    void list(Slice<const Instance> benchmarks) { console.list(benchmarks); }
};

static void no_prefix(State& state)
{
    for (auto _ : state)
    {
    }
}

static void bm_foo(State& state)
{
    for (auto _ : state)
    {
    }
}

static void bm_bar(State& state)
{
    for (auto _ : state)
    {
    }
}

static void bm_foo_bar(State& state)
{
    for (auto _ : state)
    {
    }
}

static void bm_foo_ba(State& state)
{
    for (auto _ : state)
    {
    }
}

// Runs the five benchmarks of upstream's test with `filter`, then lists them with it, and checks that `expected`
// of them were selected, reported, and numbered without a gap.
static void check_filter(Str filter, usize expected, ib::test::Loc loc = ib::test::Loc::current())
{
    const bool modes[] = {false, true};
    for (const auto list_only : modes)
    {
        auto reg = Registry{};
        reg.add("NoPrefix", no_prefix);
        reg.add("BM_Foo", bm_foo);
        reg.add("BM_Bar", bm_bar);
        reg.add("BM_FooBar", bm_foo_bar);
        reg.add("BM_FooBa", bm_foo_ba);

        auto out = String{};
        auto err = String{};
        auto reporter = FilterTestReporter{ConsoleReporter{Sink{out}, Sink{err}}};

        // upstream runs each benchmark for a hundredth of a second, one iteration does for counting reports
        auto options = Options{};
        options.filter = String::from(filter);
        options.list_tests = list_only;
        options.run.min_time = BenchTime::of_iters(1);

        const auto returned_count =
            bench::run_specified_benchmarks(options, reg, Context{}, Dyn<Reporter>{reporter}, nullptr, Sink{err});
        ib::assert_eq(returned_count, expected, loc);

        const auto expected_reports = list_only ? usize{0} : expected;
        ib::assert_eq(reporter.count, expected_reports, loc);

        const auto num_families = reporter.count == 0 ? usize{0} : usize(1 + reporter.max_family_index);
        ib::assert_eq(num_families, expected_reports, loc);
    }
}

// upstream: "Foo"
IB_TEST(filter_simple)
{
    check_filter("Foo", 3);
}

// upstream: "-Foo"
IB_TEST(filter_simple_negative)
{
    check_filter("-Foo", 2);
}

// upstream: "BM_.*", which as a regular expression matches anywhere in the name
IB_TEST(filter_suffix)
{
    check_filter("BM_", 4);
}

// upstream: "-BM_.*"
IB_TEST(filter_suffix_negative)
{
    check_filter("-BM_", 1);
}

// upstream: ".*"
IB_TEST(filter_all)
{
    check_filter("*", 5);
}

// upstream: "-.*"
IB_TEST(filter_all_negative)
{
    check_filter("-*", 0);
}

// upstream: ""
IB_TEST(filter_blank)
{
    check_filter("", 5);
}

// upstream: "-"
IB_TEST(filter_blank_negative)
{
    check_filter("-", 0);
}

// upstream: "monkey"
IB_TEST(filter_none)
{
    check_filter("monkey", 0);
}

// upstream: "-monkey"
IB_TEST(filter_none_negative)
{
    check_filter("-monkey", 5);
}

// upstream: ".*Foo.*"
IB_TEST(filter_wildcard)
{
    check_filter("*Foo*", 3);
}

// upstream: "-.*Foo.*"
IB_TEST(filter_wildcard_negative)
{
    check_filter("-*Foo*", 2);
}

// upstream: "^BM_.*"
IB_TEST(filter_begin)
{
    check_filter("BM_*", 4);
}

// upstream: "-^BM_.*"
IB_TEST(filter_begin_negative)
{
    check_filter("-BM_*", 1);
}

// upstream: "^N"
IB_TEST(filter_begin2)
{
    check_filter("N*", 1);
}

// upstream: "-^N"
IB_TEST(filter_begin2_negative)
{
    check_filter("-N*", 4);
}

// upstream: ".*Ba$"
IB_TEST(filter_end)
{
    check_filter("*Ba", 1);
}

// upstream: "-.*Ba$"
IB_TEST(filter_end_negative)
{
    check_filter("-*Ba", 4);
}

// MARK: what the user is told

IB_TEST(filter_that_selects_nothing_says_so)
{
    auto reg = Registry{};
    reg.add("BM_Foo", bm_foo);

    auto out = String{};
    auto err = String{};
    auto reporter = FilterTestReporter{ConsoleReporter{Sink{out}, Sink{err}}};

    auto options = Options{};
    options.filter = String::from("monkey");
    options.run.min_time = BenchTime::of_iters(1);

    const auto selected =
        bench::run_specified_benchmarks(options, reg, Context{}, Dyn<Reporter>{reporter}, nullptr, Sink{err});
    ib::assert_eq(selected, 0U);
    ib::assert_eq(err, Str{"Failed to match any benchmarks against filter: monkey\n"});
    ib::assert_eq(out, Str{""});
    ib::assert_eq(reporter.count, 0U);
}

IB_TEST(filter_list_prints_the_selected_names)
{
    auto reg = Registry{};
    reg.add("NoPrefix", no_prefix);
    reg.add("BM_Foo", bm_foo).arg(1).arg(2);
    reg.add("BM_Bar", bm_bar);

    auto out = String{};
    auto err = String{};
    auto reporter = FilterTestReporter{ConsoleReporter{Sink{out}, Sink{err}}};

    auto options = Options{};
    options.filter = String::from("BM_*");
    options.list_tests = true;

    const auto selected =
        bench::run_specified_benchmarks(options, reg, Context{}, Dyn<Reporter>{reporter}, nullptr, Sink{err});
    ib::assert_eq(selected, 3U);
    ib::assert_eq(out, Str{"BM_Foo/1\nBM_Foo/2\nBM_Bar\n"});
    ib::assert_eq(err, Str{""});
}

}  // namespace ib::bench::test
