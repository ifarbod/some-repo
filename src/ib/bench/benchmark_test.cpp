// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/benchmark_test.cc to the ib standard library (no STL). Upstream's
// file is a program that passes when all of its benchmarks run. Here they are run by a test, on clocks that only
// they move: the work is the work upstream does, with ib's containers in place of the standard ones, and what it
// costs is said instead of measured, so that the runner does the same with it on every machine. Where the full
// work would make a test of minutes, it is cut down and the comment says so. The test then compares the
// instances with the ones upstream lists, with functions and types called what they are called here, and
// checks what the benchmarks reported. See docs/THIRD_PARTY.md.

#include "ib/bench/golden/suite.hpp"
#include "ib/collections/hash.hpp"
#include "ib/collections/queue.hpp"
#include "ib/sync/mutex.hpp"

namespace ib::bench::test
{

// the registry the macros of this file fill
static auto benchmark_test_registry() -> Registry&
{
    static auto reg = Registry{};
    return reg;
}

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#undef IB_BENCH_REGISTRY
#define IB_BENCH_REGISTRY benchmark_test_registry()
// NOLINTEND(cppcoreguidelines-macro-usage)

// What a step of the loops below costs on the clocks of the benchmarks, in seconds. A power of two, like every
// time here, so that the sums are exact.
static constexpr f64 STEP = 1.0 / 1048576.0;

// Takes the time of `steps` steps, and of no fewer than 1024: a benchmark whose iterations take next to no time
// is run for a great many of them, which a test has no use for.
static void spend_steps(i64 steps)
{
    const auto secs = f64(cmp::max(steps, i64{1024})) * STEP;
    golden::spend(secs, secs);
}

#if COMPILER(GCC) || COMPILER(CLANG)
[[gnu::noinline]]
#endif
static auto factorial(i32 n) -> i32
{
    return (n == 1) ? 1 : n * factorial(n - 1);
}

static auto calculate_pi(i32 depth) -> f64
{
    auto pi = 0.0;
    for (auto i = 0; i < depth; ++i)
    {
        const auto numerator = f64(((i % 2) * 2) - 1);
        const auto denominator = f64((2 * i) - 1);
        pi += numerator / denominator;
    }
    return (pi - 1.0) * 4;
}

static auto construct_random_set(i64 size) -> collections::HashSet<i64>
{
    auto s = collections::HashSet<i64>{};
    for (auto i = i64{0}; i < size; ++i)
    {
        s.insert(i);
    }
    return s;
}

// what `rand()` is to upstream's benchmark
static auto next_random(u32& seed) -> i64
{
    seed = seed * 1664525U + 1013904223U;
    return i64(seed >> 1U);
}

static auto test_vector_mu() -> sync::Mutex&
{
    static auto mu = sync::Mutex{};
    return mu;
}

static auto test_vector() -> Option<Vec<i32>>&
{
    static auto vector = Option<Vec<i32>>{};
    return vector;
}

static void bm_factorial(State& state)
{
    auto fac_42 = 0;
    for (auto _ : state)
    {
        fac_42 = factorial(8);
        golden::spend_iteration();
    }
    // Prevent compiler optimizations
    const auto label = string::format("{}", fac_42);
    state.set_label(label.as_str());
}
BENCHMARK(bm_factorial);
BENCHMARK(bm_factorial).use_real_time();

static void bm_calculate_pi_range(State& state)
{
    auto pi = 0.0;
    for (auto _ : state)
    {
        pi = calculate_pi(i32(state.range(0)));
        spend_steps(state.range(0));
    }
    const auto label = string::format("{}", pi);
    state.set_label(label.as_str());
}
BENCHMARK_RANGE(bm_calculate_pi_range, 1, 1024 * 1024);

static void bm_calculate_pi(State& state)
{
    static const auto depth = 1024;
    for (auto _ : state)
    {
        auto pi = calculate_pi(depth);
        bench::do_not_optimize(pi);
        spend_steps(depth);
    }
}
BENCHMARK(bm_calculate_pi).threads(8);
BENCHMARK(bm_calculate_pi).thread_range(1, 32);
BENCHMARK(bm_calculate_pi).thread_per_cpu();

static void bm_set_insert(State& state)
{
    auto data = collections::HashSet<i64>{};
    auto seed = u32{42};
    for (auto _ : state)
    {
        state.pause_timing();
        data = construct_random_set(state.range(0));
        spend_steps(state.range(0));
        state.resume_timing();
        for (auto j = i64{0}; j < state.range(1); ++j)
        {
            data.insert(next_random(seed));
        }

        // an insert is put at 1/1024 s: as upstream says below, the part that is not timed is the slow one, and
        // a test can only afford a handful of iterations of it
        golden::spend(f64(state.range(1)) / 1024.0, f64(state.range(1)) / 1024.0);
    }
    state.set_items_processed(state.iterations() * state.range(1));
    state.set_bytes_processed(state.iterations() * state.range(1) * i64(sizeof(i32)));
}

// Test many inserts at once to reduce the total iterations needed. Otherwise, the slower, non-timed part of each
// iteration will make the benchmark take forever.
static const Tuple<i64, i64> SET_INSERT_RANGES[] = {{1 << 10, 8 << 10}, {128, 512}};
BENCHMARK(bm_set_insert).ranges(SET_INSERT_RANGES);

template <typename Container, typename ValueType = i32>
static void bm_sequential(State& state)
{
    const auto v = ValueType{42};
    for (auto _ : state)
    {
        auto c = Container{};
        for (auto i = state.range(0); --i;)
        {
            c.push(v);
        }
        spend_steps(state.range(0));
    }
    const auto items_processed = state.iterations() * state.range(0);
    state.set_items_processed(items_processed);
    state.set_bytes_processed(items_processed * i64(sizeof(v)));
}
BENCHMARK_TEMPLATE2(bm_sequential, Vec<i32>, i32).range(1 << 0, 1 << 10);
BENCHMARK_TEMPLATE(bm_sequential, collections::Queue<i32>).range(1 << 0, 1 << 10);
// Test the variadic version of BENCHMARK_TEMPLATE.
BENCHMARK_TEMPLATE(bm_sequential, Vec<i32>, i32).arg(512);

static void bm_string_compare(State& state)
{
    const auto len = usize(state.range(0));
    auto s1 = String::with_capacity(len);
    auto s2 = String::with_capacity(len);
    for (auto i = usize{0}; i < len; ++i)
    {
        s1.push('-');
        s2.push('-');
    }
    for (auto _ : state)
    {
        auto comp = s1.as_str().cmp(s2.as_str());
        bench::do_not_optimize(comp);
        spend_steps(state.range(0));
    }
}
BENCHMARK(bm_string_compare).range(1, 1 << 20);

static void bm_setup_teardown(State& state)
{
    if (state.thread_index() == 0)
    {
        // No need to lock test_vector_mu here as this is running single-threaded.
        test_vector() = Option<Vec<i32>>{Vec<i32>{}};
    }
    auto i = 0;
    for (auto _ : state)
    {
        const auto guard = test_vector_mu().lock();
        if (i % 2 == 0)
        {
            test_vector()->push(i);
        }
        else
        {
            static_cast<void>(test_vector()->pop());
        }
        ++i;
        golden::spend_iteration();
    }
    if (state.thread_index() == 0)
    {
        test_vector() = Option<Vec<i32>>{};
    }
}
BENCHMARK(bm_setup_teardown).thread_per_cpu();

static void bm_long_test(State& state)
{
    auto tracker = 0.0;
    for (auto _ : state)
    {
        // Upstream counts to the argument, which is up to 2^28. This counts to a 4096th of it, and takes the
        // time of the whole count: a second for the longest one.
        for (auto i = i64{0}; i < state.range(0) / 4096; ++i)
        {
            bench::do_not_optimize(tracker += f64(i));
        }
        golden::spend(f64(state.range(0)) / 268435456.0, f64(state.range(0)) / 268435456.0);
    }
}
BENCHMARK(bm_long_test).range(1 << 16, 1 << 28);

static void bm_parallel_memset(State& state)
{
    const auto size = state.range(0) / i64(sizeof(i32));
    const auto thread_size = i32(size) / i32(state.threads());
    const auto from = thread_size * i32(state.thread_index());
    const auto to = from + thread_size;

    if (state.thread_index() == 0)
    {
        auto vector = Vec<i32>{};
        vector.resize(usize(size), 0);
        test_vector() = Option<Vec<i32>>{mem::move(vector)};
    }

    for (auto _ : state)
    {
        auto& vector = *test_vector();
        for (auto i = from; i < to; i++)
        {
            // No need to lock test_vector_mu as ranges do not overlap between threads.
            bench::do_not_optimize(vector[usize(i)] = 1);
        }

        // going over all of it once takes half a second: more iterations than one would make the test slow
        golden::spend(0.5, 0.5);
    }

    if (state.thread_index() == 0)
    {
        test_vector() = Option<Vec<i32>>{};
    }
}
BENCHMARK(bm_parallel_memset).arg(10 << 20).thread_range(1, 4);

static void bm_manual_timing(State& state)
{
    auto slept_for = i64{0};
    const auto microseconds = state.range(0);

    // a "microsecond" of 2^-16 s, which adds up exactly
    const auto sleep_duration = f64(microseconds) / 65536.0;
    const auto clock = testing::FakeThreadClock::clock();

    for (auto _ : state)
    {
        const auto start = clock.real_now();
        // Simulate some useful workload with a sleep: time passes, and none of it on the CPU
        golden::spend(sleep_duration, 0.0);
        const auto end = clock.real_now();

        const auto elapsed = end - start;

        state.set_iteration_time(elapsed);
        slept_for += microseconds;
    }
    state.set_items_processed(slept_for);
}
BENCHMARK(bm_manual_timing).range(1, 1 << 14).use_real_time();
BENCHMARK(bm_manual_timing).range(1, 1 << 14).use_manual_time();

template <typename... Args>
static void bm_with_args(State& state, Args&&...)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}
BENCHMARK_CAPTURE(bm_with_args, int_test, 42, 43, 44);
BENCHMARK_CAPTURE(bm_with_args, string_and_pair_test, String::from("abc"), Tuple<i32, f64>{42, 3.8});

