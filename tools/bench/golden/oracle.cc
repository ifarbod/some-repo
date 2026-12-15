// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// The oracle of the golden tests of ib::bench: prints what the reporters of upstream Google Benchmark write for
// a fixed set of results. src/ib/bench/reporter_golden_test.cpp builds the same results by hand, hands them to
// the ported reporters, and expects the same text. gen_golden.py turns the output of this program into the
// expected texts, README.md says how to build and run it.
//
// This file is no part of ib: it is built against Google Benchmark, with the standard library, and only when
// the expected texts are made again.
//
// Everything that depends on the machine is pinned: the CPU and system information is overwritten, and the date,
// which upstream reads from the clock, is replaced in the output.

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "benchmark/benchmark.h"
#include "statistics.h"

using namespace benchmark;
typedef BenchmarkReporter::Run Run;

namespace {

const char kDate[] = "2026-01-02T03:04:05+00:00";

std::vector<internal::Statistics>* g_stats = nullptr;

double StatMin(const std::vector<double>& v) { return *std::min_element(v.begin(), v.end()); }
double StatMax(const std::vector<double>& v) { return *std::max_element(v.begin(), v.end()); }

Run MakeRun(const char* function, const char* args, int64_t family, IterationCount iters, double real, double cpu,
            TimeUnit unit) {
  Run r;
  r.run_name.function_name = function;
  r.run_name.args = args;
  r.family_index = family;
  r.per_family_instance_index = 0;
  r.iterations = iters;
  r.real_accumulated_time = real;
  r.cpu_accumulated_time = cpu;
  r.time_unit = unit;
  r.threads = 1;
  r.repetitions = 1;
  r.repetition_index = 0;
  r.statistics = g_stats;
  return r;
}

// The reports of the scenario, in the groups the runner hands them over in.
std::vector<std::vector<Run>> Scenario() {
  std::vector<std::vector<Run>> groups;

  // a plain run
  groups.push_back({MakeRun("alloc/vec/push", "8", 0, 1434, 1434 * 3.0 / 4096.0, 1434 / 2048.0, kNanosecond)});

  // times below one, and a label
  {
    Run r = MakeRun("core/fmt/int", "", 1, 250000000, 0.18, 0.1775, kNanosecond);
    r.report_label = "decimal, \"64 bit\"";
    groups.push_back({r});
  }

  // times below ten, and the two rates
  {
    Run r = MakeRun("core/str/find", "64", 2, 20000000, 0.1234, 0.1222, kNanosecond);
    r.counters["bytes_per_second"] = Counter(10485760000.0, Counter::kIsRate, Counter::kIs1024);
    r.counters["items_per_second"] = Counter(163930000.0, Counter::kIsRate, Counter::kIs1000);
    groups.push_back({r});
  }

  // times below a hundred in microseconds, threads, and user counters of every kind
  {
    Run r = MakeRun("sync/mutex/lock", "", 3, 5000, 0.2345, 0.2301, kMicrosecond);
    r.run_name.threads = "threads:4";
    r.threads = 4;
    r.counters["exp"] = Counter(1500000.0, Counter::kStringifyExponent);
    r.counters["inv"] = Counter(2.5e-7, Counter::kIsRate | Counter::kInvert);
    r.counters["ops"] = Counter(12345678.0);
    r.counters["ratio"] = Counter(0.25);
    r.counters["wide_counter_name"] = Counter(1536.0, Counter::kDefaults, Counter::kIs1024);
    groups.push_back({r});
  }

  // milliseconds
  groups.push_back({MakeRun("io/file/write", "1048576", 4, 10, 12.3456, 0.5, kMillisecond)});

  // a time too large for the column
  groups.push_back({MakeRun("time/sleep", "", 5, 1, 12.5, 0.001, kNanosecond)});

  // Four repetitions and their aggregates. The count and the values are picked so that the sums, the squares
  // and the means are exact. The standard deviation is the difference of two nearly equal numbers: with values
  // that round, a compiler that fuses a multiplication into the subtraction prints other digits than one that
  // does not, and the expected texts would hold on one machine only.
  {
    const double real[] = {0.125, 0.25, 0.375, 0.25};
    const double cpu[] = {0.0625, 0.125, 0.1875, 0.125};
    const double hits[] = {951000.0, 949000.0, 953000.0, 951000.0};
    std::vector<Run> reps;
    for (int i = 0; i < 4; ++i) {
      Run r = MakeRun("map/get", "1024", 6, 1000000, real[i], cpu[i], kNanosecond);
      r.run_name.repetitions = "repeats:4";
      r.repetitions = 4;
      r.repetition_index = i;
      r.counters["hits"] = Counter(hits[i]);
      reps.push_back(r);
    }
    groups.push_back(reps);
    groups.push_back(ComputeStats(reps));
  }

  // an error and a skip
  {
    Run r = MakeRun("fs/read/missing", "", 7, 0, 0.0, 0.0, kNanosecond);
    r.skipped = internal::SkippedWithError;
    r.skip_message = "file not found: \"x\\y.bin\"";
    groups.push_back({r});
  }
  {
    Run r = MakeRun("thread/spawn", "", 8, 0, 0.0, 0.0, kNanosecond);
    r.skipped = internal::SkippedWithMessage;
    r.skip_message = "threads unavailable, skipped";
    groups.push_back({r});
  }

  return groups;
}

// What the two benchmarks of the "golden_run" tests produce when they go through the runner on a clock that
// only they move: see run_golden in reporter_golden_test.cpp.
std::vector<std::vector<Run>> EndToEnd() {
  std::vector<std::vector<Run>> groups;

  // found by the iteration search: 3/4096 s of wall time and 1/2048 s of CPU time per iteration
  {
    Run r = MakeRun("search", "", 0, 1434, 1434 * 3.0 / 4096.0, 1434 / 2048.0, kNanosecond);
    r.counters["calls"] = Counter(1434.0);
    groups.push_back({r});
  }

  // a fixed count, in microseconds, with a label and a rate
  {
    Run r = MakeRun("fixed", "64", 1, 100, 100 * 3.0 / 4096.0, 100 / 2048.0, kMicrosecond);
    r.run_name.iterations = "iterations:100";
    r.report_label = "labelled";
    r.counters["bytes_per_second"] = Counter(100 * 64.0 / (100 / 2048.0), Counter::kIsRate, Counter::kIs1024);
    r.counters["calls"] = Counter(100.0);
    groups.push_back({r});
  }

  return groups;
}

void PinTheMachine() {
  CPUInfo& cpu = const_cast<CPUInfo&>(CPUInfo::Get());
  cpu.num_cpus = 8;
  cpu.scaling = CPUInfo::ENABLED;
  cpu.cycles_per_second = 2993790000.0;
  cpu.caches.clear();
  cpu.caches.push_back({"Data", 1, 32768, 2});
  cpu.caches.push_back({"Instruction", 1, 32768, 2});
  cpu.caches.push_back({"Unified", 2, 1048576, 2});
  cpu.caches.push_back({"Unified", 3, 33554432, 8});
  cpu.load_avg = {0.5, 1.25, 2.0};

  SystemInfo& sys = const_cast<SystemInfo&>(SystemInfo::Get());
  sys.name = "golden-host";
  sys.ASLRStatus = SystemInfo::ASLR::ENABLED;

  BenchmarkReporter::Context::executable_name = "/opt/ib/bin/ib-bench";
}

// the date is the first line of the context a console or CSV report starts with
std::string PinFirstLine(const std::string& text) {
  const size_t eol = text.find('\n');
  return std::string(kDate) + text.substr(eol);
}

std::string PinJsonDate(const std::string& text) {
  const std::string key = "\"date\": \"";
  const size_t begin = text.find(key) + key.size();
  const size_t end = text.find('"', begin);
  return text.substr(0, begin) + kDate + text.substr(end);
}

void Section(const char* name, const std::string& text) {
  std::cout << "@@@ " << name << "\n" << text << "@@@ end\n";
}

template <typename Reporter>
void Report(Reporter& reporter, const std::vector<std::vector<Run>>& groups, size_t name_field_width, std::string* out,
            std::string* err) {
  std::ostringstream out_stream;
  std::ostringstream err_stream;
  reporter.SetOutputStream(&out_stream);
  reporter.SetErrorStream(&err_stream);

  BenchmarkReporter::Context context;
  context.name_field_width = name_field_width;
  reporter.ReportContext(context);
  for (const auto& group : groups) {
    reporter.ReportRuns(group);
  }
  reporter.Finalize();

  *out = out_stream.str();
  *err = err_stream.str();
}

void Console(const char* name, ConsoleReporter::OutputOptions opts, const std::vector<std::vector<Run>>& groups,
             size_t width, bool with_context) {
  ConsoleReporter reporter(opts);
  std::string out, err;
  Report(reporter, groups, width, &out, &err);
  if (with_context) {
    Section((std::string(name) + ".err").c_str(), PinFirstLine(err));
  }
  Section((std::string(name) + ".out").c_str(), out);
}

void Json(const char* name, const std::vector<std::vector<Run>>& groups, size_t width) {
  JSONReporter reporter;
  std::string out, err;
  Report(reporter, groups, width, &out, &err);
  Section(name, PinJsonDate(out));
}

BENCHMARK_DISABLE_DEPRECATED_WARNING
void Csv(const char* name, const std::vector<std::vector<Run>>& groups, size_t width) {
  // the header is made of the counters of the first report, so the reports go in as one
  std::vector<Run> all;
  for (const auto& group : groups) {
    all.insert(all.end(), group.begin(), group.end());
  }

  CSVReporter reporter;
  std::string out, err;
  Report(reporter, {all}, width, &out, &err);
  Section((std::string(name) + ".err").c_str(), PinFirstLine(err));
  Section((std::string(name) + ".out").c_str(), out);
}
BENCHMARK_RESTORE_DEPRECATED_WARNING

}  // namespace

