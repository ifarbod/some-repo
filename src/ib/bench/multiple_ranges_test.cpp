// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/multiple_ranges_test.cc and test/args_product_test.cc to the ib
// standard library (no STL). The benchmarks take their time on clocks that only they move. Upstream's fixtures
// print the argument sets they saw when those are not the expected ones; here the tests compare them, and the
// instances with the ones upstream lists. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// a set of arguments a benchmark was run with: up to four of them, the rest zero
struct ArgSet
{
    i64 args[4];

    auto operator==(const ArgSet& other) const -> bool = default;
};

// Whether every set of `expected` is in `actual` and the other way round: upstream compares two sets, the
// order and how often a set was seen do not matter.
static void assert_same_arg_sets(
    Slice<const ArgSet> actual, Slice<const ArgSet> expected, ib::test::Loc loc = ib::test::Loc::current())
{
    const auto has = [](Slice<const ArgSet> sets, const ArgSet& wanted)
    {
        for (const auto& set : sets)
        {
            if (set == wanted)
            {
                return true;
            }
        }
        return false;
    };

    for (const auto& set : expected)
    {
        ib::assert_(has(actual, set), "no benchmark was run with {}, {}, {}, {} (from {})", set.args[0], set.args[1],
            set.args[2], set.args[3], loc);
    }
    for (const auto& set : actual)
    {
        ib::assert_(has(expected, set), "a benchmark was run with {}, {}, {}, {} (from {})", set.args[0], set.args[1],
            set.args[2], set.args[3], loc);
    }
}

// what one turn of a "spin" loop takes
static constexpr f64 RANGES_SPIN = 1.0 / 1048576.0;

// MARK: multiple_ranges_test.cc

// The macros of this file register with registries of its own, one for each of upstream's two files, which are
// programs of their own there.
static auto multiple_ranges_registry() -> Registry&
{
    static auto reg = Registry{};
    return reg;
}

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#undef IB_BENCH_REGISTRY
#define IB_BENCH_REGISTRY multiple_ranges_registry()
// NOLINTEND(cppcoreguidelines-macro-usage)

static auto multiple_ranges_seen() -> Vec<ArgSet>&
{
    static auto seen = Vec<ArgSet>{};
    return seen;
}

struct MultipleRangesFixture : Fixture
{
    void set_up(State& state)
    {
        multiple_ranges_seen().push(ArgSet{{state.range(0), state.range(1), state.range(2), 0}});
    }
};

BENCHMARK_DEFINE_F(MultipleRangesFixture, Empty)(State& state)
{
    for (auto _ : state)
    {
        const auto product = state.range(0) * state.range(1) * state.range(2);
        golden::spend(f64(product) * RANGES_SPIN, f64(product) * RANGES_SPIN);
    }
}

static const Tuple<i64, i64> MULTIPLE_RANGES[] = {{1, 2}, {3, 7}, {5, 15}};
BENCHMARK_REGISTER_F(MultipleRangesFixture, Empty).range_multiplier(2).ranges(MULTIPLE_RANGES).args(7, 6, 3);