static void bm_non_template_args(State& state, i32, f64)
{
    while (state.keep_running())
    {
        golden::spend_iteration();
    }
}
BENCHMARK_CAPTURE(bm_non_template_args, basic_test, 0, 0);

template <typename T, typename U, typename... ExtraArgs>
static void bm_template2_capture(State& state, ExtraArgs&&... extra_args)
{
    static_assert(trait::same_<T, void>);
    static_assert(trait::same_<U, char*>);
    static_assert(sizeof...(ExtraArgs) == 1 && (trait::same_<ExtraArgs, u32> && ...));
    const u32 dummy[sizeof...(ExtraArgs)] = {extra_args...};
    ib::assert_eq(dummy[0], 42U);
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}
BENCHMARK_TEMPLATE2_CAPTURE(bm_template2_capture, void, char*, foo, 42U);
BENCHMARK_CAPTURE((bm_template2_capture<void, char*>), foo, 42U);

template <typename T, typename... ExtraArgs>
static void bm_template1_capture(State& state, ExtraArgs&&... extra_args)
{
    static_assert(trait::same_<T, void>);
    static_assert(sizeof...(ExtraArgs) == 1 && (trait::same_<ExtraArgs, u64> && ...));
    const u64 dummy[sizeof...(ExtraArgs)] = {extra_args...};
    ib::assert_eq(dummy[0], 24U);
    for (auto _ : state)
    {
        golden::spend_iteration();
    }
}
BENCHMARK_TEMPLATE1_CAPTURE(bm_template1_capture, void, foo, u64{24});
BENCHMARK_CAPTURE(bm_template1_capture<void>, foo, u64{24});

