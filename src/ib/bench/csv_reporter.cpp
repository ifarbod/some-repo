// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/csv_reporter.cc to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/bench/csv_reporter.hpp"

// the format: RFC 4180

namespace ib::bench
{

static constexpr Str ELEMENTS[] = {
    "name",
    "iterations",
    "real_time",
    "cpu_time",
    "time_unit",
    "bytes_per_second",
    "items_per_second",
    "label",
    "error_occurred",
    "error_message",
};

static constexpr usize ELEMENTS_LEN = sizeof(ELEMENTS) / sizeof(ELEMENTS[0]);

namespace detail
{

void append_csv_escaped(String& out, Str s)
{
    out.push('"');
    for (auto i = usize{0}; i < s.len(); ++i)
    {
        if (s[i] == '"')
        {
            out.push_str("\"\"");
        }
        else
        {
            out.push_str(Str{&s.m_ptr[i], 1});
        }
    }
    out.push('"');
}

}  // namespace detail

// the two rates have columns of their own, the other counters get one each after the fixed columns
static auto is_fixed_column(Str counter_name) -> bool
{
    return counter_name == "bytes_per_second" || counter_name == "items_per_second";
}

CsvReporter::CsvReporter(Sink out, Sink err) : m_out{out}, m_err{err} {}

auto CsvReporter::report_context(const Context& context) -> bool
{
    bench::print_basic_context(m_err, context);
    return true;
}

void CsvReporter::report_runs(Slice<const Run> reports)
{
    const auto has_column = [&](Str name)
    {
        for (const auto& known : m_user_counter_names)
        {
            if (known == name)
            {
                return true;
            }
        }
        return false;
    };

    auto out = String{};

    if (!m_printed_header)
    {
        // the user counters of these first runs become the columns, in the order of their names
        for (const auto& run : reports)
        {
            for (const auto& entry : run.counters.entries())
            {
                const auto name = entry.name.as_str();
                if (is_fixed_column(name) || has_column(name))
                {
                    continue;
                }

                auto pos = usize{0};
                while (pos < m_user_counter_names.len() && m_user_counter_names[pos].as_str().cmp(name) < 0)
                {
                    pos += 1;
                }
                m_user_counter_names.insert(pos, String::from(name));
            }
        }

        for (auto i = usize{0}; i < ELEMENTS_LEN; ++i)
        {
            if (i != 0)
            {
                out.push(',');
            }
            out.push_str(ELEMENTS[i]);
        }
        for (const auto& name : m_user_counter_names)
        {
            out.push(',');
            detail::append_csv_escaped(out, name.as_str());
        }
        out.push('\n');

        m_printed_header = true;
    }
    else
    {
        // A counter that is not a column has nowhere to go. Upstream checks for it in a debug build, and in a
        // release build leaves it out without a word. Here it is left out too, and the user is told once.
        const auto was_left_out = [&](Str name)
        {
            for (const auto& known : m_left_out_counter_names)
            {
                if (known == name)
                {
                    return true;
                }
            }
            return false;
        };

        for (const auto& run : reports)
        {
            for (const auto& entry : run.counters.entries())
            {
                const auto name = entry.name.as_str();
                if (is_fixed_column(name) || has_column(name) || was_left_out(name))
                {
                    continue;
                }

                m_left_out_counter_names.push(String::from(name));
                const auto warning = string::format(
                    "***WARNING*** The CSV report has no column for the counter \"{}\": the columns are the "
                    "counters of the first benchmark. The counter is left out.\n",
                    name);
                m_err.write_str(warning.as_str());
            }
        }
    }

    for (const auto& run : reports)
    {
        this->print_run_data(out, run);
    }
    m_out.write_str(out.as_str());
}

void CsvReporter::print_run_data(String& out, const Run& run) const
{
    detail::append_csv_escaped(out, run.benchmark_name().as_str());
    out.push(',');

    if (run.skipped != Skipped::No)
    {
        // every column up to the last two stays empty
        for (auto i = usize{0}; i < ELEMENTS_LEN - 3; ++i)
        {
            out.push(',');
        }
        out.push_str(run.skipped == Skipped::WithError ? Str{"true"} : Str{"false"});
        out.push(',');
        detail::append_csv_escaped(out, run.skip_message.as_str());
        out.push('\n');
        return;
    }

    // the rows of a complexity fit have no iteration count
    if (!run.report_big_o && !run.report_rms)
    {
        fmt::write(out, "{}", run.iterations);
    }
    out.push(',');

    if (run.run_type != Run::RunType::Aggregate || run.aggregate_unit == StatisticUnit::Time)
    {
        detail::append_general(out, run.get_adjusted_real_time());
        out.push(',');
        detail::append_general(out, run.get_adjusted_cpu_time());
        out.push(',');
    }
    else
    {
        // a percentage: the accumulated "time" is the ratio itself
        detail::append_general(out, run.real_accumulated_time);
        out.push(',');
        detail::append_general(out, run.cpu_accumulated_time);
        out.push(',');
    }

    // the unit column holds the complexity for a fit, and stays empty for an error and for a percentage
    if (run.report_big_o)
    {
        out.push_str(bench::big_o_str(run.complexity));
    }
    else if (!run.report_rms && run.aggregate_unit != StatisticUnit::Percentage)
    {
        out.push_str(bench::time_unit_str(run.time_unit));
    }
    out.push(',');

    if (const auto bytes = run.counters.find("bytes_per_second"))
    {
        detail::append_general(out, bytes->value);
    }
    out.push(',');
    if (const auto items = run.counters.find("items_per_second"))
    {
        detail::append_general(out, items->value);
    }
    out.push(',');
    if (!run.report_label.is_empty())
    {
        detail::append_csv_escaped(out, run.report_label.as_str());
    }
    // error_occurred and error_message
    out.push_str(",,");

    for (const auto& name : m_user_counter_names)
    {
        out.push(',');
        if (const auto counter = run.counters.find(name.as_str()))
        {
            detail::append_general(out, counter->value);
        }
    }
    out.push('\n');
}

void CsvReporter::finalize() {}

void CsvReporter::list(Slice<const Instance> benchmarks)
{
    auto out = String{};
    out.push_str("name\n");
    for (const auto& benchmark : benchmarks)
    {
        detail::append_csv_escaped(out, benchmark.name().str().as_str());
        out.push('\n');
    }
    m_out.write_str(out.as_str());
}

}  // namespace ib::bench
