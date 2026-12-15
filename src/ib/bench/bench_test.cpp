// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

IB_TEST(time_unit_str)
{
    ib::assert_eq(bench::time_unit_str(TimeUnit::Nanosecond), Str{"ns"});
    ib::assert_eq(bench::time_unit_str(TimeUnit::Microsecond), Str{"us"});
    ib::assert_eq(bench::time_unit_str(TimeUnit::Millisecond), Str{"ms"});
    ib::assert_eq(bench::time_unit_str(TimeUnit::Second), Str{"s"});
}

IB_TEST(time_unit_multiplier)
{
    ib::assert_flt_eq(bench::time_unit_multiplier(TimeUnit::Nanosecond), 1e9);
    ib::assert_flt_eq(bench::time_unit_multiplier(TimeUnit::Microsecond), 1e6);
    ib::assert_flt_eq(bench::time_unit_multiplier(TimeUnit::Millisecond), 1e3);
    ib::assert_flt_eq(bench::time_unit_multiplier(TimeUnit::Second), 1.0);
}

IB_TEST(time_unit_from_str)
{
    const TimeUnit units[] = {TimeUnit::Nanosecond, TimeUnit::Microsecond, TimeUnit::Millisecond, TimeUnit::Second};
    for (const auto unit : units)
    {
        const auto parsed = bench::time_unit_from_str(bench::time_unit_str(unit));
        ib::assert_(parsed.is_some(), "the name of a unit parses back");
        ib::assert_(*parsed == unit, "the name of a unit parses back to the unit");
    }

    ib::assert_(bench::time_unit_from_str("").is_none(), "an empty string is no unit");
    ib::assert_(bench::time_unit_from_str("sec").is_none(), "`sec` is no unit");
    ib::assert_(bench::time_unit_from_str("NS").is_none(), "units are lower case");
}

IB_TEST(version_names_the_port)
{
    ib::assert_(bench::version().starts_with("v1."), "the version starts with the upstream release");
    ib::assert_(bench::version().ends_with("-ib"), "the version marks the ib port");
}

// MARK: registration macros

// the macros register with the registry of the process, which every test file of the binary shares: the tests
// below look for their own names in it and assume nothing about what else is there

static void macro_plain(State&) {}
BENCHMARK(macro_plain);
BENCHMARK(macro_plain).name("macro/renamed").arg(1).arg(2);
BENCHMARK_NAMED(macro_plain, named_case);

static void macro_capture(State&, i32, Str) {}
BENCHMARK_CAPTURE(macro_capture, int_and_str, 42, Str{"abc"});

template <typename T>
static void macro_template(State&)
{
}
BENCHMARK_TEMPLATE(macro_template, i32);
BENCHMARK_TEMPLATE(macro_template, Tuple<i32, i64>);

struct MacroFixture : Fixture
{
};
BENCHMARK_F(MacroFixture, direct)(State&) {}
BENCHMARK_DEFINE_F(MacroFixture, deferred)(State&) {}
BENCHMARK_REGISTER_F(MacroFixture, deferred).arg(3);

static auto global_has(Str name) -> bool
{
    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(Registry::global().find(instances, err), "the global registry expands");

    for (const auto& instance : instances)
    {
        if (instance.name().str() == name)
        {
            return true;
        }
    }
    return false;
}

IB_TEST(macro_benchmark_registers_the_function_name)
{
    ib::assert_(global_has("macro_plain"), "BENCHMARK registers under the function's name");
}

IB_TEST(macro_benchmark_yields_the_benchmark)
{
    ib::assert_(global_has("macro/renamed/1"), "options chain on the macro");
    ib::assert_(global_has("macro/renamed/2"), "options chain on the macro");
    ib::assert_(!global_has("macro/renamed"), "a benchmark with arguments has no instance without them");
}

IB_TEST(macro_named_and_capture_append_the_case)
{
    ib::assert_(global_has("macro_plain/named_case"), "BENCHMARK_NAMED appends the case name");
    ib::assert_(global_has("macro_capture/int_and_str"), "BENCHMARK_CAPTURE appends the case name");
}

IB_TEST(macro_template_names_the_arguments)
{
    ib::assert_(global_has("macro_template<i32>"), "BENCHMARK_TEMPLATE names the template argument");
    ib::assert_(global_has("macro_template<Tuple<i32, i64>>"), "BENCHMARK_TEMPLATE names every template argument");
}

IB_TEST(macro_fixture_registers_class_and_method)
{
    ib::assert_(global_has("MacroFixture/direct"), "BENCHMARK_F registers under class/method");
    ib::assert_(global_has("MacroFixture/deferred/3"), "BENCHMARK_REGISTER_F yields the benchmark");
}

}  // namespace ib::bench::test
