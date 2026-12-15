// Copyright The Google Benchmark Authors. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's test/reporter_list_gtest.cc to the ib standard library (no STL). The
// benchmarks are selected with a glob where upstream has a regular expression. See docs/THIRD_PARTY.md.

#include "ib/bench/bench.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

static void reporter_list_dummy(State& state)
{
    for (auto _ : state)
    {
    }
}

// Two benchmarks that the filter selects and one that it does not, expanded the way `run_specified_benchmarks`
// expands them for `--benchmark_list_tests`.
struct ListTestBenchmarks
{
    Registry reg;
    Vec<Instance> instances;

public:
    ListTestBenchmarks()
    {
        reg.add("BM_ReporterListFirst", reporter_list_dummy);
        reg.add("BM_Other", reporter_list_dummy);
        reg.add("BM_ReporterListSecond", reporter_list_dummy);

        auto err = String{};
        ib::assert_(
            reg.find(instances, err, TimeUnit::Nanosecond, Filter::parse("BM_ReporterList*")), "the registry expands");
    }

    ListTestBenchmarks(const ListTestBenchmarks&) = IB_DECL_DELETE("the instances belong to this registry");
    ListTestBenchmarks& operator=(const ListTestBenchmarks&) = IB_DECL_DELETE("the instances belong to this registry");
};

IB_TEST(reporter_list_finds_registered_benchmarks)
{
    const auto benchmarks = ListTestBenchmarks{};
    ib::assert_eq(benchmarks.instances.len(), 2U);
}

IB_TEST(reporter_list_default_lists_one_name_per_line)
{
    const auto benchmarks = ListTestBenchmarks{};

    auto out = String{};
    auto err = String{};
    auto reporter = ConsoleReporter{Sink{out}, Sink{err}};
    reporter.list(benchmarks.instances.as_slice());

    ib::assert_eq(out, Str{"BM_ReporterListFirst\nBM_ReporterListSecond\n"});
    ib::assert_eq(err, Str{""});
}

IB_TEST(reporter_list_json_lists_names_in_benchmarks_array)
{
    const auto benchmarks = ListTestBenchmarks{};

    auto out = String{};
    auto reporter = JsonReporter{Sink{out}};
    reporter.list(benchmarks.instances.as_slice());

    ib::assert_eq(out, Str{"{\n"
                           "  \"benchmarks\": [\n"
                           "    {\n"
                           "      \"name\": \"BM_ReporterListFirst\"\n"
                           "    },\n"
                           "    {\n"
                           "      \"name\": \"BM_ReporterListSecond\"\n"
                           "    }\n"
                           "  ]\n"
                           "}\n"});
}

IB_TEST(reporter_list_json_lists_no_benchmarks)
{
    auto out = String{};
    auto reporter = JsonReporter{Sink{out}};
    reporter.list({});

    ib::assert_eq(out, Str{"{\n"
                           "  \"benchmarks\": [\n"
                           "  ]\n"
                           "}\n"});
}

IB_TEST(reporter_list_csv_lists_name_column)
{
    const auto benchmarks = ListTestBenchmarks{};

    auto out = String{};
    auto err = String{};
    auto reporter = CsvReporter{Sink{out}, Sink{err}};
    reporter.list(benchmarks.instances.as_slice());

    ib::assert_eq(out, Str{"name\n"
                           "\"BM_ReporterListFirst\"\n"
                           "\"BM_ReporterListSecond\"\n"});
    ib::assert_eq(err, Str{""});
}

IB_TEST(reporter_list_is_what_the_list_flag_prints)
{
    // the flag hands the selected benchmarks to the reporter of the format, and runs nothing
    auto benchmarks = ListTestBenchmarks{};

    const Str args[] = {"--benchmark_list_tests", "--benchmark_filter=BM_ReporterList*", "--benchmark_format=json"};
    const auto options = bench::parse_options(args).unwrap_unchecked();

    auto out = String{};
    auto err = String{};
    const auto selected = bench::run_specified_benchmarks(options, benchmarks.reg, Context{}, Sink{out}, Sink{err});
    ib::assert_(selected.is_ok(), "listing succeeds");
    ib::assert_eq(*selected.as_ok(), 2U);

    ib::assert_eq(out, Str{"{\n"
                           "  \"benchmarks\": [\n"
                           "    {\n"
                           "      \"name\": \"BM_ReporterListFirst\"\n"
                           "    },\n"
                           "    {\n"
                           "      \"name\": \"BM_ReporterListSecond\"\n"
                           "    }\n"
                           "  ]\n"
                           "}\n"});
    ib::assert_eq(err, Str{""});
}

}  // namespace ib::bench::test
