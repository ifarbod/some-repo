// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: the optimizer barrier cases are ported from Google Benchmark's test/donotoptimize_test.cc to the ib
// standard library (no STL); the other tests are new. See docs/THIRD_PARTY.md.

#include "ib/bench.hpp"
#include "ib/test/test.hpp"
#include "ib/time.hpp"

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

// the forms with a fixed number of template arguments, and the ones that capture

template <typename A, typename B>
static void macro_template2(State&)
{
}
BENCHMARK_TEMPLATE1(macro_template, u8);
BENCHMARK_TEMPLATE2(macro_template2, i32, i64);
BENCHMARK_TEMPLATE(macro_template2, u8, u16);

template <typename T>
static void macro_template_capture(State&, T)
{
}
BENCHMARK_TEMPLATE1_CAPTURE(macro_template_capture, i32, forty_two, 42);

template <typename A, typename B>
static void macro_template2_capture(State&, A, B)
{
}
BENCHMARK_TEMPLATE2_CAPTURE(macro_template2_capture, i32, i64, one_two, 1, i64{2});

IB_TEST(macro_template_forms_name_their_arguments)
{
    ib::assert_(global_has("macro_template<u8>"), "BENCHMARK_TEMPLATE1 names its argument");

    // the form for two arguments puts no space after the comma, the general one keeps what was written
    ib::assert_(global_has("macro_template2<i32,i64>"), "BENCHMARK_TEMPLATE2 names both arguments");
    ib::assert_(global_has("macro_template2<u8, u16>"), "BENCHMARK_TEMPLATE names what it was given");

    ib::assert_(global_has("macro_template_capture<i32>/forty_two"), "BENCHMARK_TEMPLATE1_CAPTURE appends the case");
    ib::assert_(global_has("macro_template2_capture<i32,i64>/one_two"), "BENCHMARK_TEMPLATE2_CAPTURE appends the case");
}

// the shorthands

static void macro_with_arg(State&) {}
BENCHMARK_WITH_ARG(macro_with_arg, 7);

static void macro_with_arg2(State&) {}
BENCHMARK_WITH_ARG2(macro_with_arg2, 7, 8);

static void macro_with_unit(State&) {}
BENCHMARK_WITH_UNIT(macro_with_unit, TimeUnit::Microsecond);

static void macro_range(State&) {}
BENCHMARK_RANGE(macro_range, 1, 64);

static void macro_range2(State&) {}
BENCHMARK_RANGE2(macro_range2, 1, 8, 16, 128);

IB_TEST(macro_shorthands_set_the_option)
{
    ib::assert_(global_has("macro_with_arg/7"), "BENCHMARK_WITH_ARG adds the argument");
    ib::assert_(global_has("macro_with_arg2/7/8"), "BENCHMARK_WITH_ARG2 adds both arguments");

    ib::assert_(global_has("macro_range/1"), "BENCHMARK_RANGE starts at the low end");
    ib::assert_(global_has("macro_range/8"), "BENCHMARK_RANGE steps by the default multiplier");
    ib::assert_(global_has("macro_range/64"), "BENCHMARK_RANGE ends at the high end");

    ib::assert_(global_has("macro_range2/1/16"), "BENCHMARK_RANGE2 pairs the two ranges");
    ib::assert_(global_has("macro_range2/8/128"), "BENCHMARK_RANGE2 pairs the two ranges");

    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(Registry::global().find(instances, err), "the global registry expands");
    for (const auto& instance : instances)
    {
        if (instance.name().str() == "macro_with_unit")
        {
            ib::assert_(instance.time_unit() == TimeUnit::Microsecond, "BENCHMARK_WITH_UNIT sets the unit");
            return;
        }
    }
    ib::assert_(false, "BENCHMARK_WITH_UNIT registers the benchmark");
}

// fixtures that are templates

