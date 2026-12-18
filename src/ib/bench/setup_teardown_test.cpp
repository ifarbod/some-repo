// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/benchmark_setup_teardown_test.cc to the ib standard library (no
// STL). The benchmarks take their time on clocks that only they move, which makes the one count upstream calls
// indeterministic an exact one. The fixture is called SetupFixture, because fixture_test.cpp has a MyFixture
// of its own in the same binary. The tests also check what the callbacks are handed and when. See
// docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"
#include "ib/sync/atomic.hpp"

namespace ib::bench::test
{

// what the callbacks and the benchmarks below count
struct SetupTeardownCalls
{
    // single-threaded
    i32 setup = 0;
    i32 teardown = 0;
    i64 setup_args = 0;
    bool between = false;

    // concurrent
    sync::Atomic<i32> concurrent_setup{};
    sync::Atomic<i32> concurrent_teardown{};
    sync::Atomic<i32> concurrent_func{};
    sync::Atomic<i32> concurrent_setup_threads{};

    // the interaction with a fixture
    i32 with_fixture_setup = 0;
    i32 fixture_set_up = 0;

    // repetitions
    i32 with_repetitions_setup = 0;

public:
    void reset()
    {
        setup = 0;
        teardown = 0;
        setup_args = 0;
        between = false;
        concurrent_setup.store(0);
        concurrent_teardown.store(0);
        concurrent_func.store(0);
        concurrent_setup_threads.store(0);
        with_fixture_setup = 0;
        fixture_set_up = 0;
        with_repetitions_setup = 0;
    }
};

static auto setup_teardown_calls() -> SetupTeardownCalls&
{
    static auto calls = SetupTeardownCalls{};
    return calls;
}

// MARK: set-up and tear-down are called exactly once for each benchmark run (single-threaded)

static void do_setup1(const State& state)
{
    auto& calls = setup_teardown_calls();
    calls.setup += 1;
    calls.setup_args += state.range(0);

    // set-up and tear-down should never be called with any thread index != 0
    ib::assert_eq(state.thread_index(), 0U);

    ib::assert_(!calls.between, "the last run was torn down before this one is set up");
    calls.between = true;
}

static void do_teardown1(const State& state)
{
    auto& calls = setup_teardown_calls();
    calls.teardown += 1;
    ib::assert_eq(state.thread_index(), 0U);

    ib::assert_(calls.between, "a run is torn down after it was set up");
    calls.between = false;
}

static void bm_with_setup(State& state)
{
    ib::assert_(setup_teardown_calls().between, "the benchmark runs between its set-up and its tear-down");
    for (auto s : state)
    {
        golden::spend_iteration();
    }
}

// MARK: set-up and tear-down are called once for each group of threads

static void do_setup2(const State& state)
{
    auto& calls = setup_teardown_calls();
    calls.concurrent_setup.fetch_add(1);
    calls.concurrent_setup_threads.fetch_add(i32(state.threads()));
    ib::assert_eq(state.thread_index(), 0U);
}

static void do_teardown2(const State& state)
{
    setup_teardown_calls().concurrent_teardown.fetch_add(1);
    ib::assert_eq(state.thread_index(), 0U);
}

static void bm_concurrent(State& state)
{
    for (auto s : state)
    {
        golden::spend_iteration();
    }
    setup_teardown_calls().concurrent_func.fetch_add(1);
}

// MARK: the interaction with the set_up and tear_down of a fixture

// the registry the macros of this file fill
static auto setup_fixture_registry() -> Registry&
{
    static auto reg = Registry{};
    return reg;
}

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#undef IB_BENCH_REGISTRY
#define IB_BENCH_REGISTRY setup_fixture_registry()
// NOLINTEND(cppcoreguidelines-macro-usage)

struct SetupFixture : Fixture
{
    void set_up(State& /*unused*/) { setup_teardown_calls().fixture_set_up += 1; }
};

BENCHMARK_F(SetupFixture, BM_WithFixture)(State& st)
{
    for (auto _ : st)
    {
        golden::spend_iteration();
    }
}

static void do_setup_with_fixture(const State& /*unused*/)
{
    setup_teardown_calls().with_fixture_setup += 1;
}

BENCHMARK_REGISTER_F(SetupFixture, BM_WithFixture)
    .arg(1)
    .arg(3)
    .arg(5)
    .arg(7)
    .setup(do_setup_with_fixture)
    .repeats(1)
    .iterations(100);

// MARK: repetitions

static void do_setup_with_repetitions(const State& /*unused*/)
{
    setup_teardown_calls().with_repetitions_setup += 1;
}

static void bm_with_rep(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}

// MARK: the tests

IB_TEST(setup_teardown_are_called_around_every_run)
{
    auto& calls = setup_teardown_calls();
    calls.reset();

    auto suite = golden::Suite{};
    auto& reg = suite.reg;
    reg.add("BM_with_setup", bm_with_setup)
        .arg(1)
        .arg(3)
        .arg(5)
        .arg(7)
        .iterations(100)
        .setup(do_setup1)
        .teardown(do_teardown1);
    reg.add("BM_concurrent", bm_concurrent)
        .setup(do_setup2)
        .teardown(do_teardown2)
        .iterations(100)
        .threads(5)
        .threads(10)
        .threads(15);
    reg.add("BM_WithRep", bm_with_rep)
        .arg(1)
        .arg(3)
        .arg(5)
        .arg(7)
        .setup(do_setup_with_repetitions)
        .iterations(100)
        .repeats(4);

    // what upstream's test lists for these three
    const Str upstream[] = {
        "BM_with_setup/1/iterations:100",
        "BM_with_setup/3/iterations:100",
        "BM_with_setup/5/iterations:100",
        "BM_with_setup/7/iterations:100",
        "BM_concurrent/iterations:100/threads:5",
        "BM_concurrent/iterations:100/threads:10",
        "BM_concurrent/iterations:100/threads:15",
        "BM_WithRep/1/iterations:100/repeats:4",
        "BM_WithRep/3/iterations:100/repeats:4",
        "BM_WithRep/5/iterations:100/repeats:4",
        "BM_WithRep/7/iterations:100/repeats:4",
    };
    suite.expect_upstream_names(upstream);

    suite.run();
    ib::assert_gt(suite.ran, 0U);

    // set-up and tear-down are called once for each arg group (1,3,5,7), with the arguments of the group
    ib::assert_eq(calls.setup, 4);
    ib::assert_eq(calls.teardown, 4);
    ib::assert_eq(calls.setup_args, i64{1 + 3 + 5 + 7});
    ib::assert_(!calls.between, "the last run was torn down");

    // 3 groups of threads calling this function (5,10,15), and the set-up knows how many threads there are
    ib::assert_eq(calls.concurrent_setup.load(), 3);
    ib::assert_eq(calls.concurrent_teardown.load(), 3);
    ib::assert_eq(calls.concurrent_func.load(), 5 + 10 + 15);
    ib::assert_eq(calls.concurrent_setup_threads.load(), 5 + 10 + 15);

    // set-up is called once for each repetition * num_arg = 4 * 4 = 16
    ib::assert_eq(calls.with_repetitions_setup, 16);
}

// Upstream's benchmark_setup_teardown_cb_types_gtest.cc passes lambdas, std::function objects and functors.
// A callback is a function pointer here, so of those a lambda that captures nothing is what there is.
IB_TEST(setup_teardown_take_a_lambda)
{
    auto& calls = setup_teardown_calls();
    calls.reset();

    auto suite = golden::Suite{};
    suite.reg.add("BM", bm_with_rep)
        .iterations(1)
        .setup([](const State&) { setup_teardown_calls().setup += 1; })
        .teardown([](const State&) { setup_teardown_calls().teardown += 1; });
    suite.run();

    ib::assert_eq(suite.ran, 1U);
    ib::assert_eq(calls.setup, 1);
    ib::assert_eq(calls.teardown, 1);
}

IB_TEST(setup_teardown_with_a_fixture)
{
    auto& calls = setup_teardown_calls();
    calls.reset();

    auto suite = golden::Suite{};
    suite.use(setup_fixture_registry());

    // what upstream's test lists for its fixture
    const Str upstream[] = {
        "SetupFixture/BM_WithFixture",
        "SetupFixture/BM_WithFixture/1/iterations:100/repeats:1",
        "SetupFixture/BM_WithFixture/3/iterations:100/repeats:1",
        "SetupFixture/BM_WithFixture/5/iterations:100/repeats:1",
        "SetupFixture/BM_WithFixture/7/iterations:100/repeats:1",
    };
    suite.expect_upstream_names(upstream);

    suite.run();
    ib::assert_eq(suite.ran, 5U);

    // set-up is called 4 times, once for each arg group (1,3,5,7)
    ib::assert_eq(calls.with_fixture_setup, 4);

    // The set_up of the fixture is called every time the benchmark function is run. Upstream can only say that
    // this is more often. Here the first registration is run four times to find its iteration count, and the
    // four of the second once each.
    ib::assert_gt(calls.fixture_set_up, calls.with_fixture_setup);
    ib::assert_eq(calls.fixture_set_up, 4 + 4);
}

}  // namespace ib::bench::test
