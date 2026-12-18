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
//
// There are two kinds of results. The scenario below is built here, by hand, and a second time in
// reporter_golden_test.cpp. The suites are the benchmarks of upstream's output tests as ib::bench ran them: their
// results are read from the files that the tests write when IB_BENCH_GOLDEN_DUMP names a directory.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "benchmark/benchmark.h"
#include "complexity.h"
#include "statistics.h"

using namespace benchmark;
typedef BenchmarkReporter::Run Run;

namespace {

const char kDate[] = "2026-01-02T03:04:05+00:00";

std::vector<internal::Statistics>* g_stats = nullptr;

double StatMin(const std::vector<double>& v) { return *std::min_element(v.begin(), v.end()); }
double StatMax(const std::vector<double>& v) { return *std::max_element(v.begin(), v.end()); }

// The two statistics upstream's reporter_output_test adds, both under the empty name: one that is a time, and
// one that is a percentage.
double UserStatistics(const std::vector<double>& v) { return v.back(); }
double UserPercentStatistics(const std::vector<double>&) { return 1. / 100.; }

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

// MARK: the suites

// A suite is one of upstream's output test programs as ib::bench ran it: golden::Suite wrote down the runs of
// every instance, see src/ib/bench/golden/suite.hpp. Here they go the way they go in upstream's RunBenchmarks:
// the aggregates of the repetitions and the complexity fit of a family are computed by upstream's code, and
// upstream's reporters print the lot.

struct InstanceData {
  std::string name;
  int repetitions = 0;
  BigO complexity = oNone;
  BigOFunc* complexity_lambda = nullptr;
  bool display_aggregates_only = false;
  bool file_aggregates_only = false;
  std::vector<internal::Statistics> statistics;
  std::vector<Run> runs;
};

struct SuiteData {
  std::string name;
  bool tabular = false;
  int flag_repetitions = 1;
  std::vector<InstanceData> instances;
};

[[noreturn]] void Fail(const std::string& what) {
  std::cerr << "oracle: " << what << "\n";
  std::exit(1);
}

std::string FromHex(const std::string& hex) {
  if (hex == "-") {
    return "";
  }
  std::string text;
  for (size_t i = 0; i + 1 < hex.size(); i += 2) {
    text.push_back(static_cast<char>(std::stoi(hex.substr(i, 2), nullptr, 16)));
  }
  return text;
}

double FromBits(const std::string& hex) {
  const uint64_t bits = std::stoull(hex, nullptr, 16);
  double value = 0.0;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

// the curves the suites pass to `complexity`, by the names they gave them with golden::Suite::name_curve
BigOFunc* NamedCurve(const std::string& id) {
  if (id == "one") {
    return [](IterationCount) { return 1.0; };
  }
  if (id == "n") {
    return [](IterationCount n) -> double { return static_cast<double>(n); };
  }
  if (id == "n_log2_n") {
    return [](IterationCount n) -> double { return static_cast<double>(n) * std::log2(static_cast<double>(n)); };
  }
  Fail("no curve is called " + id);
}

BigO ComplexityOf(const std::string& id) {
  static const std::map<std::string, BigO> kNames = {
      {"none", oNone},      {"o1", o1},       {"n", oN},          {"n_squared", oNSquared},
      {"n_cubed", oNCubed}, {"log_n", oLogN}, {"n_log_n", oNLogN}, {"auto", oAuto},
  };
  const auto it = kNames.find(id);
  if (it == kNames.end()) {
    Fail("no complexity is called " + id);
  }
  return it->second;
}

internal::Statistics StatisticOf(const std::string& name, StatisticUnit unit) {
  static const std::map<std::string, StatisticsFunc*> kFunctions = {
      {"mean", StatisticsMean}, {"median", StatisticsMedian}, {"stddev", StatisticsStdDev},
      {"cv", StatisticsCV},     {"min", StatMin},             {"max", StatMax},
  };
  if (name.empty()) {
    return internal::Statistics(name, unit == kPercentage ? UserPercentStatistics : UserStatistics, unit);
  }
  const auto it = kFunctions.find(name);
  if (it == kFunctions.end()) {
    Fail("no statistic is called " + name);
  }
  return internal::Statistics(name, it->second, unit);
}

TimeUnit TimeUnitOf(const std::string& name) {
  if (name == "ns") return kNanosecond;
  if (name == "us") return kMicrosecond;
  if (name == "ms") return kMillisecond;
  if (name == "s") return kSecond;
  Fail("no time unit is called " + name);
}

SuiteData ReadSuite(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    Fail("cannot read " + path);
  }

  SuiteData suite;
  InstanceData* instance = nullptr;
  Run* run = nullptr;

  std::string line;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    const size_t space = line.find(' ');
    const std::string key = line.substr(0, space);
    const std::string value = space == std::string::npos ? "" : line.substr(space + 1);

    if (key == "suite") {
      suite.name = value;
    } else if (key == "tabular") {
      suite.tabular = value == "1";
    } else if (key == "flag_repetitions") {
      suite.flag_repetitions = std::stoi(value);
    } else if (key == "instance") {
      suite.instances.emplace_back();
      instance = &suite.instances.back();
    } else if (key == "end_instance") {
      instance = nullptr;
    } else if (key == "run") {
      instance->runs.emplace_back();
      run = &instance->runs.back();
    } else if (key == "end_run") {
      run = nullptr;
    } else if (run != nullptr) {
      if (key == "function_name") {
        run->run_name.function_name = FromHex(value);
      } else if (key == "args") {
        run->run_name.args = FromHex(value);
      } else if (key == "min_time") {
        run->run_name.min_time = FromHex(value);
      } else if (key == "min_warmup_time") {
        run->run_name.min_warmup_time = FromHex(value);
      } else if (key == "iterations_part") {
        run->run_name.iterations = FromHex(value);
      } else if (key == "repetitions_part") {
        run->run_name.repetitions = FromHex(value);
      } else if (key == "time_type") {
        run->run_name.time_type = FromHex(value);
      } else if (key == "threads_part") {
        run->run_name.threads = FromHex(value);
      } else if (key == "family_index") {
        run->family_index = std::stoll(value);
      } else if (key == "per_family_instance_index") {
        run->per_family_instance_index = std::stoll(value);
      } else if (key == "label") {
        run->report_label = FromHex(value);
      } else if (key == "skipped") {
        const int skipped = std::stoi(value);
        run->skipped = skipped == 0 ? internal::NotSkipped
                                    : (skipped == 1 ? internal::SkippedWithMessage : internal::SkippedWithError);
      } else if (key == "skip_message") {
        run->skip_message = FromHex(value);
      } else if (key == "iterations") {
        run->iterations = std::stoll(value);
      } else if (key == "threads") {
        run->threads = std::stoll(value);
      } else if (key == "repetition_index") {
        run->repetition_index = std::stoll(value);
      } else if (key == "repetitions_total") {
        run->repetitions = std::stoll(value);
      } else if (key == "time_unit") {
        run->time_unit = TimeUnitOf(value);
      } else if (key == "real") {
        run->real_accumulated_time = FromBits(value);
      } else if (key == "cpu") {
        run->cpu_accumulated_time = FromBits(value);
      } else if (key == "complexity_n") {
        run->complexity_n = std::stoll(value);
      } else if (key == "use_real_time_for_initial_big_o") {
        run->use_real_time_for_initial_big_o = value == "1";
      } else if (key == "counter") {
        std::istringstream fields(value);
        std::string name, bits;
        unsigned long flags = 0;
        int one_k = 0;
        fields >> name >> bits >> flags >> one_k;
        run->counters[FromHex(name)] = Counter(FromBits(bits), static_cast<Counter::Flags>(flags),
                                               one_k == 1024 ? Counter::kIs1024 : Counter::kIs1000);
      } else {
        Fail("a run has no " + key);
      }
    } else if (instance != nullptr) {
      if (key == "name") {
        instance->name = FromHex(value);
      } else if (key == "repetitions") {
        instance->repetitions = std::stoi(value);
      } else if (key == "complexity") {
        const std::string lambda = "lambda:";
        if (value.compare(0, lambda.size(), lambda) == 0) {
          instance->complexity = oLambda;
          instance->complexity_lambda = NamedCurve(value.substr(lambda.size()));
        } else {
          instance->complexity = ComplexityOf(value);
        }
      } else if (key == "display_aggregates_only") {
        instance->display_aggregates_only = value == "1";
      } else if (key == "file_aggregates_only") {
        instance->file_aggregates_only = value == "1";
      } else if (key == "statistic") {
        const size_t sep = value.find(' ');
        const StatisticUnit unit = value.substr(0, sep) == "1" ? kPercentage : kTime;
        instance->statistics.push_back(StatisticOf(FromHex(value.substr(sep + 1)), unit));
      } else {
        Fail("an instance has no " + key);
      }
    } else {
      Fail("unexpected line: " + line);
    }
  }

