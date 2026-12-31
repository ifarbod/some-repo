// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/register_benchmark_test.cc to the ib standard library (no STL).
// The benchmarks take their time on clocks that only they move. Upstream registers with the registry of its
// process and clears it; here that registry is shared with every other test file, so the tests register with
// one of their own, which is the same code. What BENCHMARK and BENCHMARK_NAMED register is spelled out there,
// and BENCHMARK_NAMED itself has a test of its own. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// a benchmark that is expected to run, and the label it is expected to report
struct RegisterCase
{
    Str name;
    Str label = "";
};

// Checks that the reports of `suite` are the ones of `expected`, in order.
static void check_registered_runs(
    const golden::Suite& suite, Slice<const RegisterCase> expected, ib::test::Loc loc = ib::test::Loc::current())
{
    for (auto i = usize{0}; i < cmp::min(suite.runs.len(), expected.len()); ++i)
    {
        const auto& run = suite.runs[i];
        ib::assert_(run.benchmark_name() == expected[i].name, "expected `{}`, got `{}` (from {})", expected[i].name,
            run.benchmark_name(), loc);

        // a case without a label expects that there is none
        ib::assert_(run.report_label == expected[i].label, "expected the label `{}`, got `{}` (from {})",
            expected[i].label, run.report_label, loc);
    }
    ib::assert_eq(suite.runs.len(), expected.len(), loc);
}

// MARK: registering with no additional arguments

static void bm_function(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

// MARK: registering with additional arguments

static void bm_extra_args(State& st, Str label)
{
    for (auto _ : st)
    {
        golden::spend_iteration();
    }
    st.set_label(label);
}

static void register_from_function(Registry& reg)
{
    const Tuple<Str, Str> cases[] = {{"test1", "One"}, {"test2", "Two"}, {"test3", "Three"}};
    for (const auto& name_label : cases)
    {
        const auto& name = name_label.get<0>();
        const auto& label = name_label.get<1>();
        reg.add(name, &bm_extra_args, label);
    }
}

// MARK: a disabled benchmark

static auto disabled_calls() -> i32&
{
    static auto calls = 0;
    return calls;
}

static void disabled_bm_function(State& state)
{
    disabled_calls() += 1;
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

// MARK: BENCHMARK_NAMED

// the registry the macros of this file fill
static auto named_registry() -> Registry&
{
    static auto reg = Registry{};
    return reg;
}

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#undef IB_BENCH_REGISTRY
#define IB_BENCH_REGISTRY named_registry()
// NOLINTEND(cppcoreguidelines-macro-usage)

static void bm_named(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}
BENCHMARK_NAMED(bm_named, variant_a);
BENCHMARK_NAMED(bm_named, variant_b);
BENCHMARK_NAMED(bm_named, variant_c).threads(2);

// MARK: registering different kinds of callables

struct CustomFixture
{
    void operator()(State& st)
    {
        for (auto _ : st)
        {
            golden::spend_iteration();
        }
    }
};

static void register_at_runtime(Registry& reg, Vec<RegisterCase>& cases)
{
    {
        auto fx = CustomFixture{};
        reg.add("custom_fixture", fx);
        cases.push(RegisterCase{"custom_fixture"});
    }
    {
        const auto x = Str{"42"};
        const auto capturing_lam = [=](State& st)
        {
            for (auto _ : st)
            {
                golden::spend_iteration();
            }
            st.set_label(x);
        };
        reg.add("lambda_benchmark", capturing_lam);
        cases.push(RegisterCase{"lambda_benchmark", x});
    }
}

// Everything upstream's file registers before its `main` runs, in its order.
static void register_at_start(Registry& reg, Vec<RegisterCase>& cases)
{
    // BENCHMARK(BM_function), and the same function once more by hand
    reg.add("BM_function", bm_function);
    reg.add("BM_function_manual_registration", bm_function);
    cases.push(RegisterCase{"BM_function"});
    cases.push(RegisterCase{"BM_function_manual_registration"});

    register_from_function(reg);
    cases.push(RegisterCase{"test1", "One"});
    cases.push(RegisterCase{"test2", "Two"});
    cases.push(RegisterCase{"test3", "Three"});

    // no cases for these two: they are not expected to run
    reg.add("DISABLED_BM_function", disabled_bm_function);
    reg.add("DISABLED_BM_function_manual", disabled_bm_function);

    // what BENCHMARK_NAMED(BM_named, variant_a) and its two siblings register
    reg.add("BM_named/variant_a", bm_named);
    reg.add("BM_named/variant_b", bm_named);
    reg.add("BM_named/variant_c", bm_named).threads(2);
    cases.push(RegisterCase{"BM_named/variant_a"});
    cases.push(RegisterCase{"BM_named/variant_b"});
    cases.push(RegisterCase{"BM_named/variant_c/threads:2"});
}

// MARK: the tests

// Test that all benchmarks, registered at either during static init or runtime, are run and the results are
// passed to the reporter.
IB_TEST(register_benchmark_runs_everything_that_was_registered)
{
    auto suite = golden::Suite{};
    auto expected = Vec<RegisterCase>{};
    disabled_calls() = 0;

    register_at_start(suite.reg, expected);
    register_at_runtime(suite.reg, expected);

    // what upstream's test lists
    const Str upstream[] = {
        "BM_function",
        "BM_function_manual_registration",
        "test1",
        "test2",
        "test3",
        "BM_named/variant_a",
        "BM_named/variant_b",
        "BM_named/variant_c/threads:2",
        "custom_fixture",
        "lambda_benchmark",
    };
    suite.expect_upstream_names(upstream);

    suite.run();

    ib::assert_eq(suite.ran, expected.len());
    check_registered_runs(suite, expected.as_slice());
    ib::assert_eq(disabled_calls(), 0);
}

// Test that `clear` removes all previously registered benchmarks. Also test that new benchmarks can be
// registered and ran afterwards.
IB_TEST(register_benchmark_clear_removes_everything)
{
    auto suite = golden::Suite{};
    auto expected = Vec<RegisterCase>{};

    register_at_start(suite.reg, expected);
    ib::assert_(!expected.is_empty(), "must have at least one registered benchmark");
    ib::assert_gt(suite.reg.len(), 0U);

    expected.clear();
    suite.reg.clear();
    ib::assert_eq(suite.reg.len(), 0U);

    suite.run();
    ib::assert_eq(suite.ran, 0U);
    ib::assert_(suite.runs.is_empty(), "nothing is reported when nothing is registered");
    ib::assert_(suite.remarks.as_str().starts_with("Failed to match any benchmarks against filter"),
        "the run says that it found nothing: `{}`", suite.remarks);

    register_at_runtime(suite.reg, expected);
    suite.run();
    ib::assert_eq(suite.ran, expected.len());
    check_registered_runs(suite, expected.as_slice());
}

// Verifies the name format "func/test_case_name" and that chaining works. The function is called what functions
// are called here, which is where the names differ from upstream's "BM_named/...".
IB_TEST(register_benchmark_named_macro)
{
    auto suite = golden::Suite{};
    suite.use(named_registry());

    const Str names[] = {
        "bm_named/variant_a",
        "bm_named/variant_b",
        "bm_named/variant_c/threads:2",
    };
    suite.expect_upstream_names(names);

    suite.run();

    const RegisterCase expected[] = {
        {"bm_named/variant_a"},
        {"bm_named/variant_b"},
        {"bm_named/variant_c/threads:2"},
    };
    ib::assert_eq(suite.ran, 3U);
    check_registered_runs(suite, expected);
    ib::assert_eq(suite.runs[2].threads, i64{2});
}

}  // namespace ib::bench::test