static void bm_thread_ranges(State& st)
{
    switch (st.range(0))
    {
        case 1:
            ib::assert_(st.threads() == 1 || st.threads() == 2 || st.threads() == 4 || st.threads() == 8,
                "case 1 runs on 1, 2, 4 and 8 threads, not on {}", st.threads());
            break;
        case 2:
            ib::assert_(st.threads() == 1 || st.threads() == 4 || st.threads() == 16,
                "case 2 runs on 1, 4 and 16 threads, not on {}", st.threads());
            break;
        case 3:
            ib::assert_(st.threads() == 2 || st.threads() == 4 || st.threads() == 16 || st.threads() == 32,
                "case 3 runs on 2, 4, 16 and 32 threads, not on {}", st.threads());
            break;
        default:
            ib::assert_(false, "Invalid test case number");
    }
    while (st.keep_running())
    {
        golden::spend_iteration();
    }
}
BENCHMARK(bm_thread_ranges).arg(1).thread_range(1, 8);
BENCHMARK(bm_thread_ranges).arg(2).thread_range(1, 16, 4);
BENCHMARK(bm_thread_ranges).arg(3).thread_range(2, 32, 4);

static void bm_dense_thread_ranges(State& st)
{
    switch (st.range(0))
    {
        case 1:
            ib::assert_(st.threads() == 1 || st.threads() == 2 || st.threads() == 3,
                "case 1 runs on 1, 2 and 3 threads, not on {}", st.threads());
            break;
        case 2:
            ib::assert_(st.threads() == 1 || st.threads() == 3 || st.threads() == 4,
                "case 2 runs on 1, 3 and 4 threads, not on {}", st.threads());
            break;
        case 3:
            ib::assert_(st.threads() == 5 || st.threads() == 8 || st.threads() == 11 || st.threads() == 14,
                "case 3 runs on 5, 8, 11 and 14 threads, not on {}", st.threads());
            break;
        default:
            ib::assert_(false, "Invalid test case number");
    }
    while (st.keep_running())
    {
        golden::spend_iteration();
    }
}
BENCHMARK(bm_dense_thread_ranges).arg(1).dense_thread_range(1, 3);
BENCHMARK(bm_dense_thread_ranges).arg(2).dense_thread_range(1, 4, 2);
BENCHMARK(bm_dense_thread_ranges).arg(3).dense_thread_range(5, 14, 3);