template <typename T>
struct MacroTemplateFixture : Fixture
{
    T data = {};
};
BENCHMARK_TEMPLATE_F(MacroTemplateFixture, direct, i32)(State&) {}
BENCHMARK_TEMPLATE1_F(MacroTemplateFixture, direct_one, u8)(State&) {}
BENCHMARK_TEMPLATE_DEFINE_F(MacroTemplateFixture, deferred, f64)(State&) {}
BENCHMARK_REGISTER_F(MacroTemplateFixture, deferred).arg(3);
BENCHMARK_TEMPLATE1_DEFINE_F(MacroTemplateFixture, deferred_one, u16)(State&) {}
BENCHMARK_REGISTER_F(MacroTemplateFixture, deferred_one);

template <typename A, typename B>
struct MacroTemplate2Fixture : Fixture
{
};
BENCHMARK_TEMPLATE2_F(MacroTemplate2Fixture, direct_two, i32, i64)(State&) {}
BENCHMARK_TEMPLATE2_DEFINE_F(MacroTemplate2Fixture, deferred_two, u8, u16)(State&) {}
BENCHMARK_REGISTER_F(MacroTemplate2Fixture, deferred_two);

// one body for every set of template arguments
BENCHMARK_TEMPLATE_METHOD_F(MacroTemplateFixture, method)(State& state)
{
    for (auto _ : state)
    {
        this->data = decltype(Base::data)(this->data + 1);
    }
}
BENCHMARK_TEMPLATE_INSTANTIATE_F(MacroTemplateFixture, method, i32);
BENCHMARK_TEMPLATE_INSTANTIATE_F(MacroTemplateFixture, method, f64);

IB_TEST(macro_template_fixture_names_the_arguments)
{
    ib::assert_(global_has("MacroTemplateFixture<i32>/direct"), "BENCHMARK_TEMPLATE_F registers");
    ib::assert_(global_has("MacroTemplateFixture<u8>/direct_one"), "BENCHMARK_TEMPLATE1_F registers");
    ib::assert_(global_has("MacroTemplate2Fixture<i32,i64>/direct_two"), "BENCHMARK_TEMPLATE2_F registers");

    // a benchmark that is only defined is registered under the name its definition gave it
    ib::assert_(global_has("MacroTemplateFixture<f64>/deferred/3"), "BENCHMARK_TEMPLATE_DEFINE_F");
    ib::assert_(global_has("MacroTemplateFixture<u16>/deferred_one"), "BENCHMARK_TEMPLATE1_DEFINE_F");
    ib::assert_(global_has("MacroTemplate2Fixture<u8,u16>/deferred_two"), "BENCHMARK_TEMPLATE2_DEFINE_F");

    ib::assert_(global_has("MacroTemplateFixture<i32>/method"), "BENCHMARK_TEMPLATE_INSTANTIATE_F, first");
    ib::assert_(global_has("MacroTemplateFixture<f64>/method"), "BENCHMARK_TEMPLATE_INSTANTIATE_F, second");
}

// MARK: overloaded names (overload_test.cc)

// Simulate an overloaded function name. This version does nothing and is just here to create ambiguity for
// macro_overloaded.
[[maybe_unused]]
static void macro_overloaded()
{
}

// This is the actual benchmark function we want to register.
static void macro_overloaded(State&) {}

// This compiles because the macro casts the name to the type of a benchmark function, and would not if the name
// stayed ambiguous.
BENCHMARK(macro_overloaded);

// Also test BENCHMARK_TEMPLATE with an overloaded name.
template <i32 N>
[[maybe_unused]]
static void macro_template_overloaded()
{
}

template <i32 N>
static void macro_template_overloaded(State&)
{
}
BENCHMARK_TEMPLATE(macro_template_overloaded, 1);

IB_TEST(macro_benchmark_picks_the_benchmark_among_overloads)
{
    ib::assert_(global_has("macro_overloaded"), "BENCHMARK registers the overload that takes a State");
    ib::assert_(global_has("macro_template_overloaded<1>"), "BENCHMARK_TEMPLATE does the same");
}

