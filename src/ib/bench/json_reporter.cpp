// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/json_reporter.cc to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/bench/json_reporter.hpp"

#include "ib/bench/bench.hpp"

namespace ib::bench
{

namespace detail
{

void append_json_escaped(String& out, Str s)
{
    constexpr char HEX[] = "0123456789abcdef";

    for (auto i = usize{0}; i < s.len(); ++i)
    {
        const auto c = s[i];
        switch (c)
        {
            case '\b':
                out.push_str("\\b");
                break;
            case '\f':
                out.push_str("\\f");
                break;
            case '\n':
                out.push_str("\\n");
                break;
            case '\r':
                out.push_str("\\r");
                break;
            case '\t':
                out.push_str("\\t");
                break;
            case '\\':
                out.push_str("\\\\");
                break;
            case '"':
                out.push_str("\\\"");
                break;
            default:
                if (u8(c) < 0x20)
                {
                    // the other control characters, which JSON does not allow raw either
                    const char escaped[] = {'\\', 'u', '0', '0', HEX[u8(c) >> 4], HEX[u8(c) & 0xFU]};
                    out.push_str(Str{escaped, sizeof(escaped)});
                }
                else
                {
                    out.push_str(Str{&s.m_ptr[i], 1});
                }
                break;
        }
    }
}

static void append_json_key(String& out, Str key)
{
    out.push('"');
    detail::append_json_escaped(out, key);
    out.push_str("\": ");
}

void append_json_kv(String& out, Str key, Str value)
{
    append_json_key(out, key);
    out.push('"');
    detail::append_json_escaped(out, value);
    out.push('"');
}

void append_json_kv(String& out, Str key, bool value)
{
    append_json_key(out, key);
    out.push_str(value ? Str{"true"} : Str{"false"});
}

void append_json_kv(String& out, Str key, i64 value)
{
    append_json_key(out, key);
    fmt::write(out, "{}", value);
}

void append_json_kv(String& out, Str key, f64 value)
{
    append_json_key(out, key);

    // neither is JSON, but it is what upstream writes and what its tools read
    if (__builtin_isnan(value))
    {
        out.push_str("NaN");
    }
    else if (__builtin_isinf(value))
    {
        out.push_str(value < 0.0 ? Str{"-Infinity"} : Str{"Infinity"});
    }
    else
    {
        // 17 significant digits: enough to tell any two doubles apart
        detail::append_exp(out, value, 16);
    }
}

}  // namespace detail

static constexpr Str INNER_INDENT = "  ";
static constexpr Str INDENT = "    ";
static constexpr Str RUN_INDENT = "      ";
static constexpr Str CACHE_INDENT = "        ";

JsonReporter::JsonReporter(Sink out) : m_out{out} {}

auto JsonReporter::report_context(const Context& context) -> bool
{
    auto out = String{};

    // a line of the context: "    key": value,
    const auto line = [&](Str key, const auto& value)
    {
        out.push_str(INDENT);
        detail::append_json_kv(out, key, value);
        out.push_str(",\n");
    };

    out.push_str("{\n");
    out.push_str(INNER_INDENT);
    out.push_str("\"context\": {\n");

    line("date", context.date);
    line("host_name", context.sys_info->name.as_str());

    if (!context.executable_name.is_empty())
    {
        line("executable", context.executable_name);
    }

    const auto& info = *context.cpu_info;
    line("num_cpus", i64{info.num_cpus});
    line("mhz_per_cpu", i64(__builtin_round(info.cycles_per_second / 1000000.0)));
    if (!info.name.is_empty())
    {
        line("cpu_name", info.name.as_str());
    }
    if (info.scaling != CpuInfo::Scaling::Unknown)
    {
        line("cpu_scaling_enabled", info.scaling == CpuInfo::Scaling::Enabled);
    }
    if (context.sys_info->aslr != SystemInfo::Aslr::Unknown)
    {
        line("aslr_enabled", context.sys_info->aslr == SystemInfo::Aslr::Enabled);
    }

    out.push_str(INDENT);
    out.push_str("\"caches\": [\n");
    for (auto i = usize{0}; i < info.caches.len(); ++i)
    {
        const auto& cache = info.caches[i];
        const auto cache_line = [&](Str key, const auto& value, Str end)
        {
            out.push_str(CACHE_INDENT);
            detail::append_json_kv(out, key, value);
            out.push_str(end);
        };

        out.push_str(RUN_INDENT);
        out.push_str("{\n");
        cache_line("type", cache.type.as_str(), ",\n");
        cache_line("level", i64{cache.level}, ",\n");
        cache_line("size", i64{cache.size}, ",\n");
        cache_line("num_sharing", i64{cache.num_sharing}, "\n");
        out.push_str(RUN_INDENT);
        out.push('}');
        if (i != info.caches.len() - 1)
        {
            out.push(',');
        }
        out.push('\n');
    }
    out.push_str(INDENT);
    out.push_str("],\n");

    out.push_str(INDENT);
    out.push_str("\"load_avg\": [");
    for (auto i = usize{0}; i < info.load_avg.len(); ++i)
    {
        if (i != 0)
        {
            out.push(',');
        }
        detail::append_general(out, info.load_avg[i]);
    }
    out.push_str("],\n");

    line("library_version", bench::version());
    line("library_build_type", context.debug_build ? Str{"debug"} : Str{"release"});

    // the schema is not tied to the version of the library
    out.push_str(INDENT);
    detail::append_json_kv(out, "json_schema_version", i64{1});

    for (const auto& entry : context.custom)
    {
        out.push_str(",\n");
        out.push_str(INDENT);
        detail::append_json_kv(out, entry.key.as_str(), entry.value.as_str());
    }
    out.push('\n');

    // close the context and open the list of benchmarks
    out.push_str(INNER_INDENT);
    out.push_str("},\n");
    out.push_str(INNER_INDENT);
    out.push_str("\"benchmarks\": [\n");

    m_out.write_str(out.as_str());
    return true;
}

static void append_run_data(String& out, const Run& run)
{
    // a key of the run. Every key but the last one written is followed by a comma, so the comma goes in front
    // of the keys that may or may not be there.
    const auto kv = [&](Str key, const auto& value, Str end)
    {
        out.push_str(RUN_INDENT);
        detail::append_json_kv(out, key, value);
        out.push_str(end);
    };

    kv("name", run.benchmark_name().as_str(), ",\n");
    kv("family_index", run.family_index, ",\n");
    kv("per_family_instance_index", run.per_family_instance_index, ",\n");
    kv("run_name", run.run_name.str().as_str(), ",\n");
    kv("run_type", run.run_type == Run::RunType::Aggregate ? Str{"aggregate"} : Str{"iteration"}, ",\n");
    kv("repetitions", run.repetitions, ",\n");
    if (run.run_type != Run::RunType::Aggregate)
    {
        kv("repetition_index", run.repetition_index, ",\n");
    }
    kv("threads", run.threads, ",\n");
    if (run.run_type == Run::RunType::Aggregate)
    {
        kv("aggregate_name", run.aggregate_name.as_str(), ",\n");
        kv("aggregate_unit", run.aggregate_unit == StatisticUnit::Percentage ? Str{"percentage"} : Str{"time"}, ",\n");
    }

    if (run.skipped == Skipped::WithError)
    {
        kv("error_occurred", true, ",\n");
        kv("error_message", run.skip_message.as_str(), ",\n");
    }
    else if (run.skipped == Skipped::WithMessage)
    {
        kv("skipped", true, ",\n");
        kv("skip_message", run.skip_message.as_str(), ",\n");
    }

    if (!run.report_big_o && !run.report_rms)
    {
        kv("iterations", run.iterations, ",\n");
        if (run.run_type != Run::RunType::Aggregate || run.aggregate_unit == StatisticUnit::Time)
        {
            kv("real_time", run.get_adjusted_real_time(), ",\n");
            kv("cpu_time", run.get_adjusted_cpu_time(), ",\n");
        }
        else
        {
            // a percentage: the accumulated "time" is the ratio itself
            kv("real_time", run.real_accumulated_time, ",\n");
            kv("cpu_time", run.cpu_accumulated_time, ",\n");
        }
        kv("time_unit", bench::time_unit_str(run.time_unit), "");
    }
    else if (run.report_big_o)
    {
        kv("cpu_coefficient", run.get_adjusted_cpu_time(), ",\n");
        kv("real_coefficient", run.get_adjusted_real_time(), ",\n");
        kv("big_o", bench::big_o_str(run.complexity), ",\n");
        kv("time_unit", bench::time_unit_str(run.time_unit), "");
    }
    else
    {
        kv("rms", run.get_adjusted_cpu_time(), "");
    }

    for (const auto& entry : run.counters.entries())
    {
        out.push_str(",\n");
        kv(entry.name.as_str(), entry.counter.value, "");
    }

    if (!run.report_label.is_empty())
    {
        out.push_str(",\n");
        kv("label", run.report_label.as_str(), "");
    }
    out.push('\n');
}

void JsonReporter::report_runs(Slice<const Run> reports)
{
    if (reports.is_empty())
    {
        return;
    }

    auto out = String{};
    if (!m_first_report)
    {
        out.push_str(",\n");
    }
    m_first_report = false;

    for (auto i = usize{0}; i < reports.len(); ++i)
    {
        out.push_str(INDENT);
        out.push_str("{\n");
        append_run_data(out, reports[i]);
        out.push_str(INDENT);
        out.push('}');
        if (i + 1 != reports.len())
        {
            out.push_str(",\n");
        }
    }
    m_out.write_str(out.as_str());
}

void JsonReporter::finalize()
{
    // close the list of benchmarks and the document
    m_out.write_str("\n  ]\n}\n");
}

void JsonReporter::list(Slice<const Instance> benchmarks)
{
    // the names sit in the same "benchmarks" array as the results of a run, so one reader serves both
    auto out = String{};
    out.push_str("{\n");
    out.push_str(INNER_INDENT);
    out.push_str("\"benchmarks\": [");

    auto first = true;
    for (const auto& benchmark : benchmarks)
    {
        out.push_str(first ? Str{"\n"} : Str{",\n"});
        out.push_str(INDENT);
        out.push_str("{\n");
        out.push_str(RUN_INDENT);
        detail::append_json_kv(out, "name", benchmark.name().str().as_str());
        out.push('\n');
        out.push_str(INDENT);
        out.push('}');
        first = false;
    }

    out.push('\n');
    out.push_str(INNER_INDENT);
    out.push_str("]\n}\n");
    m_out.write_str(out.as_str());
}

}  // namespace ib::bench