int main() {
  g_stats = new std::vector<internal::Statistics>();
  g_stats->emplace_back("mean", StatisticsMean);
  g_stats->emplace_back("median", StatisticsMedian);
  g_stats->emplace_back("stddev", StatisticsStdDev);
  g_stats->emplace_back("cv", StatisticsCV, kPercentage);
  g_stats->emplace_back("min", StatMin);
  g_stats->emplace_back("max", StatMax);

  PinTheMachine();
  AddCustomContext("branch", "main");
  AddCustomContext("compiler", "clang 23");

  // the longest name, "sync/mutex/lock/threads:4", and room for "_median"
  const size_t width = 25 + 1 + 6;
  const auto groups = Scenario();

  Console("console", ConsoleReporter::OO_None, groups, width, true);
  Console("console_tabular", ConsoleReporter::OO_Tabular, groups, width, false);
  Console("console_color", ConsoleReporter::OO_Color, groups, width, false);
  Console("console_color_tabular", ConsoleReporter::OO_ColorTabular, groups, width, false);
  Json("json", groups, width);
  Csv("csv", groups, width);

  // the longest name is "fixed/64/iterations:100", and nothing is repeated
  const size_t e2e_width = 23;
  const auto e2e = EndToEnd();
  Console("e2e_console", ConsoleReporter::OO_None, e2e, e2e_width, true);
  Json("e2e_json", e2e, e2e_width);
  Csv("e2e_csv", e2e, e2e_width);
  return 0;
}