static void bm_benchmark_name(State& state)
{
    for (auto _ : state)
    {
        golden::spend_iteration();
    }

    // Check that the benchmark name is passed correctly to `state`.
    ib::assert_eq(state.name(), Str{"bm_benchmark_name"});
}
BENCHMARK(bm_benchmark_name);

// what upstream's std::complex<double> is to the benchmark below: a type to make an object of
struct TestComplex
{
    f64 re = 0.0;
    f64 im = 0.0;
};

// regression test for #1446
template <typename Type>
static void bm_templated_test(State& state)
{
    for (auto _ : state)
    {
        auto created_string = Type{};
        bench::do_not_optimize(created_string);
        golden::spend_iteration();
    }
}

static const auto bm_templated_test_double = bm_templated_test<TestComplex>;
BENCHMARK(bm_templated_test_double);

// MARK: the tests

static void run_benchmark_test(golden::Suite& suite)
{
    suite.use(benchmark_test_registry());
    suite.run();
}

static auto benchmark_test_suite() -> const golden::Suite&
{
    static auto suite = golden::Suite{};
    static const auto ran = (run_benchmark_test(suite), true);
    static_cast<void>(ran);
    return suite;
}

IB_TEST(benchmark_test_registers_what_upstream_registers)
{
    // What upstream's program lists, with the CPU count of the machine left open. The names of the functions
    // and of the template arguments are the ones of this file: upstream's list has "BM_Factorial" and
    // "BM_Sequential<std::vector<int>,int>/1".
    const Str expected[] = {
        "bm_factorial",
        "bm_factorial/real_time",
        "bm_calculate_pi_range/1",
        "bm_calculate_pi_range/8",
        "bm_calculate_pi_range/64",
        "bm_calculate_pi_range/512",
        "bm_calculate_pi_range/4096",
        "bm_calculate_pi_range/32768",
        "bm_calculate_pi_range/262144",
        "bm_calculate_pi_range/1048576",
        "bm_calculate_pi/threads:8",
        "bm_calculate_pi/threads:1",
        "bm_calculate_pi/threads:2",
        "bm_calculate_pi/threads:4",
        "bm_calculate_pi/threads:8",
        "bm_calculate_pi/threads:16",
        "bm_calculate_pi/threads:32",
        "bm_calculate_pi/threads:{cpus}",
        "bm_set_insert/1024/128",
        "bm_set_insert/4096/128",
        "bm_set_insert/8192/128",
        "bm_set_insert/1024/512",
        "bm_set_insert/4096/512",
        "bm_set_insert/8192/512",
        "bm_sequential<Vec<i32>,i32>/1",
        "bm_sequential<Vec<i32>,i32>/8",
        "bm_sequential<Vec<i32>,i32>/64",
        "bm_sequential<Vec<i32>,i32>/512",
        "bm_sequential<Vec<i32>,i32>/1024",
        "bm_sequential<collections::Queue<i32>>/1",
        "bm_sequential<collections::Queue<i32>>/8",
        "bm_sequential<collections::Queue<i32>>/64",
        "bm_sequential<collections::Queue<i32>>/512",
        "bm_sequential<collections::Queue<i32>>/1024",
        "bm_sequential<Vec<i32>, i32>/512",
        "bm_string_compare/1",
        "bm_string_compare/8",
        "bm_string_compare/64",
        "bm_string_compare/512",
        "bm_string_compare/4096",
        "bm_string_compare/32768",
        "bm_string_compare/262144",
        "bm_string_compare/1048576",
        "bm_setup_teardown/threads:{cpus}",
        "bm_long_test/65536",
        "bm_long_test/262144",
        "bm_long_test/2097152",
        "bm_long_test/16777216",
        "bm_long_test/134217728",
        "bm_long_test/268435456",
        "bm_parallel_memset/10485760/threads:1",
        "bm_parallel_memset/10485760/threads:2",
        "bm_parallel_memset/10485760/threads:4",
        "bm_manual_timing/1/real_time",
        "bm_manual_timing/8/real_time",
        "bm_manual_timing/64/real_time",
        "bm_manual_timing/512/real_time",
        "bm_manual_timing/4096/real_time",
        "bm_manual_timing/16384/real_time",
        "bm_manual_timing/1/manual_time",
        "bm_manual_timing/8/manual_time",
        "bm_manual_timing/64/manual_time",
        "bm_manual_timing/512/manual_time",
        "bm_manual_timing/4096/manual_time",
        "bm_manual_timing/16384/manual_time",
        "bm_with_args/int_test",
        "bm_with_args/string_and_pair_test",
        "bm_non_template_args/basic_test",
        "bm_template2_capture<void,char*>/foo",
        "(bm_template2_capture<void, char*>)/foo",
        "bm_template1_capture<void>/foo",
        "bm_template1_capture<void>/foo",
        "bm_thread_ranges/1/threads:1",
        "bm_thread_ranges/1/threads:2",
        "bm_thread_ranges/1/threads:4",
        "bm_thread_ranges/1/threads:8",
        "bm_thread_ranges/2/threads:1",
        "bm_thread_ranges/2/threads:4",
        "bm_thread_ranges/2/threads:16",
        "bm_thread_ranges/3/threads:2",
        "bm_thread_ranges/3/threads:4",
        "bm_thread_ranges/3/threads:16",
        "bm_thread_ranges/3/threads:32",
        "bm_dense_thread_ranges/1/threads:1",
        "bm_dense_thread_ranges/1/threads:2",
        "bm_dense_thread_ranges/1/threads:3",
        "bm_dense_thread_ranges/2/threads:1",
        "bm_dense_thread_ranges/2/threads:3",
        "bm_dense_thread_ranges/2/threads:4",
        "bm_dense_thread_ranges/3/threads:5",
        "bm_dense_thread_ranges/3/threads:8",
        "bm_dense_thread_ranges/3/threads:11",
        "bm_dense_thread_ranges/3/threads:14",
        "bm_benchmark_name",
        "bm_templated_test_double",
    };
    benchmark_test_suite().expect_upstream_names(expected);
}

