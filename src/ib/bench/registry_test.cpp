// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: the range and name tests are ported from Google Benchmark's test/benchmark_gtest.cc and
// test/benchmark_name_gtest.cc to the ib standard library (no STL); the registry tests are new.
// See docs/THIRD_PARTY.md.

#include "ib/bench/registry.hpp"
#include "ib/bench/runner.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

template <typename T, usize N>
static void assert_vals(const Vec<T>& actual, const T (&expected)[N], ib::test::Loc loc = ib::test::Loc::current())
{
    ib::assert_eq(actual.as_slice(), Slice<const T>{expected}, loc);
}

// MARK: add_range (benchmark_gtest.cc)

IB_TEST(add_range_simple)
{
    auto dst = Vec<i32>{};
    detail::add_range(dst, 1, 2, 2);
    const i32 expected[] = {1, 2};
    assert_vals(dst, expected);
}

IB_TEST(add_range_simple_64)
{
    auto dst = Vec<i64>{};
    detail::add_range(dst, i64{1}, i64{2}, 2);
    const i64 expected[] = {1, 2};
    assert_vals(dst, expected);
}

IB_TEST(add_range_advanced)
{
    auto dst = Vec<i32>{};
    detail::add_range(dst, 5, 15, 2);
    const i32 expected[] = {5, 8, 15};
    assert_vals(dst, expected);
}

IB_TEST(add_range_advanced_64)
{
    auto dst = Vec<i64>{};
    detail::add_range(dst, i64{5}, i64{15}, 2);
    const i64 expected[] = {5, 8, 15};
    assert_vals(dst, expected);
}

IB_TEST(add_range_full_range_8)
{
    auto dst = Vec<i8>{};
    detail::add_range(dst, i8{1}, num::I8::MAX, 8);
    const i8 expected[] = {1, 8, 64, 127};
    assert_vals(dst, expected);
}

IB_TEST(add_range_full_range_64)
{
    auto dst = Vec<i64>{};
    detail::add_range(dst, i64{1}, num::I64::MAX, 1024);
    const i64 expected[] = {
        1LL,
        1024LL,
        1048576LL,
        1073741824LL,
        1099511627776LL,
        1125899906842624LL,
        1152921504606846976LL,
        9223372036854775807LL,
    };
    assert_vals(dst, expected);
}

IB_TEST(add_range_negative_ranges)
{
    auto dst = Vec<i32>{};
    detail::add_range(dst, -8, 0, 2);
    const i32 expected[] = {-8, -4, -2, -1, 0};
    assert_vals(dst, expected);
}

IB_TEST(add_range_strictly_negative)
{
    auto dst = Vec<i32>{};
    detail::add_range(dst, -8, -1, 2);
    const i32 expected[] = {-8, -4, -2, -1};
    assert_vals(dst, expected);
}

IB_TEST(add_range_symmetric_negative_ranges)
{
    auto dst = Vec<i32>{};
    detail::add_range(dst, -8, 8, 2);
    const i32 expected[] = {-8, -4, -2, -1, 0, 1, 2, 4, 8};
    assert_vals(dst, expected);
}

IB_TEST(add_range_symmetric_negative_ranges_odd_mult)
{
    auto dst = Vec<i32>{};
    detail::add_range(dst, -30, 32, 5);
    const i32 expected[] = {-30, -25, -5, -1, 0, 1, 5, 25, 32};
    assert_vals(dst, expected);
}

IB_TEST(add_range_negative_ranges_asymmetric)
{
    auto dst = Vec<i32>{};
    detail::add_range(dst, -3, 5, 2);
    const i32 expected[] = {-3, -2, -1, 0, 1, 2, 4, 5};
    assert_vals(dst, expected);
}

IB_TEST(add_range_negative_ranges_large_step)
{
    // -1, 0 and 1 are always there when the range crosses zero
    auto dst = Vec<i32>{};
    detail::add_range(dst, -8, 8, 10);
    const i32 expected[] = {-8, -1, 0, 1, 8};
    assert_vals(dst, expected);
}