  // What upstream's runner sets on a run that was not skipped. The pointers are taken only now, when the
  // instances no longer move.
  for (InstanceData& inst : suite.instances) {
    if (inst.runs.empty()) {
      Fail("the instance " + inst.name + " has no runs");
    }
    for (Run& r : inst.runs) {
      r.statistics = &inst.statistics;
      if (r.skipped == internal::NotSkipped) {
        r.complexity = inst.complexity;
        r.complexity_lambda = inst.complexity_lambda;
      }
    }
  }
  return suite;
}

// What RunBenchmarks does with the results of the instances, for one reporter.
template <typename Reporter>
void ReportSuite(Reporter& reporter, const SuiteData& suite, std::string* out, std::string* err) {
  std::ostringstream out_stream;
  std::ostringstream err_stream;
  reporter.SetOutputStream(&out_stream);
  reporter.SetErrorStream(&err_stream);

  // determine the width of the name field using a minimum width of 10
  bool might_have_aggregates = suite.flag_repetitions > 1;
  size_t name_field_width = 10;
  size_t stat_field_width = 0;
  for (const InstanceData& inst : suite.instances) {
    name_field_width = std::max(name_field_width, inst.name.size());
    might_have_aggregates |= inst.repetitions > 1;
    for (const auto& stat : inst.statistics) {
      stat_field_width = std::max(stat_field_width, stat.name_.size());
    }
  }
  if (might_have_aggregates) {
    name_field_width += 1 + stat_field_width;
  }

  BenchmarkReporter::Context context;
  context.name_field_width = name_field_width;

  // keep track of the running times of all instances of each benchmark family
  std::map<int64_t, BenchmarkReporter::PerFamilyRunReports> per_family_reports;
  for (const InstanceData& inst : suite.instances) {
    if (inst.complexity != oNone) {
      per_family_reports[inst.runs.front().family_index].num_runs_total += static_cast<int>(inst.runs.size());
    }
  }

  if (reporter.ReportContext(context)) {
    for (const InstanceData& inst : suite.instances) {
      const std::vector<Run>& non_aggregates = inst.runs;
      std::vector<Run> aggregates = ComputeStats(non_aggregates);

      if (inst.complexity != oNone) {
        auto& reports_for_family = per_family_reports[inst.runs.front().family_index];
        for (const Run& r : non_aggregates) {
          ++reports_for_family.num_runs_done;
          if (r.skipped == internal::NotSkipped) {
            reports_for_family.Runs.push_back(r);
          }
        }
        if (reports_for_family.num_runs_done == reports_for_family.num_runs_total) {
          const auto additional_run_stats = ComputeBigO(reports_for_family.Runs);
          aggregates.insert(aggregates.end(), additional_run_stats.begin(), additional_run_stats.end());
        }
      }

      // if there are no aggregates, do output non-aggregates
      const bool aggregates_only = inst.display_aggregates_only && !aggregates.empty();
      if (!aggregates_only) {
        reporter.ReportRuns(non_aggregates);
      }
      if (!aggregates.empty()) {
        reporter.ReportRuns(aggregates);
      }
    }
  }
  reporter.Finalize();

  *out = out_stream.str();
  *err = err_stream.str();
}