IB_TEST(benchmark_test_every_benchmark_runs)
{
    const auto& suite = benchmark_test_suite();

    // every instance reports once, and none fails: the assertions in the benchmarks held
    ib::assert_eq(suite.ran, 95U);
    ib::assert_eq(suite.runs.len(), 95U);
    for (const auto& run : suite.runs)
    {
        ib::assert_(run.skipped == Skipped::No, "`{}` ran", run.benchmark_name());
        ib::assert_gt(run.iterations, IterationCount{0});
    }
    ib::assert_(test_vector().is_none(), "the last benchmark that shared the vector put it away");
}

IB_TEST(benchmark_test_labels_say_what_was_computed)
{
    const auto& suite = benchmark_test_suite();

    // 8!
    ib::assert_eq(suite.find("bm_factorial").report_label, Str{"40320"});
    ib::assert_eq(suite.find("bm_factorial#1/real_time").report_label, Str{"40320"});

    // the series converges slowly: a million terms give six digits
    ib::assert_(suite.find("bm_calculate_pi_range/1048576").report_label.as_str().starts_with("3.14159"),
        "a long series comes close to pi: {}", suite.find("bm_calculate_pi_range/1048576").report_label);
    ib::assert_(suite.find("bm_calculate_pi_range/512").report_label.as_str().starts_with("3.1"),
        "a short series comes less close: {}", suite.find("bm_calculate_pi_range/512").report_label);
}