IB_TEST(add_range_zero_only_range)
{
    auto dst = Vec<i32>{};
    detail::add_range(dst, 0, 0, 2);
    const i32 expected[] = {0};
    assert_vals(dst, expected);
}

IB_TEST(add_range_zero_starting_range)
{
    auto dst = Vec<i32>{};
    detail::add_range(dst, 0, 2, 2);
    const i32 expected[] = {0, 1, 2};
    assert_vals(dst, expected);
}

IB_TEST(add_range_negative_range_64)
{
    auto dst = Vec<i64>{};
    detail::add_range<i64>(dst, -4, 4, 2);
    const i64 expected[] = {-4, -2, -1, 0, 1, 2, 4};
    assert_vals(dst, expected);
}

IB_TEST(add_range_negative_range_preserves_existing_order)
{
    // values that are already there keep their order when the negative values are added
    auto dst = Vec<i64>{};
    dst.push(1);
    dst.push(2);
    dst.push(3);
    detail::add_range<i64>(dst, -2, 2, 2);
    const i64 expected[] = {1, 2, 3, -2, -1, 0, 1, 2};
    assert_vals(dst, expected);
}

IB_TEST(add_range_full_negative_range_64)
{
    auto dst = Vec<i64>{};
    const auto min = num::I64::MIN;
    const auto max = num::I64::MAX;
    detail::add_range(dst, min, max, 1024);
    const i64 expected[] = {
        min,
        -1152921504606846976LL,
        -1125899906842624LL,
        -1099511627776LL,
        -1073741824LL,
        -1048576LL,
        -1024LL,
        -1LL,
        0LL,
        1LL,
        1024LL,
        1048576LL,
        1073741824LL,
        1099511627776LL,
        1125899906842624LL,
        1152921504606846976LL,
        max,
    };
    assert_vals(dst, expected);
}

IB_TEST(add_range_simple_8)
{
    auto dst = Vec<i8>{};
    detail::add_range<i8>(dst, i8{1}, i8{8}, 2);
    const i8 expected[] = {1, 2, 4, 8};
    assert_vals(dst, expected);
}

IB_TEST(create_range_matches_add_range)
{
    const i64 expected[] = {1, 8, 64, 100};
    assert_vals(bench::create_range(1, 100, 8), expected);
}

IB_TEST(create_dense_range_steps)
{
    const i64 expected[] = {3, 5, 7, 9};
    assert_vals(bench::create_dense_range(3, 10, 2), expected);

    const i64 single[] = {4};
    assert_vals(bench::create_dense_range(4, 4, 1), single);
}

// MARK: BenchmarkName (benchmark_name_gtest.cc)

IB_TEST(benchmark_name_empty)
{
    const auto name = BenchmarkName{};
    ib::assert_eq(name.str(), Str{""});
}

IB_TEST(benchmark_name_function_name)
{
    auto name = BenchmarkName{};
    name.function_name = String::from("function_name");
    ib::assert_eq(name.str(), Str{"function_name"});
}

IB_TEST(benchmark_name_function_name_and_args)
{
    auto name = BenchmarkName{};
    name.function_name = String::from("function_name");
    name.args = String::from("some_args:3/4/5");
    ib::assert_eq(name.str(), Str{"function_name/some_args:3/4/5"});
}

IB_TEST(benchmark_name_min_time)
{
    auto name = BenchmarkName{};
    name.function_name = String::from("function_name");
    name.args = String::from("some_args:3/4");
    name.min_time = String::from("min_time:3.4s");
    ib::assert_eq(name.str(), Str{"function_name/some_args:3/4/min_time:3.4s"});
}

IB_TEST(benchmark_name_min_warmup_time)
{
    auto name = BenchmarkName{};
    name.function_name = String::from("function_name");
    name.args = String::from("some_args:3/4");
    name.min_warmup_time = String::from("min_warmup_time:3.5s");
    ib::assert_eq(name.str(), Str{"function_name/some_args:3/4/min_warmup_time:3.5s"});
}

