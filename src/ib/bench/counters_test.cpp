// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/runner.hpp"
#include "ib/bench/testing.hpp"
#include "ib/test/test.hpp"

// What becomes of a counter between the benchmark that sets it and the report. The benchmarks run on a clock
// that only they move: an iteration takes 1/512 s of wall time and 1/1024 s of CPU time, and with 64 iterations
// a run takes an eighth of a second and a sixteenth of CPU time, so every expected value is exact.

namespace ib::bench::test
{

static constexpr IterationCount COUNTER_ITERATIONS = 64;
static constexpr f64 COUNTER_REAL_TIME = 0.125;
static constexpr f64 COUNTER_CPU_TIME = 0.0625;

// the clock of the run that is going on, for the benchmark bodies
static auto counter_clock() -> testing::FakeClock*&
{
    static testing::FakeClock* clock = nullptr;
    return clock;
}

static void spend_one_iteration()
{
    counter_clock()->advance(COUNTER_REAL_TIME / f64(COUNTER_ITERATIONS), COUNTER_CPU_TIME / f64(COUNTER_ITERATIONS));
}

// Runs `body` for 64 iterations and returns its report. `setup` may change how the benchmark is registered.
static auto run_counters(Fun body, void (*setup)(Benchmark&) = nullptr) -> RunResults
{
    auto fake = testing::FakeClock{};
    counter_clock() = &fake;

    auto reg = Registry{};
    auto& benchmark = reg.add("counters", body).iterations(COUNTER_ITERATIONS);
    if (setup != nullptr)
    {
        setup(benchmark);
    }

    auto instances = Vec<Instance>{};
    auto err = String{};
    ib::assert_(reg.find(instances, err), "the registry expands");

    auto opts = RunOptions{};
    opts.clock = fake.clock();

    auto runner = Runner{instances[0], opts, nullptr};
    while (runner.has_repeats_remaining())
    {
        runner.do_one_repetition();
    }

    counter_clock() = nullptr;
    return runner.take_results();
}

// the value the first run reports for the counter `name`, which has to be there
static auto reported(const RunResults& results, Str name, ib::test::Loc loc = ib::test::Loc::current()) -> f64
{
    const auto counter = results.non_aggregates[0].counters.find(name);
    ib::assert_(counter.is_some(), "the run reports a counter called `{}` (from {})", name, loc);
    return counter->value;
}

// MARK: the flags

static void body_plain(State& state)
{
    for (auto _ : state)
    {
        spend_one_iteration();
    }
    state.set_counter("plain", 7.0);
}

IB_TEST(counter_is_reported_as_it_was_set)
{
    const auto results = run_counters(body_plain);
    ib::assert_eq(results.non_aggregates[0].iterations, COUNTER_ITERATIONS);
    ib::assert_eq(results.non_aggregates[0].counters.len(), 1U);
    ib::assert_eq(reported(results, "plain"), 7.0);
}

static void body_rate(State& state)
{
    for (auto _ : state)
    {
        spend_one_iteration();
    }
    state.set_counter("rate", 32.0, Counter::IS_RATE);
}

IB_TEST(counter_rate_is_per_second_of_cpu_time)
{
    const auto results = run_counters(body_rate);
    ib::assert_eq(reported(results, "rate"), 32.0 / COUNTER_CPU_TIME);
}

IB_TEST(counter_rate_is_per_second_of_real_time_when_the_benchmark_is_timed_by_it)
{
    const auto results = run_counters(body_rate, [](Benchmark& b) { b.use_real_time(); });
    ib::assert_eq(reported(results, "rate"), 32.0 / COUNTER_REAL_TIME);
}

static void body_manual_rate(State& state)
{
    for (auto _ : state)
    {
        spend_one_iteration();

        // a quarter of a second in all
        state.set_iteration_time(0.25 / f64(COUNTER_ITERATIONS));
    }
    state.set_counter("rate", 32.0, Counter::IS_RATE);
}

IB_TEST(counter_rate_is_per_second_of_manual_time_when_the_benchmark_sets_it)
{
    const auto results = run_counters(body_manual_rate, [](Benchmark& b) { b.use_manual_time(); });
    ib::assert_eq(reported(results, "rate"), 32.0 / 0.25);
}

static void body_per_iteration(State& state)
{
    for (auto _ : state)
    {
        spend_one_iteration();
    }
    state.set_counter("invariant", 3.0, Counter::IS_ITERATION_INVARIANT);
    state.set_counter("invariant_rate", 3.0, Counter::IS_ITERATION_INVARIANT_RATE);
    state.set_counter("average", 128.0, Counter::AVG_ITERATIONS);
    state.set_counter("average_rate", 128.0, Counter::AVG_ITERATIONS_RATE);
}

IB_TEST(counter_scales_with_the_iterations)
{
    const auto results = run_counters(body_per_iteration);
    const auto iterations = f64(COUNTER_ITERATIONS);

    // what one iteration contributes, times the iterations
    ib::assert_eq(reported(results, "invariant"), 3.0 * iterations);
    ib::assert_eq(reported(results, "invariant_rate"), 3.0 * iterations / COUNTER_CPU_TIME);

    // a total, divided by the iterations
    ib::assert_eq(reported(results, "average"), 128.0 / iterations);
    ib::assert_eq(reported(results, "average_rate"), 128.0 / iterations / COUNTER_CPU_TIME);
}

static void body_threads(State& state)
{
    for (auto _ : state)
    {
        spend_one_iteration();
    }
    state.set_counter("average", 10.0, Counter::AVG_THREADS);
    state.set_counter("average_rate", 10.0, Counter::AVG_THREADS_RATE);
}

IB_TEST(counter_average_over_one_thread_is_the_value)
{
    const auto results = run_counters(body_threads);
    ib::assert_eq(reported(results, "average"), 10.0);
    ib::assert_eq(reported(results, "average_rate"), 10.0 / COUNTER_CPU_TIME);
}

static void body_invert(State& state)
{
    for (auto _ : state)
    {
        spend_one_iteration();
    }
    state.set_counter("inverse", 4.0, Counter::INVERT);
    state.set_counter("seconds_per_item", 32.0, Counter::IS_RATE | Counter::INVERT);
    state.set_counter("iterations_per_item", 128.0, Counter::AVG_ITERATIONS | Counter::INVERT);
}

IB_TEST(counter_is_inverted_after_everything_else)
{
    const auto results = run_counters(body_invert);
    ib::assert_eq(reported(results, "inverse"), 0.25);

    // 32 items in a sixteenth of a second: 512 a second, so a 512th of a second each
    ib::assert_eq(reported(results, "seconds_per_item"), 1.0 / 512.0);

    // 128 items in 64 iterations: two an iteration, so half an iteration each
    ib::assert_eq(reported(results, "iterations_per_item"), 0.5);
}

IB_TEST(counter_keeps_its_flags_and_its_base)
{
    const auto results = run_counters(body_invert);
    const auto& counters = results.non_aggregates[0].counters;

    // the reporters need them: a rate gets "/s", an inverted one "s"
    ib::assert_eq(counters.find("seconds_per_item")->flags, Counter::IS_RATE | Counter::INVERT);
    ib::assert_eq(counters.find("inverse")->flags, Counter::INVERT);
    ib::assert_(counters.find("inverse")->one_k == Counter::OneK::Is1000, "a thousand is the default");
}

// MARK: setting and counting

static void body_set_twice(State& state)
{
    auto done = 0.0;
    state.set_counter("progress", done);
    for (auto _ : state)
    {
        spend_one_iteration();

        // the counter is there: this neither adds an entry nor allocates
        done += 1.0;
        state.set_counter("progress", done);
    }
    state.set_counter("kibi", 2048.0, Counter::DEFAULTS, Counter::OneK::Is1024);
    state.set_counter("kibi", 4096.0, Counter::DEFAULTS, Counter::OneK::Is1024);
}

IB_TEST(counter_set_again_replaces_the_value)
{
    const auto results = run_counters(body_set_twice);
    const auto& counters = results.non_aggregates[0].counters;
    ib::assert_eq(counters.len(), 2U);

    // the last value that was set
    ib::assert_eq(reported(results, "progress"), f64(COUNTER_ITERATIONS));
    ib::assert_eq(reported(results, "kibi"), 4096.0);
    ib::assert_(counters.find("kibi")->one_k == Counter::OneK::Is1024, "the base is kept");
}

static void body_counts(State& state)
{
    // made before the loop, so that counting in the loop allocates nothing
    auto& hits = state.counter("hits");
    for (auto _ : state)
    {
        spend_one_iteration();
        hits.value += 1.0;
        state.counter("twice").value += 2.0;
    }
}

IB_TEST(counter_can_be_counted_in)
{
    const auto results = run_counters(body_counts);
    ib::assert_eq(reported(results, "hits"), f64(COUNTER_ITERATIONS));
    ib::assert_eq(reported(results, "twice"), 2.0 * f64(COUNTER_ITERATIONS));
}

static void body_many_counters(State& state)
{
    // a reference to a counter holds while more are added, before it and after it in the order of the names
    auto& middle = state.counter("m");
    middle.value = 1.0;

    const Str names[] = {"a", "z", "b", "y", "c", "x", "d", "w", "e", "v", "f", "u", "g", "t", "h", "s"};
    for (const auto name : names)
    {
        state.set_counter(name, 100.0);
        middle.value += 1.0;
    }

    for (auto _ : state)
    {
        spend_one_iteration();
    }
    ib::assert_(&middle == &state.counter("m"), "the counter did not move");
}

IB_TEST(counter_reference_holds_while_counters_are_added)
{
    const auto results = run_counters(body_many_counters);
    ib::assert_eq(results.non_aggregates[0].counters.len(), 17U);
    ib::assert_eq(reported(results, "m"), 17.0);
    ib::assert_eq(reported(results, "a"), 100.0);
    ib::assert_eq(reported(results, "s"), 100.0);
}

static void body_new_counter_starts_at_zero(State& state)
{
    for (auto _ : state)
    {
        spend_one_iteration();
    }
    ib::assert_eq(state.counter("fresh").value, 0.0);
    ib::assert_eq(state.counter("fresh").flags, Counter::DEFAULTS);

    state.counter("fresh").flags = Counter::IS_RATE;
    state.counter("fresh").value = 8.0;
}

IB_TEST(counter_that_is_asked_for_starts_at_zero)
{
    const auto results = run_counters(body_new_counter_starts_at_zero);
    ib::assert_eq(reported(results, "fresh"), 8.0 / COUNTER_CPU_TIME);
}

static void body_through_the_container(State& state)
{
    for (auto _ : state)
    {
        spend_one_iteration();
    }
    state.counters().set("direct", Counter{5.0, Counter::IS_ITERATION_INVARIANT});
    state.set_counter("shortcut", 5.0, Counter::IS_ITERATION_INVARIANT);
}

IB_TEST(counter_shortcuts_are_the_container)
{
    const auto results = run_counters(body_through_the_container);
    ib::assert_eq(reported(results, "direct"), reported(results, "shortcut"));
}

// MARK: bytes and items

static void body_bytes_and_items(State& state)
{
    for (auto _ : state)
    {
        spend_one_iteration();
    }
    state.set_bytes_processed(state.iterations() * 1024);
    state.set_items_processed(state.iterations());
    state.set_counter("plain", 1.0);
}

IB_TEST(counter_bytes_and_items_are_rates)
{
    const auto results = run_counters(body_bytes_and_items);
    const auto& counters = results.non_aggregates[0].counters;
    ib::assert_eq(counters.len(), 3U);

    // 64 KiB and 64 items in a sixteenth of a second
    ib::assert_eq(reported(results, "bytes_per_second"), 1048576.0);
    ib::assert_eq(reported(results, "items_per_second"), 1024.0);

    // bytes are counted in powers of 1024, items in powers of 1000
    ib::assert_(counters.find("bytes_per_second")->one_k == Counter::OneK::Is1024, "bytes are binary");
    ib::assert_(counters.find("items_per_second")->one_k == Counter::OneK::Is1000, "items are decimal");
}

// MARK: repetitions and failures

// how many times the body below has run
static auto run_number() -> i32&
{
    static auto number = 0;
    return number;
}

static void body_grows_with_every_run(State& state)
{
    for (auto _ : state)
    {
        spend_one_iteration();
    }
    run_number() += 1;
    state.set_counter("run", f64(run_number()));
}

IB_TEST(counter_of_a_repeated_benchmark_is_aggregated)
{
    run_number() = 0;
    const auto results = run_counters(body_grows_with_every_run, [](Benchmark& b) { b.repeats(4); });
    ib::assert_eq(results.non_aggregates.len(), 4U);

    // the runs reported 1, 2, 3 and 4
    const auto value_of = [&](Str aggregate) -> f64
    {
        for (const auto& run : results.aggregates_only)
        {
            if (run.aggregate_name == aggregate)
            {
                return run.counters.find("run")->value;
            }
        }
        ib::assert_(false, "there is no aggregate called `{}`", aggregate);
        return 0.0;
    };
    ib::assert_eq(value_of("mean"), 2.5);
    ib::assert_eq(value_of("median"), 2.5);
    ib::assert_eq(value_of("min"), 1.0);
    ib::assert_eq(value_of("max"), 4.0);
    ib::assert_flt_eq(value_of("stddev"), 1.2909944487358056);
    ib::assert_flt_eq(value_of("cv"), 1.2909944487358056 / 2.5);
}

static void body_fails(State& state)
{
    state.set_counter("before", 1.0);
    state.skip_with_error("no result");
    for (auto _ : state)
    {
        spend_one_iteration();
    }
}

IB_TEST(counter_of_a_run_that_failed_is_not_reported)
{
    const auto results = run_counters(body_fails);
    ib::assert_(results.non_aggregates[0].skipped == Skipped::WithError, "the run failed");
    ib::assert_eq(results.non_aggregates[0].counters.len(), 0U);
}

// MARK: finish

IB_TEST(counters_finish_applies_the_flags_in_order)
{
    auto counters = UserCounters{};
    counters.set("all",
        Counter{6.0, Counter::IS_RATE | Counter::AVG_THREADS | Counter::IS_ITERATION_INVARIANT | Counter::INVERT});
    counters.set("plain", Counter{6.0});

    // 6 a half-second is 12 a second, over 4 threads is 3, times 8 iterations is 24, inverted is a 24th
    counters.finish(8, 0.5, 4.0);
    ib::assert_eq(counters.find("all")->value, 1.0 / 24.0);
    ib::assert_eq(counters.find("plain")->value, 6.0);
}

IB_TEST(counters_increment_adds_what_is_in_both)
{
    auto total = UserCounters{};
    total.set("both", Counter{1.0, Counter::IS_RATE});
    total.set("only_here", Counter{10.0});

    auto other = UserCounters{};
    other.set("both", Counter{2.0, Counter::IS_RATE});
    other.set("only_there", Counter{20.0, Counter::AVG_THREADS});

    total.increment(other);
    ib::assert_eq(total.len(), 3U);
    ib::assert_eq(total.find("both")->value, 3.0);
    ib::assert_eq(total.find("only_here")->value, 10.0);

    // a counter the other one brings comes with its flags
    ib::assert_eq(total.find("only_there")->value, 20.0);
    ib::assert_eq(total.find("only_there")->flags, Counter::AVG_THREADS);
}

IB_TEST(counters_same_names)
{
    auto a = UserCounters{};
    a.set("x", Counter{1.0});
    a.set("y", Counter{2.0});

    auto b = UserCounters{};
    b.set("y", Counter{20.0, Counter::IS_RATE});
    b.set("x", Counter{10.0});
    ib::assert_(a.same_names(b), "values and flags do not matter");
    ib::assert_(a.same_names(a), "a set has its own names");

    b.set("z", Counter{});
    ib::assert_(!a.same_names(b), "one more name");
    ib::assert_(!b.same_names(a), "one name less");

    auto c = UserCounters{};
    c.set("x", Counter{});
    c.set("w", Counter{});
    ib::assert_(!a.same_names(c), "the same count of other names");
}

IB_TEST(counters_are_found_wherever_they_are)
{
    // names in an order that is not theirs, with prefixes of each other and the empty name among them
    const Str names[] = {"m", "b", "zz", "a", "mm", "c", "", "ab", "z", "ma", "k", "abc", "y"};
    const auto count = usize{13};

    auto counters = UserCounters{};
    for (auto i = usize{0}; i < count; ++i)
    {
        counters.set(names[i], Counter{f64(i)});

        // every counter that is there so far is found after every insertion
        for (auto j = usize{0}; j <= i; ++j)
        {
            ib::assert_(counters.find(names[j]).is_some(), "`{}` is found after `{}` was added", names[j], names[i]);
        }
    }
    ib::assert_eq(counters.len(), count);

    // they are kept in the order of their names
    const auto entries = counters.entries();
    for (auto i = usize{1}; i < entries.len(); ++i)
    {
        ib::assert_lt(entries[i - 1].name.as_str().cmp(entries[i].name.as_str()), 0);
    }

    // each is found with its own value, by all three ways of asking, and asking adds nothing
    for (auto i = usize{0}; i < count; ++i)
    {
        ib::assert_eq(counters.find(names[i])->value, f64(i));
        ib::assert_eq(counters.find_mut(names[i])->value, f64(i));
        ib::assert_eq(counters.get_or_insert(names[i]).value, f64(i));
    }
    ib::assert_eq(counters.len(), count);

    // Names that are not there: before the first, between two, a prefix of one, one with more behind it, after
    // the last, and one that differs only in its case.
    const Str missing[] = {"0", "aa", "abcd", "l", "mz", "zzz", "A", "ZZ", "abd"};
    for (const auto name : missing)
    {
        ib::assert_(counters.find(name).is_none(), "`{}` is not there", name);
        ib::assert_(counters.find_mut(name).is_none(), "`{}` is not there", name);
    }
    ib::assert_eq(counters.len(), count);

    // a name that is asked for with `get_or_insert` lands in its place
    counters.get_or_insert("l").value = 99.0;
    ib::assert_eq(counters.len(), count + 1);
    ib::assert_eq(counters.find("l")->value, 99.0);
    for (auto i = usize{1}; i < counters.entries().len(); ++i)
    {
        ib::assert_lt(counters.entries()[i - 1].name.as_str().cmp(counters.entries()[i].name.as_str()), 0);
    }
    for (auto i = usize{0}; i < count; ++i)
    {
        ib::assert_eq(counters.find(names[i])->value, f64(i));
    }
}

IB_TEST(counters_of_an_empty_set)
{
    auto counters = UserCounters{};
    ib::assert_(counters.find("a").is_none(), "an empty set has no counter");
    ib::assert_(counters.find("").is_none(), "not even one without a name");
    ib::assert_(counters.find_mut("a").is_none(), "an empty set has no counter");
    ib::assert_eq(counters.len(), 0U);

    counters.set("only", Counter{7.0});
    ib::assert_eq(counters.find("only")->value, 7.0);
    ib::assert_(counters.find("onl").is_none(), "a prefix of the only name");
    ib::assert_(counters.find("only_").is_none(), "the only name with more behind it");
}

}  // namespace ib::bench::test