// MARK: a registry of the file's own

static auto macro_registry() -> Registry&
{
    static auto reg = Registry{};
    return reg;
}

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#undef IB_BENCH_REGISTRY
#define IB_BENCH_REGISTRY macro_registry()

static void macro_elsewhere(State&) {}
BENCHMARK(macro_elsewhere).arg(4);
BENCHMARK_CAPTURE(macro_capture, elsewhere, 1, Str{"x"});
BENCHMARK_F(MacroFixture, elsewhere)(State&) {}
BENCHMARK_TEMPLATE_INSTANTIATE_F(MacroTemplateFixture, method, u8);

#undef IB_BENCH_REGISTRY
#define IB_BENCH_REGISTRY ::ib::bench::Registry::global()
// NOLINTEND(cppcoreguidelines-macro-usage)

static void macro_back_home(State&) {}
BENCHMARK(macro_back_home);

IB_TEST(macros_register_with_the_registry_the_file_names)
{
    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(macro_registry().find(instances, err), "the registry of the file expands");

    // everything between the two definitions, in order, and nothing else
    ib::assert_eq(instances.len(), 4U);
    ib::assert_eq(instances[0].name().str(), Str{"macro_elsewhere/4"});
    ib::assert_eq(instances[1].name().str(), Str{"macro_capture/elsewhere"});
    ib::assert_eq(instances[2].name().str(), Str{"MacroFixture/elsewhere"});
    ib::assert_eq(instances[3].name().str(), Str{"MacroTemplateFixture<u8>/method"});

    // the registry of the process has none of them, and has what was registered after
    ib::assert_(!global_has("macro_elsewhere/4"), "BENCHMARK registered elsewhere");
    ib::assert_(!global_has("macro_capture/elsewhere"), "BENCHMARK_CAPTURE registered elsewhere");
    ib::assert_(!global_has("MacroFixture/elsewhere"), "BENCHMARK_F registered elsewhere");
    ib::assert_(!global_has("MacroTemplateFixture<u8>/method"), "BENCHMARK_TEMPLATE_INSTANTIATE_F did too");
    ib::assert_(global_has("macro_back_home"), "the registry of the process is the default");
}

// MARK: optimizer barriers (donotoptimize_test.cc)

#if COMPILER(GCC) || COMPILER(CLANG)
[[gnu::const]]
#endif
static auto double_up(i64 x) -> i64
{
    return x * 2;
}

// a reference member makes a type unassignable, which the inline assembly of both GCC and clang is picky about
struct BitRef
{
    i32 index;
    u8& byte;

public:
    static auto make() -> BitRef
    {
        static u8 arr[2] = {};
        return BitRef{1, arr[0]};
    }
};

// a type with a const member cannot be an output operand of inline assembly
struct ConstMember
{
    const i32 value = 0;
};

// the same, and too large for a register
struct BigConstMember
{
    const i32 value = 0;
    i32 padding[16] = {};
};

// a barrier is mostly reached through a deduced reference like this one
template <typename T>
static void pass_by_reference(T& value)
{
    bench::do_not_optimize(value);
}

IB_TEST(do_not_optimize_compiles_for_buffers)
{
    char buffer1[1] = "";
    bench::do_not_optimize(buffer1);

    char buffer2[2] = "";
    bench::do_not_optimize(buffer2);

    char buffer3[3] = "";
    bench::do_not_optimize(buffer3);

    char buffer8[8] = "";
    bench::do_not_optimize(buffer8);

    char buffer20[20] = "";
    bench::do_not_optimize(buffer20);

    char buffer1024[1024] = "";
    bench::do_not_optimize(buffer1024);
    char* bptr = &buffer1024[0];
    bench::do_not_optimize(bptr);

    ib::assert_eq(buffer1024[0], '\0');
    ib::assert_(bptr == &buffer1024[0], "a pointer comes back from the barrier unchanged");
}