static void bm_check_default_argument(State& state)
{
    // Test that the 'range()' without an argument is the same as 'range(0)'.
    ib::assert_eq(state.range(), state.range(0));
    ib::assert_ne(state.range(), state.range(1));
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

static void bm_multiple_ranges(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

static const Tuple<i64, i64> DEFAULT_ARGUMENT_RANGES[] = {{1, 5}, {6, 10}};
static const Tuple<i64, i64> SINGLE_VALUE_RANGES[] = {{5, 5}, {6, 6}};
BENCHMARK(bm_check_default_argument).name("BM_CheckDefaultArgument").ranges(DEFAULT_ARGUMENT_RANGES);
BENCHMARK(bm_multiple_ranges).name("BM_MultipleRanges").ranges(SINGLE_VALUE_RANGES);

static void run_multiple_ranges(golden::Suite& suite)
{
    multiple_ranges_seen().clear();

    suite.use(multiple_ranges_registry());
    suite.run();
}

static auto multiple_ranges_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{};
    static const auto ran = (run_multiple_ranges(suite), true);
    static_cast<void>(ran);
    return suite;
}

IB_TEST(multiple_ranges_registers_what_upstream_registers)
{
    const Str expected[] = {
        "MultipleRangesFixture/Empty/1/3/5",
        "MultipleRangesFixture/Empty/2/3/5",
        "MultipleRangesFixture/Empty/1/4/5",
        "MultipleRangesFixture/Empty/2/4/5",
        "MultipleRangesFixture/Empty/1/7/5",
        "MultipleRangesFixture/Empty/2/7/5",
        "MultipleRangesFixture/Empty/1/3/8",
        "MultipleRangesFixture/Empty/2/3/8",
        "MultipleRangesFixture/Empty/1/4/8",
        "MultipleRangesFixture/Empty/2/4/8",
        "MultipleRangesFixture/Empty/1/7/8",
        "MultipleRangesFixture/Empty/2/7/8",
        "MultipleRangesFixture/Empty/1/3/15",
        "MultipleRangesFixture/Empty/2/3/15",
        "MultipleRangesFixture/Empty/1/4/15",
        "MultipleRangesFixture/Empty/2/4/15",
        "MultipleRangesFixture/Empty/1/7/15",
        "MultipleRangesFixture/Empty/2/7/15",
        "MultipleRangesFixture/Empty/7/6/3",
        "BM_CheckDefaultArgument/1/6",
        "BM_CheckDefaultArgument/5/6",
        "BM_CheckDefaultArgument/1/8",
        "BM_CheckDefaultArgument/5/8",
        "BM_CheckDefaultArgument/1/10",
        "BM_CheckDefaultArgument/5/10",
        "BM_MultipleRanges/5/6",
    };
    multiple_ranges_suite().expect_upstream_names(expected);
}

IB_TEST(multiple_ranges_run_with_every_combination)
{
    // every instance ran, and the assertions in the benchmark that checks the default argument held
    const auto& suite = multiple_ranges_suite();
    ib::assert_eq(suite.runs.len(), 26U);
    for (const auto& run : suite.runs)
    {
        ib::assert_(run.skipped == Skipped::No, "`{}` ran", run.benchmark_name());
    }

    const ArgSet expected[] = {
        {{1, 3, 5, 0}},
        {{1, 3, 8, 0}},
        {{1, 3, 15, 0}},
        {{2, 3, 5, 0}},
        {{2, 3, 8, 0}},
        {{2, 3, 15, 0}},
        {{1, 4, 5, 0}},
        {{1, 4, 8, 0}},
        {{1, 4, 15, 0}},
        {{2, 4, 5, 0}},
        {{2, 4, 8, 0}},
        {{2, 4, 15, 0}},
        {{1, 7, 5, 0}},
        {{1, 7, 8, 0}},
        {{1, 7, 15, 0}},
        {{2, 7, 5, 0}},
        {{2, 7, 8, 0}},
        {{2, 7, 15, 0}},
        {{7, 6, 3, 0}},
    };
    assert_same_arg_sets(multiple_ranges_seen().as_slice(), expected);
}

// MARK: args_product_test.cc

static auto args_product_registry() -> Registry&
{
    static auto reg = Registry{};
    return reg;
}

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#undef IB_BENCH_REGISTRY
#define IB_BENCH_REGISTRY args_product_registry()
// NOLINTEND(cppcoreguidelines-macro-usage)

static auto args_product_seen() -> Vec<ArgSet>&
{
    static auto seen = Vec<ArgSet>{};
    return seen;
}

struct ArgsProductFixture : Fixture
{
    void set_up(State& state)
    {
        args_product_seen().push(ArgSet{{state.range(0), state.range(1), state.range(2), state.range(3)}});
    }
};

BENCHMARK_DEFINE_F(ArgsProductFixture, Empty)(State& state)
{
    for (auto _ : state)
    {
        // the first set has a zero in it, and a benchmark that takes no time at all never ends
        const auto product = state.range(0) * state.range(1) * state.range(2) * state.range(3);
        const auto turns = f64(product) + 1.0;
        golden::spend(turns * RANGES_SPIN, turns * RANGES_SPIN);
    }
}

static const i64 PRODUCT_FIRST[] = {1, 2};
static const i64 PRODUCT_SECOND[] = {15};
static const i64 PRODUCT_THIRD[] = {3, 7, 10};
static const i64 PRODUCT_FOURTH[] = {8, 9};
static const Slice<const i64> PRODUCT_LISTS[] = {PRODUCT_FIRST, PRODUCT_SECOND, PRODUCT_THIRD, PRODUCT_FOURTH};

BENCHMARK_REGISTER_F(ArgsProductFixture, Empty).args(0, 100, 2000, 30000).args_product(PRODUCT_LISTS).args(4, 5, 6, 11);

static void run_args_product(golden::Suite& suite)
{
    args_product_seen().clear();

    suite.use(args_product_registry());
    suite.run();
}

static auto args_product_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{};
    static const auto ran = (run_args_product(suite), true);
    static_cast<void>(ran);
    return suite;
}

IB_TEST(args_product_registers_what_upstream_registers)
{
    const Str expected[] = {
        "ArgsProductFixture/Empty/0/100/2000/30000",
        "ArgsProductFixture/Empty/1/15/3/8",
        "ArgsProductFixture/Empty/2/15/3/8",
        "ArgsProductFixture/Empty/1/15/7/8",
        "ArgsProductFixture/Empty/2/15/7/8",
        "ArgsProductFixture/Empty/1/15/10/8",
        "ArgsProductFixture/Empty/2/15/10/8",
        "ArgsProductFixture/Empty/1/15/3/9",
        "ArgsProductFixture/Empty/2/15/3/9",
        "ArgsProductFixture/Empty/1/15/7/9",
        "ArgsProductFixture/Empty/2/15/7/9",
        "ArgsProductFixture/Empty/1/15/10/9",
        "ArgsProductFixture/Empty/2/15/10/9",
        "ArgsProductFixture/Empty/4/5/6/11",
    };
    args_product_suite().expect_upstream_names(expected);
}

IB_TEST(args_product_runs_with_every_combination)
{
    const auto& suite = args_product_suite();
    ib::assert_eq(suite.runs.len(), 14U);
    for (const auto& run : suite.runs)
    {
        ib::assert_(run.skipped == Skipped::No, "`{}` ran", run.benchmark_name());
    }

    const ArgSet expected[] = {
        {{0, 100, 2000, 30000}},
        {{1, 15, 3, 8}},
        {{1, 15, 3, 9}},
        {{1, 15, 7, 8}},
        {{1, 15, 7, 9}},
        {{1, 15, 10, 8}},
        {{1, 15, 10, 9}},
        {{2, 15, 3, 8}},
        {{2, 15, 3, 9}},
        {{2, 15, 7, 8}},
        {{2, 15, 7, 9}},
        {{2, 15, 10, 8}},
        {{2, 15, 10, 9}},
        {{4, 5, 6, 11}},
    };
    assert_same_arg_sets(args_product_seen().as_slice(), expected);
}

}  // namespace ib::bench::test
