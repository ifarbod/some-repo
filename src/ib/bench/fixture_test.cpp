// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/fixture_test.cc, test/templated_fixture_test.cc and
// test/templated_fixture_method_test.cc to the ib standard library (no STL). The benchmarks take their time on
// clocks that only they move. Upstream's tests pass when the benchmarks run without tripping an assertion;
// these also compare the instances with the ones upstream lists and say what the benchmarks must have seen.
// The fixtures are named apart, because here the three files share one binary. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"

namespace ib::bench::test
{

// MARK: fixture_test.cc

// The macros of this file register with registries of its own: one for upstream's fixture_test, and one for its
// two tests of fixture templates. All three are programs of their own there.
static auto fixture_registry() -> Registry&
{
    static auto reg = Registry{};
    return reg;
}

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#undef IB_BENCH_REGISTRY
#define IB_BENCH_REGISTRY fixture_registry()
// NOLINTEND(cppcoreguidelines-macro-usage)

// what the benchmarks of the fixture below saw, for the tests
struct FixtureTestLog
{
    i32 set_ups = 0;
    i32 tear_downs = 0;
    i32 foo_runs = 0;
    i32 bar_runs = 0;
};

static auto fixture_test_log() -> FixtureTestLog&
{
    static auto log = FixtureTestLog{};
    return log;
}

struct MyFixture : Fixture
{
    Box<i32> data;

public:
    void set_up(State& state)
    {
        if (state.thread_index() == 0)
        {
            ib::assert_(data.is_null(), "the data of the last run was torn down");
            data = Box<i32>::new_(42);
            fixture_test_log().set_ups += 1;
        }
    }

    void tear_down(State& state)
    {
        if (state.thread_index() == 0)
        {
            ib::assert_(!data.is_null(), "the data of this run was set up");
            data = Box<i32>{};
            fixture_test_log().tear_downs += 1;
        }
    }
};

BENCHMARK_F(MyFixture, Foo)(State& st)
{
    ib::assert_(!data.is_null(), "set_up ran before the benchmark");
    ib::assert_eq(*data, 42);
    for (auto _ : st)
    {
        golden::spend_iteration();
    }
    fixture_test_log().foo_runs += 1;
}

BENCHMARK_DEFINE_F(MyFixture, Bar)(State& st)
{
    if (st.thread_index() == 0)
    {
        ib::assert_(!data.is_null(), "set_up ran before the benchmark");
        ib::assert_eq(*data, 42);
    }
    for (auto _ : st)
    {
        // every thread sees what the first one set up
        ib::assert_(!data.is_null(), "the data is there while the threads run");
        ib::assert_eq(*data, 42);
        golden::spend_iteration();
    }
    st.set_items_processed(st.range(0));
    if (st.thread_index() == 0)
    {
        fixture_test_log().bar_runs += 1;
    }
}
BENCHMARK_REGISTER_F(MyFixture, Bar).arg(42);
BENCHMARK_REGISTER_F(MyFixture, Bar).arg(42).thread_per_cpu();

static void run_fixture(golden::Suite& suite)
{
    fixture_test_log() = FixtureTestLog{};

    suite.use(fixture_registry());
    suite.run();
}

static auto fixture_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{};
    static const auto ran = (run_fixture(suite), true);
    static_cast<void>(ran);
    return suite;
}

IB_TEST(fixture_registers_what_upstream_registers)
{
    const Str expected[] = {
        "MyFixture/Foo",
        "MyFixture/Bar/42",
        "MyFixture/Bar/42/threads:{cpus}",
    };
    fixture_suite().expect_upstream_names(expected);
}

IB_TEST(fixture_is_set_up_and_torn_down_around_every_run)
{
    const auto& suite = fixture_suite();
    const auto& log = fixture_test_log();

    ib::assert_eq(suite.runs.len(), 3U);
    for (const auto& run : suite.runs)
    {
        ib::assert_(run.skipped == Skipped::No, "`{}` ran", run.benchmark_name());
    }

    // The runner calls a benchmark a few times until it has the iteration count: four times here, on one
    // thread. Every call is wrapped in a set_up and a tear_down.
    ib::assert_eq(log.foo_runs, 4);
    ib::assert_gt(log.bar_runs, 4);
    ib::assert_eq(log.set_ups, log.foo_runs + log.bar_runs);
    ib::assert_eq(log.tear_downs, log.set_ups);
}