IB_TEST(do_not_optimize_leaves_values_alone)
{
    auto x = i32{123};
    bench::do_not_optimize(x);
    ib::assert_eq(x, 123);

    auto* xp = &x;
    bench::do_not_optimize(xp);
    ib::assert_(xp == &x, "a pointer comes back from the barrier unchanged");

    bench::do_not_optimize(x += 42);
    ib::assert_eq(x, 165);

    auto y = double_up(x);
    bench::do_not_optimize(y);
    ib::assert_eq(y, 330);

    const auto z = f64{1.5};
    bench::do_not_optimize(z);
    ib::assert_flt_eq(z, 1.5);

    // a temporary
    bench::do_not_optimize(x * 3);
    bench::do_not_optimize(double_up(21));
}

// a struct that fits in a register
struct SmallPair
{
    i32 a;
    i32 b;

    auto operator==(const SmallPair&) const -> bool = default;
};

enum class Shade : u8
{
    Light = 3,
    Dark = 7,
};

// A value that the compiler knows, given to the barrier and read afterwards. With the operands upstream gives
// GCC, the variable was only written by the barrier as far as GCC could tell, and so never stored before it:
// what was read then was whatever the stack held.
IB_TEST(do_not_optimize_keeps_a_value_the_compiler_knows)
{
    auto wide = i64{123456789012};
    bench::do_not_optimize(wide);
    ib::assert_eq(wide, i64{123456789012});

    auto d = f64{1.5};
    bench::do_not_optimize(d);
    ib::assert_flt_eq(d, 1.5);

    auto f = f32{2.5F};
    bench::do_not_optimize(f);
    ib::assert_flt_eq(f64(f), 2.5);

    auto yes = true;
    auto no = false;
    bench::do_not_optimize(yes);
    bench::do_not_optimize(no);
    ib::assert_(yes && !no, "a bool comes back from the barrier unchanged");

    auto shade = Shade::Dark;
    bench::do_not_optimize(shade);
    ib::assert_(shade == Shade::Dark, "an enumerator comes back from the barrier unchanged");

    auto pair = SmallPair{3, 4};
    bench::do_not_optimize(pair);
    ib::assert_(pair == SmallPair{3, 4}, "a small struct comes back from the barrier unchanged");

    char text[8] = "barrier";
    bench::do_not_optimize(text);
    ib::assert_eq(Str::from_cstr(text), Str{"barrier"});
}

IB_TEST(do_not_optimize_compiles_for_unassignable_types)
{
    auto lval = BitRef::make();
    bench::do_not_optimize(lval);
    bench::do_not_optimize(BitRef::make());
    ib::assert_eq(lval.index, 1);

    auto cm = ConstMember{};
    bench::do_not_optimize(cm);
    pass_by_reference(cm);
    bench::do_not_optimize(ConstMember{});
    ib::assert_eq(cm.value, 0);

    auto bcm = BigConstMember{};
    bench::do_not_optimize(bcm);
    pass_by_reference(bcm);
    bench::do_not_optimize(BigConstMember{});
    ib::assert_eq(bcm.value, 0);
}

IB_TEST(do_not_optimize_compiles_for_ib_types)
{
    auto vec = Vec<i32>{};
    vec.push(7);
    bench::do_not_optimize(vec);
    ib::assert_eq(vec.len(), 1U);
    ib::assert_eq(vec[0], 7);

    auto text = String::from("barrier");
    bench::do_not_optimize(text);
    ib::assert_eq(text, Str{"barrier"});

    auto view = Str{"view"};
    bench::do_not_optimize(view);
    ib::assert_eq(view, Str{"view"});

    const auto opt = Option<i64>{9};
    bench::do_not_optimize(opt);
    ib::assert_eq(*opt, 9);
}