IB_TEST(benchmark_test_rates_come_from_what_was_processed)
{
    const auto& suite = benchmark_test_suite();

    // 128 inserts in 128/1024 s, of four bytes each; the time the set took to build is not in it
    const auto& set_insert = suite.find("bm_set_insert/8192/128");
    ib::assert_eq(set_insert.counters.find("items_per_second")->value, 1024.0);
    ib::assert_eq(set_insert.counters.find("bytes_per_second")->value, 4096.0);
    ib::assert_eq(set_insert.get_adjusted_cpu_time(), 128.0 / 1024.0 * 1e9);

    // 1024 items in 1024 steps
    const auto& sequential = suite.find("bm_sequential<Vec<i32>,i32>/1024");
    ib::assert_eq(sequential.counters.find("items_per_second")->value, 1048576.0);
    ib::assert_eq(sequential.counters.find("bytes_per_second")->value, 4.0 * 1048576.0);

    // A benchmark that sleeps is measured by the wall clock, or by the times it reports itself. Either way it
    // "sleeps" 65536 of its microseconds in a second.
    const auto& by_wall_clock = suite.find("bm_manual_timing/512/real_time");
    ib::assert_eq(by_wall_clock.counters.find("items_per_second")->value, 65536.0);
    ib::assert_eq(by_wall_clock.get_adjusted_real_time(), 512.0 / 65536.0 * 1e9);
    ib::assert_eq(by_wall_clock.get_adjusted_cpu_time(), 0.0);

    const auto& by_itself = suite.find("bm_manual_timing#1/512/manual_time");
    ib::assert_eq(by_itself.counters.find("items_per_second")->value, 65536.0);
    ib::assert_eq(by_itself.get_adjusted_real_time(), 512.0 / 65536.0 * 1e9);
}

IB_TEST(benchmark_test_threads_share_the_work)
{
    const auto& suite = benchmark_test_suite();

    // Every thread goes over its part of the vector once, in half a second. One thread has run for long enough
    // after that, and so have two and four between them.
    ib::assert_eq(suite.find("bm_parallel_memset/10485760/threads:1").iterations, IterationCount{1});
    ib::assert_eq(suite.find("bm_parallel_memset/10485760/threads:2").iterations, IterationCount{2});
    ib::assert_eq(suite.find("bm_parallel_memset/10485760/threads:4").iterations, IterationCount{4});
    ib::assert_eq(suite.find("bm_parallel_memset/10485760/threads:4").threads, i64{4});

    ib::assert_eq(suite.find("bm_calculate_pi#1/threads:32").threads, i64{32});
    ib::assert_eq(suite.find("bm_thread_ranges#2/3/threads:32").threads, i64{32});
    ib::assert_eq(suite.find("bm_dense_thread_ranges#2/3/threads:14").threads, i64{14});
}

}  // namespace ib::bench::test