BENCHMARK_DISABLE_DEPRECATED_WARNING
void Suite(const std::string& path) {
  const SuiteData suite = ReadSuite(path);
  std::string out, err;

  ConsoleReporter console(suite.tabular ? ConsoleReporter::OO_Tabular : ConsoleReporter::OO_None);
  ReportSuite(console, suite, &out, &err);
  Section((suite.name + ".console.err").c_str(), PinFirstLine(err));
  Section((suite.name + ".console.out").c_str(), out);

  JSONReporter json;
  ReportSuite(json, suite, &out, &err);
  Section((suite.name + ".json").c_str(), PinJsonDate(out));

  CSVReporter csv;
  ReportSuite(csv, suite, &out, &err);
  Section((suite.name + ".csv.err").c_str(), PinFirstLine(err));
  Section((suite.name + ".csv.out").c_str(), out);
}
BENCHMARK_RESTORE_DEPRECATED_WARNING

}  // namespace

// usage: oracle [<directory with the *.runs files of the suites>]
int main(int argc, char** argv) {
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

  // the suites, in the order of their names so that the output does not depend on the file system
  if (argc > 1) {
    std::vector<std::string> paths;
    for (const auto& entry : std::filesystem::directory_iterator(argv[1])) {
      if (entry.path().extension() == ".runs") {
        paths.push_back(entry.path().string());
      }
    }
    std::sort(paths.begin(), paths.end());
    for (const std::string& path : paths) {
      Suite(path);
    }
  }
  return 0;
}