IB_TEST(clobber_memory_keeps_stores)
{
    i32 data[4] = {};
    for (auto i = 0; i < 4; ++i)
    {
        data[i] = i + 1;
        bench::clobber_memory();
    }
    ib::assert_eq(data[0] + data[1] + data[2] + data[3], 10);
}

// The loop below computes a value that nothing reads. An optimizing compiler deletes such a loop, unless the
// barrier makes every intermediate value count. A deleted loop takes no time; a kept one carries a dependency
// from each addition to the next, so it cannot do better than one iteration per cycle. The test asks for far
// less than that, a bound no machine exceeds and that nothing can push the result above: it fails only if the
// barrier stops working.
IB_TEST(do_not_optimize_keeps_a_loop_alive)
{
#if defined(__OPTIMIZE__) || (COMPILER(MSVC) && !COMPILER(CLANG) && !defined(_DEBUG))
    constexpr auto ITERATIONS = u64{20000000};
#else
    // without optimization nothing is deleted anyway, keep the test quick
    constexpr auto ITERATIONS = u64{2000000};
#endif

    const auto start = time::Instant::now();
    auto sum = u64{0};
    for (auto i = u64{0}; i < ITERATIONS; ++i)
    {
        sum += i;
        bench::do_not_optimize(sum);
    }
    const auto elapsed_ns = start.elapsed().as_nanos();

    ib::assert_eq(sum, ITERATIONS * (ITERATIONS - 1) / 2);

    // 50 iterations per nanosecond would be a 50 GHz core
    ib::assert_ge(elapsed_ns, ITERATIONS / 50);
}

// MARK: the observer of a run

static void observed_body(State& state)
{
    for (auto _ : state)
    {
    }
}

// what the observer and the reporter of the test below were shown
struct Observed
{
    Vec<String> instances;
    Vec<usize> repetitions;
    Vec<usize> aggregates;
    usize reported_runs = 0;

public:
    auto report_context(const Context&) -> bool { return true; }

    void report_runs(Slice<const Run> reports) { reported_runs += reports.len(); }

    void finalize() {}

    void list(Slice<const Instance>) {}
};

IB_TEST(run_benchmarks_tells_the_observer_what_every_instance_produced)
{
    auto reg = Registry{};
    reg.add("plain", observed_body).arg(1).arg(2);
    reg.add("repeated", observed_body).repeats(3).report_aggregates_only();

    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err), "the registry expands");

    auto observed = Observed{};
    auto opts = RunOptions{};
    opts.min_time = BenchTime::of_iters(1);
    opts.observer = ResultsObserver{
        .fun =
            [](void* ctx, const Instance& instance, const RunResults& results)
        {
            auto& seen = *static_cast<Observed*>(ctx);
            seen.instances.push(instance.name().str());
            seen.repetitions.push(results.non_aggregates.len());
            seen.aggregates.push(results.aggregates_only.len());
        },
        .ctx = &observed,
    };

    bench::run_benchmarks(instances.as_slice(), opts, Context{}, Dyn<Reporter>{observed}, nullptr);

    // once per instance, in the order they ran
    ib::assert_eq(observed.instances.len(), 3U);
    ib::assert_eq(observed.instances[0], Str{"plain/1"});
    ib::assert_eq(observed.instances[1], Str{"plain/2"});
    ib::assert_eq(observed.instances[2], Str{"repeated/repeats:3"});

    // The observer is shown every repetition. The report of "repeated" has only its six aggregates, which is
    // what the benchmark asked for.
    ib::assert_eq(observed.repetitions[0], 1U);
    ib::assert_eq(observed.aggregates[0], 0U);
    ib::assert_eq(observed.repetitions[2], 3U);
    ib::assert_eq(observed.aggregates[2], 6U);
    ib::assert_eq(observed.reported_runs, 2U + 6U);
}