IB_TEST(benchmark_name_iterations)
{
    auto name = BenchmarkName{};
    name.function_name = String::from("function_name");
    name.min_time = String::from("min_time:3.4s");
    name.iterations = String::from("iterations:42");
    ib::assert_eq(name.str(), Str{"function_name/min_time:3.4s/iterations:42"});
}

IB_TEST(benchmark_name_repetitions)
{
    auto name = BenchmarkName{};
    name.function_name = String::from("function_name");
    name.min_time = String::from("min_time:3.4s");
    name.repetitions = String::from("repetitions:24");
    ib::assert_eq(name.str(), Str{"function_name/min_time:3.4s/repetitions:24"});
}

IB_TEST(benchmark_name_time_type)
{
    auto name = BenchmarkName{};
    name.function_name = String::from("function_name");
    name.min_time = String::from("min_time:3.4s");
    name.time_type = String::from("hammer_time");
    ib::assert_eq(name.str(), Str{"function_name/min_time:3.4s/hammer_time"});
}

IB_TEST(benchmark_name_threads)
{
    auto name = BenchmarkName{};
    name.function_name = String::from("function_name");
    name.min_time = String::from("min_time:3.4s");
    name.threads = String::from("threads:256");
    ib::assert_eq(name.str(), Str{"function_name/min_time:3.4s/threads:256"});
}

IB_TEST(benchmark_name_empty_function_name)
{
    auto name = BenchmarkName{};
    name.args = String::from("first:3/second:4");
    name.threads = String::from("threads:22");
    ib::assert_eq(name.str(), Str{"first:3/second:4/threads:22"});
}

IB_TEST(benchmark_name_clone_is_equal)
{
    auto name = BenchmarkName{};
    name.function_name = String::from("f");
    name.args = String::from("8");
    name.threads = String::from("threads:2");
    ib::assert_eq(name.clone().str(), name.str());
}

// MARK: Registry

static void noop(State&) {}

static auto expand(const Registry& reg, TimeUnit default_unit = TimeUnit::Nanosecond) -> Vec<Instance>
{
    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err, default_unit), "the registry expands");
    return instances;
}

template <usize N>
static void assert_names(const Registry& reg, const Str (&expected)[N], ib::test::Loc loc = ib::test::Loc::current())
{
    const auto instances = expand(reg);
    ib::assert_eq(instances.len(), N, loc);
    for (auto i = usize{0}; i < N; ++i)
    {
        ib::assert_eq(instances[i].name().str(), expected[i], loc);
    }
}

IB_TEST(registry_expands_in_registration_order)
{
    auto reg = Registry{};
    reg.add("first", noop).arg(1).arg(2);
    reg.add("second", noop);
    ib::assert_eq(reg.len(), 2U);

    const Str expected[] = {"first/1", "first/2", "second"};
    assert_names(reg, expected);

    const auto instances = expand(reg);
    ib::assert_eq(instances[0].family_index(), 0);
    ib::assert_eq(instances[0].per_family_instance_index(), 0);
    ib::assert_eq(instances[1].family_index(), 0);
    ib::assert_eq(instances[1].per_family_instance_index(), 1);
    ib::assert_eq(instances[2].family_index(), 1);
    ib::assert_eq(instances[2].per_family_instance_index(), 0);
}

IB_TEST(registry_suffixes_duplicate_names)
{
    auto reg = Registry{};
    reg.add("dup", noop);
    reg.add("other", noop);
    reg.add("dup", noop).arg(7);
    reg.add("dup", noop);

    const Str expected[] = {"dup", "other", "dup#1/7", "dup#2"};
    assert_names(reg, expected);
}

IB_TEST(registry_suffix_follows_a_rename)
{
    auto reg = Registry{};
    reg.add("a", noop);
    reg.add("b", noop).name("a");

    const Str expected[] = {"a", "a#1"};
    assert_names(reg, expected);
}