IB_TEST(fixture_reports_what_the_benchmark_set)
{
    const auto& suite = fixture_suite();

    // 42 items in the time the 717 iterations took
    const auto& bar = suite.find("MyFixture/Bar/42");
    ib::assert_eq(bar.iterations, IterationCount{717});
    ib::assert_eq(bar.counters.find("items_per_second")->value, 42.0 / (717.0 * golden::ITERATION_TIME));
}

// MARK: templated_fixture_test.cc

static auto templated_fixture_registry() -> Registry&
{
    static auto reg = Registry{};
    return reg;
}

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#undef IB_BENCH_REGISTRY
#define IB_BENCH_REGISTRY templated_fixture_registry()
// NOLINTEND(cppcoreguidelines-macro-usage)

// what the benchmarks of the fixture templates below added up, by name
struct TemplatedFixtureSum
{
    Str name;
    f64 sum;
};

static auto templated_fixture_sums() -> Vec<TemplatedFixtureSum>&
{
    static auto sums = Vec<TemplatedFixtureSum>{};
    return sums;
}

template <typename T>
struct MyTemplatedFixture : Fixture
{
    T data = T{0};
};

BENCHMARK_TEMPLATE_F(MyTemplatedFixture, Foo, i32)(State& st)
{
    data = 0;
    for (auto _ : st)
    {
        data += 1;
        golden::spend_iteration();
    }
    templated_fixture_sums().push(TemplatedFixtureSum{"Foo<i32>", f64(data)});
}

BENCHMARK_TEMPLATE_DEFINE_F(MyTemplatedFixture, Bar, f64)(State& st)
{
    data = 0.0;
    for (auto _ : st)
    {
        data += 1.0;
        golden::spend_iteration();
    }
    templated_fixture_sums().push(TemplatedFixtureSum{"Bar<f64>", data});
}
BENCHMARK_REGISTER_F(MyTemplatedFixture, Bar);

// MARK: templated_fixture_method_test.cc

template <typename T>
struct MyMethodFixture : Fixture
{
    using Type = T;

    T data = T{0};
};

BENCHMARK_TEMPLATE_METHOD_F(MyMethodFixture, Foo)(State& st)
{
    this->data = typename Base::Type(0);
    for (auto _ : st)
    {
        this->data += typename Base::Type(1);
        golden::spend_iteration();
    }
    templated_fixture_sums().push(TemplatedFixtureSum{"Method", f64(this->data)});
}

BENCHMARK_TEMPLATE_INSTANTIATE_F(MyMethodFixture, Foo, i32);
BENCHMARK_TEMPLATE_INSTANTIATE_F(MyMethodFixture, Foo, f64);

static void run_templated_fixture(golden::Suite& suite)
{
    templated_fixture_sums().clear();

    suite.use(templated_fixture_registry());
    suite.run();
}

static auto templated_fixture_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{};
    static const auto ran = (run_templated_fixture(suite), true);
    static_cast<void>(ran);
    return suite;
}

IB_TEST(templated_fixture_registers_under_the_template_arguments)
{
    // Upstream's templated_fixture_test lists only "MyFixture<double>/Bar": its BENCHMARK_TEMPLATE_F defines
    // "MyFixture<int>/Foo" without registering it. Here it is registered. The other two are the ones upstream's
    // templated_fixture_method_test lists. The template arguments are written the way they are in this file.
    const Str expected[] = {
        "MyTemplatedFixture<i32>/Foo",
        "MyTemplatedFixture<f64>/Bar",
        "MyMethodFixture<i32>/Foo",
        "MyMethodFixture<f64>/Foo",
    };
    templated_fixture_suite().expect_upstream_names(expected);
}

IB_TEST(templated_fixture_runs_with_its_type)
{
    const auto& suite = templated_fixture_suite();
    ib::assert_eq(suite.runs.len(), 4U);
    for (const auto& run : suite.runs)
    {
        ib::assert_(run.skipped == Skipped::No, "`{}` ran", run.benchmark_name());
        ib::assert_eq(run.iterations, IterationCount{717});
    }

    // Four benchmarks, each called for 1, 10, 100 and 717 iterations, and each added one to its data per
    // iteration: the last call of every benchmark counted to 717.
    const auto& sums = templated_fixture_sums();
    ib::assert_eq(sums.len(), 16U);
    const Str names[] = {"Foo<i32>", "Bar<f64>", "Method", "Method"};
    for (auto i = usize{0}; i < 4; ++i)
    {
        ib::assert_eq(sums[4 * i + 3].name, names[i]);
        ib::assert_eq(sums[4 * i + 3].sum, 717.0);
    }
}

}  // namespace ib::bench::test