IB_TEST(run_benchmarks_runs_without_an_observer)
{
    auto reg = Registry{};
    reg.add("plain", observed_body);

    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err), "the registry expands");

    auto observed = Observed{};
    auto opts = RunOptions{};
    opts.min_time = BenchTime::of_iters(1);
    ib::assert_(opts.observer.fun == nullptr, "there is no observer unless one is set");

    bench::run_benchmarks(instances.as_slice(), opts, Context{}, Dyn<Reporter>{observed}, nullptr);
    ib::assert_eq(observed.reported_runs, 1U);
}

// MARK: what a reporter is told about the set-up of its runs

// a reporter that wants to know how the runs it is about to get were set up
struct ConfigSeen
{
    struct Config
    {
        f64 min_time;
        bool has_explicit_iters;
        IterationCount iters;
    };

    Vec<Config> configs;

    // how many of them it had been told when each report came in
    Vec<usize> configs_at_report;

public:
    auto report_context(const Context&) -> bool { return true; }

    void report_runs_config(f64 min_time, bool has_explicit_iters, IterationCount iters)
    {
        configs.push(Config{min_time, has_explicit_iters, iters});
    }

    void report_runs(Slice<const Run>) { configs_at_report.push(configs.len()); }

    void finalize() {}

    void list(Slice<const Instance>) {}
};

IB_TEST(run_benchmarks_tells_a_reporter_how_the_runs_were_set_up)
{
    auto reg = Registry{};
    reg.add("by_flag", observed_body);
    reg.add("by_count", observed_body).iterations(7).repeats(2);

    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err), "the registry expands");

    auto display = ConfigSeen{};
    auto file = ConfigSeen{};
    auto file_reporter = Dyn<Reporter>{file};

    // --benchmark_min_time=3x
    auto opts = RunOptions{};
    opts.min_time = BenchTime::of_iters(3);

    bench::run_benchmarks(instances.as_slice(), opts, Context{}, Dyn<Reporter>{display}, &file_reporter);

    const ConfigSeen* const both[] = {&display, &file};
    for (const auto* seen : both)
    {
        // Once per instance. A count on the command line leaves the least time at its default, and a count
        // of the benchmark's own goes before it.
        ib::assert_eq(seen->configs.len(), 2U);
        ib::assert_eq(seen->configs[0].min_time, DEFAULT_MIN_TIME);
        ib::assert_(seen->configs[0].has_explicit_iters, "the flag gave the count");
        ib::assert_eq(seen->configs[0].iters, IterationCount{3});

        ib::assert_eq(seen->configs[1].min_time, DEFAULT_MIN_TIME);
        ib::assert_(seen->configs[1].has_explicit_iters, "the benchmark gave the count");
        ib::assert_eq(seen->configs[1].iters, IterationCount{7});

        // The set-up of an instance comes before its reports: one for the first instance, and for the second
        // its two repetitions and then their aggregates.
        ib::assert_eq(seen->configs_at_report.len(), 3U);
        ib::assert_eq(seen->configs_at_report[0], 1U);
        ib::assert_eq(seen->configs_at_report[1], 2U);
        ib::assert_eq(seen->configs_at_report[2], 2U);
    }
}

IB_TEST(run_benchmarks_reports_to_a_reporter_that_does_not_ask_for_the_set_up)
{
    auto reg = Registry{};
    reg.add("plain", observed_body);

    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err), "the registry expands");

    // one reporter of each kind, in both places
    auto with = ConfigSeen{};
    auto without = Observed{};
    auto file_with = Dyn<Reporter>{with};
    auto file_without = Dyn<Reporter>{without};

    auto opts = RunOptions{};
    opts.min_time = BenchTime::of_iters(1);

    bench::run_benchmarks(instances.as_slice(), opts, Context{}, Dyn<Reporter>{without}, &file_with);
    bench::run_benchmarks(instances.as_slice(), opts, Context{}, Dyn<Reporter>{with}, &file_without);

    ib::assert_eq(without.reported_runs, 2U);
    ib::assert_eq(with.configs.len(), 2U);
}

}  // namespace ib::bench::test