IB_TEST(registry_skips_disabled_benchmarks)
{
    auto reg = Registry{};
    reg.add("DISABLED_first", noop).arg(1);
    reg.add("second", noop);

    const Str expected[] = {"second"};
    assert_names(reg, expected);

    // a family that does not run does not take a family index
    const auto instances = expand(reg);
    ib::assert_eq(instances[0].family_index(), 0);
}

IB_TEST(registry_passes_the_arguments_to_the_instance)
{
    auto reg = Registry{};
    reg.add("f", noop).args(3, 5, 7);

    const Str expected[] = {"f/3/5/7"};
    const auto instances = expand(reg);
    ib::assert_eq(instances.len(), 1U);
    ib::assert_eq(instances[0].name().str(), expected[0]);

    const i64 vals[] = {3, 5, 7};
    ib::assert_eq(instances[0].args(), Slice<const i64>{vals});
}

IB_TEST(registry_names_the_arguments)
{
    auto reg = Registry{};
    const Str names[] = {"rows", "cols"};
    reg.add("grid", noop).arg_names(names).args(8, 16).arg_pair(32, 64);
    reg.add("one", noop).arg_name("n").arg(5);

    const Str partly[] = {"", "b"};
    reg.add("partly", noop).arg_names(partly).args(1, 2);

    const Str expected[] = {"grid/rows:8/cols:16", "grid/rows:32/cols:64", "one/n:5", "partly/1/b:2"};
    assert_names(reg, expected);
}

IB_TEST(registry_arg_names_without_args_make_no_instance)
{
    auto reg = Registry{};
    reg.add("named_only", noop).arg_name("n");
    reg.add("plain", noop);

    const Str expected[] = {"plain"};
    assert_names(reg, expected);
}

IB_TEST(registry_names_the_options)
{
    auto reg = Registry{};
    reg.add("a", noop).min_time(2.5);
    reg.add("b", noop).min_warmup_time(0.25);
    reg.add("c", noop).iterations(42);
    reg.add("d", noop).repeats(3);
    reg.add("e", noop).use_real_time();
    reg.add("f", noop).use_manual_time();
    reg.add("g", noop).measure_process_cpu_time();
    reg.add("h", noop).measure_process_cpu_time().use_real_time();
    reg.add("i", noop).measure_process_cpu_time().use_manual_time();
    reg.add("j", noop).threads(4);

    const Str expected[] = {
        "a/min_time:2.500",
        "b/min_warmup_time:0.250",
        "c/iterations:42",
        "d/repeats:3",
        "e/real_time",
        "f/manual_time",
        "g/process_time",
        "h/process_time/real_time",
        "i/process_time/manual_time",
        "j/threads:4",
    };
    assert_names(reg, expected);
}

IB_TEST(registry_orders_the_name_parts)
{
    auto reg = Registry{};
    reg.add("all", noop)
        .arg(8)
        .min_time(1.0)
        .min_warmup_time(0.5)
        .repeats(2)
        .measure_process_cpu_time()
        .use_real_time()
        .threads(2);

    const Str expected[] = {"all/8/min_time:1.000/min_warmup_time:0.500/repeats:2/process_time/real_time/threads:2"};
    assert_names(reg, expected);
}

IB_TEST(registry_expands_arguments_times_threads)
{
    auto reg = Registry{};
    reg.add("f", noop).arg(1).arg(2).threads(1).threads(2);

    const Str expected[] = {"f/1/threads:1", "f/1/threads:2", "f/2/threads:1", "f/2/threads:2"};
    assert_names(reg, expected);

    const auto instances = expand(reg);
    ib::assert_eq(instances[1].threads(), 2);
    ib::assert_eq(instances[3].per_family_instance_index(), 3);
}

