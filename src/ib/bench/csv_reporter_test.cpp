// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench/csv_reporter.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

static auto csv_escaped(Str s) -> String
{
    auto res = String{};
    detail::append_csv_escaped(res, s);
    return res;
}

IB_TEST(csv_escape_quotes_every_field)
{
    ib::assert_eq(csv_escaped(""), Str{"\"\""});
    ib::assert_eq(csv_escaped("BM_x"), Str{"\"BM_x\""});
    ib::assert_eq(csv_escaped("alloc/vec/push/4096"), Str{"\"alloc/vec/push/4096\""});
}

IB_TEST(csv_escape_doubles_quotes)
{
    ib::assert_eq(csv_escaped("say \"hi\""), Str{"\"say \"\"hi\"\"\""});
    ib::assert_eq(csv_escaped("\""), Str{"\"\"\"\""});
}

IB_TEST(csv_escape_keeps_commas_and_newlines_inside_the_quotes)
{
    // RFC 4180: inside quotes a comma and a line break are part of the field
    ib::assert_eq(csv_escaped("a,b"), Str{"\"a,b\""});
    ib::assert_eq(csv_escaped("a\nb"), Str{"\"a\nb\""});
}

// MARK: the reporter

static auto csv_run(Str name) -> Run
{
    // one iteration that took a nanosecond
    auto res = Run{};
    res.run_name.function_name = String::from(name);
    res.iterations = 1;
    res.real_accumulated_time = 1e-9;
    res.cpu_accumulated_time = 1e-9;
    return res;
}

static auto one(Run run) -> Vec<Run>
{
    auto res = Vec<Run>{};
    res.push(mem::move(run));
    return res;
}

IB_TEST(csv_header_has_the_fixed_columns)
{
    auto out = String{};
    auto err = String{};
    auto reporter = CsvReporter{Sink{out}, Sink{err}};

    reporter.report_runs(one(csv_run("plain")).as_slice());
    reporter.finalize();

    ib::assert_eq(out, Str{"name,iterations,real_time,cpu_time,time_unit,bytes_per_second,items_per_second,label,error_"
                           "occurred,error_message\n"
                           "\"plain\",1,1,1,ns,,,,,\n"});
    ib::assert_eq(err, Str{""});
}

IB_TEST(csv_counters_of_the_first_report_are_the_columns)
{
    auto out = String{};
    auto err = String{};
    auto reporter = CsvReporter{Sink{out}, Sink{err}};

    // the columns come out sorted by name, and the two rates keep the columns they always have
    auto first = csv_run("first");
    first.counters.set("zeta", Counter{1.0});
    first.counters.set("alpha", Counter{2.5});
    first.counters.set("bytes_per_second", Counter{1024.0});
    reporter.report_runs(one(mem::move(first)).as_slice());

    // a run that does not have a counter leaves its cell empty
    auto second = csv_run("second");
    second.counters.set("zeta", Counter{3.0});
    reporter.report_runs(one(mem::move(second)).as_slice());

    ib::assert_eq(out, Str{"name,iterations,real_time,cpu_time,time_unit,bytes_per_second,items_per_second,label,error_"
                           "occurred,error_message,\"alpha\",\"zeta\"\n"
                           "\"first\",1,1,1,ns,1024,,,,,2.5,1\n"
                           "\"second\",1,1,1,ns,,,,,,,3\n"});
    ib::assert_eq(err, Str{""});
}

IB_TEST(csv_counter_that_comes_late_is_left_out)
{
    auto out = String{};
    auto err = String{};
    auto reporter = CsvReporter{Sink{out}, Sink{err}};

    auto first = csv_run("first");
    first.counters.set("zeta", Counter{1.0});
    reporter.report_runs(one(mem::move(first)).as_slice());

    // "late" was not in the first report: there is no column to put it in
    auto second = csv_run("second");
    second.counters.set("late", Counter{7.0});
    second.counters.set("zeta", Counter{2.0});
    reporter.report_runs(one(mem::move(second)).as_slice());

    auto third = csv_run("third");
    third.counters.set("late", Counter{8.0});
    third.counters.set("items_per_second", Counter{5.0});
    reporter.report_runs(one(mem::move(third)).as_slice());

    ib::assert_eq(out, Str{"name,iterations,real_time,cpu_time,time_unit,bytes_per_second,items_per_second,label,error_"
                           "occurred,error_message,\"zeta\"\n"
                           "\"first\",1,1,1,ns,,,,,,1\n"
                           "\"second\",1,1,1,ns,,,,,,2\n"
                           "\"third\",1,1,1,ns,,5,,,,\n"});

    // said once, not once per run
    ib::assert_eq(err, Str{"***WARNING*** The CSV report has no column for the counter \"late\": the columns are the "
                           "counters of the first benchmark. The counter is left out.\n"});
}

}  // namespace ib::bench::test