IB_TEST(registry_thread_ranges)
{
    auto reg = Registry{};
    reg.add("pow", noop).thread_range(1, 8);
    reg.add("dense", noop).dense_thread_range(1, 6, 2);

    const Str expected[] = {
        "pow/threads:1",
        "pow/threads:2",
        "pow/threads:4",
        "pow/threads:8",
        "dense/threads:1",
        "dense/threads:3",
        "dense/threads:5",
        "dense/threads:6",
    };
    assert_names(reg, expected);
}

IB_TEST(registry_range_uses_the_multiplier)
{
    auto reg = Registry{};
    reg.add("default", noop).range(1, 100);
    reg.add("two", noop).range_multiplier(2).range(1, 8);
    reg.add("dense", noop).dense_range(4, 10, 3);

    const Str expected[] = {
        "default/1",
        "default/8",
        "default/64",
        "default/100",
        "two/1",
        "two/2",
        "two/4",
        "two/8",
        "dense/4",
        "dense/7",
        "dense/10",
    };
    assert_names(reg, expected);
}

IB_TEST(registry_ranges_form_the_product)
{
    auto reg = Registry{};
    const Tuple<i64, i64> specs[] = {{1, 2}, {3, 7}};
    reg.add("f", noop).range_multiplier(2).ranges(specs);

    // the first range turns fastest
    const Str expected[] = {"f/1/3", "f/2/3", "f/1/4", "f/2/4", "f/1/7", "f/2/7"};
    assert_names(reg, expected);
}

IB_TEST(registry_range_pair_matches_ranges)
{
    auto reg = Registry{};
    reg.add("f", noop).range_multiplier(2).range_pair(1, 2, 3, 7);

    const Str expected[] = {"f/1/3", "f/2/3", "f/1/4", "f/2/4", "f/1/7", "f/2/7"};
    assert_names(reg, expected);
}

IB_TEST(registry_args_product_of_lists)
{
    auto reg = Registry{};
    const i64 xs[] = {1, 2, 3};
    const i64 ys[] = {10};
    const i64 zs[] = {7, 9};
    const Slice<const i64> lists[] = {xs, ys, zs};
    reg.add("f", noop).args_product(lists);

    const Str expected[] = {"f/1/10/7", "f/2/10/7", "f/3/10/7", "f/1/10/9", "f/2/10/9", "f/3/10/9"};
    assert_names(reg, expected);
}

IB_TEST(registry_args_product_with_an_empty_list_adds_nothing)
{
    auto reg = Registry{};
    const i64 xs[] = {1, 2};
    const Slice<const i64> lists[] = {xs, Slice<const i64>{}};
    reg.add("f", noop).args_product(lists);

    // no combination exists, so the family is left without arguments and runs once, as upstream does
    const Str expected[] = {"f"};
    assert_names(reg, expected);
}

IB_TEST(registry_warns_about_a_very_large_family)
{
    auto reg = Registry{};
    reg.add("huge", noop).dense_range(1, 101);
    reg.add("fine", noop).dense_range(1, 100);

    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err), "the registry expands");
    ib::assert_eq(instances.len(), 201U);
    ib::assert_eq(err, Str{"The number of inputs is very large. huge will be repeated at least 101 times.\n"});
}

IB_TEST(registry_time_unit_falls_back_to_the_default)
{
    auto reg = Registry{};
    reg.add("default", noop);
    reg.add("micro", noop).unit(TimeUnit::Microsecond);
    reg.add("by_name", noop).unit("ms");

    const auto in_ns = expand(reg);
    ib::assert_(in_ns[0].time_unit() == TimeUnit::Nanosecond, "the default unit is the one passed to find");
    ib::assert_(in_ns[1].time_unit() == TimeUnit::Microsecond, "a unit that was set wins over the default");
    ib::assert_(in_ns[2].time_unit() == TimeUnit::Millisecond, "a unit can be set by name");

    const auto in_s = expand(reg, TimeUnit::Second);
    ib::assert_(in_s[0].time_unit() == TimeUnit::Second, "the default unit is the one passed to find");
    ib::assert_(in_s[1].time_unit() == TimeUnit::Microsecond, "a unit that was set wins over the default");
}

IB_TEST(registry_report_modes)
{
    auto reg = Registry{};
    reg.add("unspecified", noop);
    reg.add("report_only", noop).report_aggregates_only();
    reg.add("report_all", noop).report_aggregates_only(false);
    reg.add("display_only", noop).display_aggregates_only();
    reg.add("display_all", noop).display_aggregates_only(false);
    reg.add("both", noop).report_aggregates_only().display_aggregates_only(false);

    const auto instances = expand(reg);
    ib::assert_eq(instances[0].report_mode(), ReportMode::UNSPECIFIED);
    ib::assert_eq(instances[1].report_mode(), ReportMode::AGGREGATES_ONLY);
    ib::assert_eq(instances[2].report_mode(), ReportMode::DEFAULT);
    ib::assert_eq(instances[3].report_mode(), ReportMode::DEFAULT | ReportMode::DISPLAY_AGGREGATES_ONLY);
    ib::assert_eq(instances[4].report_mode(), ReportMode::DEFAULT);
    ib::assert_eq(instances[5].report_mode(), ReportMode::DEFAULT | ReportMode::FILE_AGGREGATES_ONLY);
}

IB_TEST(registry_copies_the_settings_to_the_instance)
{
    auto reg = Registry{};
    reg.add("f", noop)
        .min_time(1.5)
        .min_warmup_time(0.5)
        .repeats(4)
        .complexity(BigO::NLogN)
        .use_real_time()
        .measure_process_cpu_time();
    reg.add("g", noop).iterations(9).use_manual_time().complexity();

    const auto instances = expand(reg);
    ib::assert_flt_eq(instances[0].min_time(), 1.5);
    ib::assert_flt_eq(instances[0].min_warmup_time(), 0.5);
    ib::assert_eq(instances[0].repetitions(), 4);
    ib::assert_eq(instances[0].iterations(), 0);
    ib::assert_eq(instances[0].threads(), 1);
    ib::assert_(instances[0].complexity() == BigO::NLogN, "the complexity is copied");
    ib::assert_(instances[0].use_real_time(), "real time is copied");
    ib::assert_(!instances[0].use_manual_time(), "manual time is off unless asked for");
    ib::assert_(instances[0].measure_process_cpu_time(), "process CPU time is copied");

    ib::assert_eq(instances[1].iterations(), 9);
    ib::assert_eq(instances[1].repetitions(), 0);
    ib::assert_(instances[1].use_manual_time(), "manual time is copied");
    ib::assert_(instances[1].complexity() == BigO::Auto, "complexity() without an argument means the automatic fit");
}

static auto linear(ComplexityN n) -> f64
{
    return f64(n);
}

IB_TEST(registry_complexity_lambda)
{
    auto reg = Registry{};
    reg.add("f", noop).complexity(linear);

    const auto instances = expand(reg);
    ib::assert_(instances[0].complexity() == BigO::Lambda, "a curve of the caller's own is BigO::Lambda");
    ib::assert_(instances[0].complexity_lambda() == linear, "the curve is copied");
}

static void add_three_args(Benchmark& b)
{
    for (auto i = i64{0}; i < 3; ++i)
    {
        b.arg(i * 10);
    }
}

IB_TEST(registry_apply_passes_the_benchmark)
{
    auto reg = Registry{};
    reg.add("f", noop).apply(add_three_args);

    const Str expected[] = {"f/0", "f/10", "f/20"};
    assert_names(reg, expected);
}

IB_TEST(registry_getters)
{
    auto reg = Registry{};
    const Str names[] = {"x", "y"};
    auto& b = reg.add("f", noop);
    ib::assert_eq(b.get_name(), Str{"f"});
    ib::assert_eq(b.args_cnt(), -1);

    b.arg_names(names);
    ib::assert_eq(b.args_cnt(), 2);
    ib::assert_eq(b.get_arg_name(1), Str{"y"});

    b.args(1, 2);
    ib::assert_eq(b.args_cnt(), 2);
    ib::assert_(b.time_unit(TimeUnit::Millisecond) == TimeUnit::Millisecond, "no unit set: the default");
}

IB_TEST(registry_clear_removes_the_benchmarks)
{
    auto reg = Registry{};
    reg.add("f", noop);
    reg.add("g", noop);
    reg.clear();
    ib::assert_eq(reg.len(), 0U);
    ib::assert_eq(expand(reg).len(), 0U);
}

// MARK: what can be registered

// runs the first instance of `reg` for one iteration and returns its report
static auto run_once(const Registry& reg) -> Run
{
    const auto instances = expand(reg);
    ib::assert_(!instances.is_empty(), "the registry holds an instance");

    auto opts = RunOptions{};
    opts.min_time = BenchTime::of_iters(1);

    auto runner = Runner{instances[0], opts, nullptr};
    runner.do_one_repetition();
    auto results = runner.take_results();
    return results.non_aggregates[0].clone();
}

static void labelled_function(State& state, Str label, i64 number)
{
    for (auto _ : state)
    {
    }
    state.set_label(label);
    state.set_counter("number", f64(number));
}

IB_TEST(registry_runs_a_function_with_the_arguments_it_was_registered_with)
{
    auto reg = Registry{};
    reg.add("with_args", labelled_function, Str{"from the registration"}, i64{42});

    const auto run = run_once(reg);
    ib::assert_eq(run.benchmark_name(), Str{"with_args"});
    ib::assert_eq(run.report_label, Str{"from the registration"});
    ib::assert_eq(run.counters.find("number")->value, 42.0);
}

IB_TEST(registry_runs_a_lambda_that_captures)
{
    auto calls = 0;
    const auto label = String::from("captured");

    auto reg = Registry{};
    reg.add("capturing",
        [&calls, label = label.clone()](State& state)
        {
            calls += 1;
            for (auto _ : state)
            {
            }
            state.set_label(label.as_str());
        });

    const auto run = run_once(reg);
    ib::assert_eq(calls, 1);
    ib::assert_eq(run.report_label, Str{"captured"});
}

// counts its calls in the object that was registered: a copy of the one that was handed in
struct CountingBenchmark
{
    i32* calls;
    i32 own_calls = 0;

public:
    void operator()(State& state)
    {
        *calls += 1;
        own_calls += 1;
        for (auto _ : state)
        {
        }
        state.set_counter("own_calls", f64(own_calls));
    }
};

IB_TEST(registry_runs_an_object_that_can_be_called)
{
    auto calls = 0;
    auto object = CountingBenchmark{&calls};

    auto reg = Registry{};
    reg.add("object", object).iterations(1);

    // The object is copied in, and the copy is kept: it remembers the first run in the second.
    ib::assert_eq(run_once(reg).counters.find("own_calls")->value, 1.0);
    ib::assert_eq(run_once(reg).counters.find("own_calls")->value, 2.0);
    ib::assert_eq(calls, 2);
    ib::assert_eq(object.own_calls, 0);
}

IB_TEST(registry_keeps_a_lambda_without_captures_a_function)
{
    // both overloads take it, and nothing is ambiguous
    auto reg = Registry{};
    reg.add("plain",
        [](State& state)
        {
            for (auto _ : state)
            {
            }
            state.set_label("plain");
        });
    ib::assert_eq(run_once(reg).report_label, Str{"plain"});
}

IB_TEST(registry_options_chain_on_whatever_was_registered)
{
    auto reg = Registry{};
    reg.add("with_args", labelled_function, Str{"label"}, i64{7}).arg(1).arg(2).unit(TimeUnit::Microsecond);

    const Str expected[] = {"with_args/1", "with_args/2"};
    assert_names(reg, expected);
    ib::assert_(expand(reg)[0].time_unit() == TimeUnit::Microsecond, "the options are the benchmark's");
}

}  // namespace ib::bench::test
