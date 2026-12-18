// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/reporter.cc, src/console_reporter.cc, src/colorprint.cc and
// src/string_util.cc to the ib standard library (no STL). See docs/THIRD_PARTY.md.

#include "ib/bench/reporter.hpp"

#include "ib/bench/decimal.hpp"
#include "ib/bench/math.hpp"

namespace ib::bench
{

// MARK: number formats

namespace detail
{

// Writes what printf writes for a value that is not finite, and tells whether it did. The sign of a NaN is left
// out, which is what the common C libraries print for the NaN an arithmetic operation produces.
static auto append_non_finite(String& out, f64 val) -> bool
{
    if (__builtin_isnan(val))
    {
        out.push_str("nan");
        return true;
    }
    if (__builtin_isinf(val))
    {
        out.push_str(val < 0.0 ? Str{"-inf"} : Str{"inf"});
        return true;
    }
    return false;
}

// "e+XX": the sign, and at least two digits
static void append_exponent(String& out, i32 exp10)
{
    out.push('e');
    out.push(exp10 < 0 ? '-' : '+');
    const auto abs_exp = u32(exp10 < 0 ? -exp10 : exp10);
    if (abs_exp < 10)
    {
        out.push('0');
    }
    fmt::write(out, "{}", abs_exp);
}

void append_fixed(String& out, f64 val, u32 precision)
{
    if (detail::append_non_finite(out, val))
    {
        return;
    }
    if (detail::math_signbit(val))
    {
        out.push('-');
        val = -val;
    }

    const auto dec = detail::decimal_fixed(val, precision);
    const auto digits = dec.as_str();

    // a value below one has no digit before the point, a zero is written for it
    const auto int_len = usize(dec.point);
    if (int_len == 0)
    {
        out.push('0');
    }
    else
    {
        out.push_str(digits[{0, int_len}]);
    }
    if (digits.len() > int_len)
    {
        out.push('.');
        out.push_str(digits[{int_len, $}]);
    }
}

void append_fixed(String& out, f64 val, u32 precision, usize width)
{
    auto digits = String{};
    detail::append_fixed(digits, val, precision);
    detail::append_right(out, digits.as_str(), width);
}

void append_exp(String& out, f64 val, u32 precision)
{
    if (detail::append_non_finite(out, val))
    {
        return;
    }
    if (detail::math_signbit(val))
    {
        out.push('-');
        val = -val;
    }

    const auto dec = detail::decimal_significant(val, usize{precision} + 1);
    const auto digits = dec.as_str();

    out.push_str(digits[{0, 1}]);
    if (digits.len() > 1)
    {
        out.push('.');
        out.push_str(digits[{1, $}]);
    }
    detail::append_exponent(out, dec.point - 1);
}

void append_general(String& out, f64 val)
{
    // the significant digits "%g" keeps
    constexpr auto DIGITS = usize{6};

    if (detail::append_non_finite(out, val))
    {
        return;
    }
    if (detail::math_signbit(val))
    {
        out.push('-');
        val = -val;
    }
    if (val == 0.0)
    {
        out.push('0');
        return;
    }

    // The digits and the exponent are the ones of the exponent format. Which of the two notations is used is
    // decided by that exponent, so after the rounding: 999999.5 is "1e+06".
    const auto dec = detail::decimal_significant(val, DIGITS);
    const auto exp10 = dec.point - 1;

    // the digits after which only zeros follow are left out
    auto significant = dec.len;
    while (significant > 1 && dec.digits[significant - 1] == '0')
    {
        significant -= 1;
    }
    const auto digits = dec.as_str()[{0, significant}];

    if (exp10 < -4 || exp10 >= i32(DIGITS))
    {
        out.push_str(digits[{0, 1}]);
        if (significant > 1)
        {
            out.push('.');
            out.push_str(digits[{1, $}]);
        }
        detail::append_exponent(out, exp10);
        return;
    }

    if (exp10 < 0)
    {
        // 0.000ddd
        out.push_str("0.");
        for (auto i = exp10 + 1; i < 0; ++i)
        {
            out.push('0');
        }
        out.push_str(digits);
        return;
    }

    // ddd.ddd, the point after exp10 + 1 digits
    const auto int_digits = usize(exp10) + 1;
    if (significant <= int_digits)
    {
        // what was left out are zeros before the point
        out.push_str(digits);
        for (auto i = significant; i < int_digits; ++i)
        {
            out.push('0');
        }
        return;
    }
    out.push_str(digits[{0, int_digits}]);
    out.push('.');
    out.push_str(digits[{int_digits, $}]);
}

void append_left(String& out, Str s, usize width)
{
    out.push_str(s);
    for (auto i = s.len(); i < width; ++i)
    {
        out.push(' ');
    }
}

void append_right(String& out, Str s, usize width)
{
    for (auto i = s.len(); i < width; ++i)
    {
        out.push(' ');
    }
    out.push_str(s);
}

// kilo, Mega, Giga, Tera, Peta, Exa, Zetta, Yotta
static constexpr Str BIG_SI_UNITS[] = {"k", "M", "G", "T", "P", "E", "Z", "Y"};

// Kibi, Mebi, Gibi, Tebi, Pebi, Exbi, Zebi, Yobi
static constexpr Str BIG_IEC_UNITS[] = {"Ki", "Mi", "Gi", "Ti", "Pi", "Ei", "Zi", "Yi"};

// milli, micro, nano, pico, femto, atto, zepto, yocto
static constexpr Str SMALL_SI_UNITS[] = {"m", "u", "n", "p", "f", "a", "z", "y"};

static constexpr i64 UNITS_SIZE = 8;

// Writes the digits of `val` scaled into [1, one_k) and returns by how many powers of `one_k` it was scaled:
// positive for a large value, negative for a small one.
static auto to_exponent_and_mantissa(f64 val, f64 one_k, String& mantissa) -> i64
{
    if (val < 0.0)
    {
        mantissa.push('-');
        val = -val;
    }

    // with one digit of precision a value is "big" once it reaches one_k, and "small" below 1
    const auto big_threshold = one_k - 1.0;
    const auto small_threshold = 1.0;

    // a small value down to this is printed as it is
    const auto simple_threshold = 0.01;

    if (val > big_threshold)
    {
        auto scaled = val;
        for (auto i = i64{0}; i < UNITS_SIZE; ++i)
        {
            scaled /= one_k;
            if (scaled <= big_threshold)
            {
                detail::append_general(mantissa, scaled);
                return i + 1;
            }
        }
        detail::append_general(mantissa, val);
        return 0;
    }

    if (val < small_threshold)
    {
        if (val < simple_threshold)
        {
            auto scaled = val;
            for (auto i = i64{0}; i < UNITS_SIZE; ++i)
            {
                scaled *= one_k;
                if (scaled >= small_threshold)
                {
                    detail::append_general(mantissa, scaled);
                    return -(i + 1);
                }
            }
        }
        detail::append_general(mantissa, val);
        return 0;
    }

    detail::append_general(mantissa, val);
    return 0;
}

static auto exponent_to_prefix(i64 exponent, bool iec) -> Str
{
    if (exponent == 0)
    {
        return {};
    }

    const auto index = exponent > 0 ? exponent - 1 : -exponent - 1;
    if (index >= UNITS_SIZE)
    {
        return {};
    }

    if (exponent < 0)
    {
        return SMALL_SI_UNITS[index];
    }
    return iec ? BIG_IEC_UNITS[index] : BIG_SI_UNITS[index];
}

auto human_readable_number(f64 n, Counter::OneK one_k, bool stringify_exponent) -> String
{
    const auto iec = one_k == Counter::OneK::Is1024;

    auto res = String{};
    const auto exponent = to_exponent_and_mantissa(n, iec ? 1024.0 : 1000.0, res);

    if (stringify_exponent)
    {
        // a power of 1024 is ten powers of two, a power of 1000 three powers of ten
        fmt::write(res, "{}{}", iec ? Str{"*2^"} : Str{"e"}, exponent * (iec ? 10 : 3));
        return res;
    }

    res.push_str(exponent_to_prefix(exponent, iec));
    return res;
}

}  // namespace detail

// MARK: the context

void print_basic_context(Sink out, const Context& context)
{
    auto text = String{};

    if (!context.date.is_empty())
    {
        fmt::write(text, "{}\n", context.date);
    }

    if (!context.executable_name.is_empty())
    {
        fmt::write(text, "Running {}\n", context.executable_name);
    }

    const auto& info = *context.cpu_info;
    fmt::write(text, "Run on ({} X ", info.num_cpus);
    if (info.cycles_per_second > 0.0)
    {
        detail::append_general(text, info.cycles_per_second / 1000000.0);
    }
    else
    {
        text.push_str("unknown");
    }
    fmt::write(text, " MHz CPU {})\n", info.num_cpus > 1 ? Str{"s"} : Str{""});

    if (!info.name.is_empty())
    {
        fmt::write(text, "CPU: {}\n", info.name);
    }

    if (!info.caches.is_empty())
    {
        text.push_str("CPU Caches:\n");
        for (const auto& cache : info.caches)
        {
            fmt::write(text, "  L{} {} {} KiB", cache.level, cache.type, cache.size / 1024);
            if (cache.num_sharing != 0)
            {
                fmt::write(text, " (x{})", info.num_cpus / cache.num_sharing);
            }
            text.push('\n');
        }
    }

    if (!info.load_avg.is_empty())
    {
        text.push_str("Load Average: ");
        for (auto i = usize{0}; i < info.load_avg.len(); ++i)
        {
            if (i != 0)
            {
                text.push_str(", ");
            }
            detail::append_fixed(text, info.load_avg[i], 2);
        }
        text.push('\n');
    }

    for (const auto& entry : context.custom)
    {
        fmt::write(text, "{}: {}\n", entry.key, entry.value);
    }

    if (info.scaling == CpuInfo::Scaling::Enabled)
    {
        text.push_str("***WARNING*** CPU scaling is enabled, the benchmark real time measurements may be noisy and "
                      "will incur extra overhead.\n");
    }

    if (context.sys_info->aslr == SystemInfo::Aslr::Enabled)
    {
        text.push_str("***WARNING*** ASLR is enabled, the results may have unreproducible noise in them.\n");
    }

    if (context.debug_build)
    {
        text.push_str("***WARNING*** Library was built as DEBUG. Timings may be affected.\n");
    }

    out.write_str(text.as_str());
}

// MARK: ConsoleReporter

enum class LogColor
{
    Default,
    Red,
    Green,
    Yellow,
    Blue,
    Magenta,
    Cyan,
    White,
};

// the digit that selects the color in an ANSI escape sequence, empty for the default color
static auto color_code(LogColor color) -> Str
{
    switch (color)
    {
        case LogColor::Red:
            return "1";
        case LogColor::Green:
            return "2";
        case LogColor::Yellow:
            return "3";
        case LogColor::Blue:
            return "4";
        case LogColor::Magenta:
            return "5";
        case LogColor::Cyan:
            return "6";
        case LogColor::White:
            return "7";
        case LogColor::Default:
            break;
    }
    return "";
}

// appends `text` to the row, wrapped in the escape sequences of `color` when colors are on
static void append_colored(String& row, bool use_color, LogColor color, Str text)
{
    if (!use_color)
    {
        row.push_str(text);
        return;
    }

    const auto code = color_code(color);
    if (!code.is_empty())
    {
        fmt::write(row, "\033[0;3{}m", code);
    }
    row.push_str(text);
    row.push_str("\033[m");
}

static auto format_time(f64 time) -> String
{
    // The time columns are 13 wide. One is a space and up to two are the unit, which leaves 10 for the number.
    // The decimal places shrink as the number grows, so that it keeps its significant digits.
    auto res = String{};
    if (time < 1.0)
    {
        detail::append_fixed(res, time, 3, 10);
    }
    else if (time < 10.0)
    {
        detail::append_fixed(res, time, 2, 10);
    }
    else if (time < 100.0)
    {
        detail::append_fixed(res, time, 1, 10);
    }
    else if (time > 9999999999.0)
    {
        // more than 10 digits: with the point, the "e", the sign and two digits of exponent, 5 digits fit
        detail::append_exp(res, time, 4);
    }
    else
    {
        detail::append_fixed(res, time, 0, 10);
    }
    return res;
}

ConsoleReporter::ConsoleReporter(Sink out, Sink err, Options opts) : m_out{out}, m_err{err}, m_opts{opts} {}

auto ConsoleReporter::report_context(const Context& context) -> bool
{
    m_name_field_width = context.name_field_width;
    m_printed_header = false;
    m_prev_counters.clear();

    bench::print_basic_context(m_err, context);
    return true;
}

void ConsoleReporter::print_header(const Run& run)
{
    auto str = String{};
    detail::append_left(str, "Benchmark", m_name_field_width);
    str.push(' ');
    detail::append_right(str, "Time", 13);
    str.push(' ');
    detail::append_right(str, "CPU", 15);
    str.push(' ');
    detail::append_right(str, "Iterations", 12);

    if (!run.counters.is_empty())
    {
        if (m_opts.tabular)
        {
            for (const auto& entry : run.counters.entries())
            {
                str.push(' ');
                detail::append_right(str, entry.name.as_str(), 10);
            }
        }
        else
        {
            str.push_str(" UserCounters...");
        }
    }

    auto text = String{};
    for (auto i = usize{0}; i < str.len(); ++i)
    {
        text.push('-');
    }
    text.push('\n');
    const auto line = text.clone();

    text.push_str(str.as_str());
    text.push('\n');
    text.push_str(line.as_str());
    m_out.write_str(text.as_str());
}

void ConsoleReporter::report_runs(Slice<const Run> reports)
{
    for (const auto& run : reports)
    {
        // The header is printed before the first row, and in the tabular format again whenever a run has other
        // counters than the header above it names. Sorting the runs by their counters would save headers, but
        // nothing could be printed until every result is in.
        const auto print_header = !m_printed_header || (m_opts.tabular && !run.counters.same_names(m_prev_counters));
        if (print_header)
        {
            m_printed_header = true;
            m_prev_counters = run.counters.clone();
            this->print_header(run);
        }
        this->print_run_data(run);
    }
}

void ConsoleReporter::print_run_data(const Run& result)
{
    const auto color = m_opts.color;
    auto row = String{};

    const auto name_color = (result.report_big_o || result.report_rms) ? LogColor::Blue : LogColor::Green;
    {
        auto name = String{};
        detail::append_left(name, result.benchmark_name().as_str(), m_name_field_width);
        name.push(' ');
        append_colored(row, color, name_color, name.as_str());
    }

    if (result.skipped != Skipped::No)
    {
        const auto is_error = result.skipped == Skipped::WithError;
        const auto message =
            string::format("{}: '{}'", is_error ? Str{"ERROR OCCURRED"} : Str{"SKIPPED"}, result.skip_message);
        append_colored(row, color, is_error ? LogColor::Red : LogColor::White, message.as_str());
        append_colored(row, color, LogColor::Default, "\n");
        m_out.write_str(row.as_str());
        return;
    }

    const auto real_time = result.get_adjusted_real_time();
    const auto cpu_time = result.get_adjusted_cpu_time();

    // the two time columns: a number in 10 columns and a unit in 4, each followed by a space
    auto times = String{};
    const auto column = [&](Str number, Str unit)
    {
        detail::append_right(times, number, 10);
        times.push(' ');
        detail::append_left(times, unit, 4);
        times.push(' ');
    };
    const auto fixed = [](f64 val, u32 precision)
    {
        auto res = String{};
        detail::append_fixed(res, val, precision);
        return res;
    };

    if (result.report_big_o)
    {
        const auto big_o = bench::big_o_str(result.complexity);
        column(fixed(real_time, 2).as_str(), big_o);
        column(fixed(cpu_time, 2).as_str(), big_o);
    }
    else if (result.report_rms)
    {
        column(fixed(real_time * 100.0, 0).as_str(), "%");
        column(fixed(cpu_time * 100.0, 0).as_str(), "%");
    }
    else if (result.run_type != Run::RunType::Aggregate || result.aggregate_unit == StatisticUnit::Time)
    {
        const auto time_label = bench::time_unit_str(result.time_unit);
        column(format_time(real_time).as_str(), time_label);
        column(format_time(cpu_time).as_str(), time_label);
    }
    else
    {
        // a percentage: the accumulated "time" is the ratio itself
        column(fixed(100.0 * result.real_accumulated_time, 2).as_str(), "%");
        column(fixed(100.0 * result.cpu_accumulated_time, 2).as_str(), "%");
    }
    append_colored(row, color, LogColor::Yellow, times.as_str());

    if (!result.report_big_o && !result.report_rms)
    {
        auto iterations = String{};
        detail::append_right(iterations, string::format("{}", result.iterations).as_str(), 10);
        append_colored(row, color, LogColor::Cyan, iterations.as_str());
    }

    for (const auto& entry : result.counters.entries())
    {
        const auto& c = entry.counter;
        const auto name_len = cmp::max(usize{10}, entry.name.len());

        auto s = String{};
        auto unit = Str{};
        if (result.run_type == Run::RunType::Aggregate && result.aggregate_unit == StatisticUnit::Percentage)
        {
            detail::append_fixed(s, 100.0 * c.value, 2);
            unit = "%";
        }
        else
        {
            s = detail::human_readable_number(c.value, c.one_k, (c.flags & Counter::STRINGIFY_EXPONENT) != 0);
            if ((c.flags & Counter::IS_RATE) != 0)
            {
                unit = (c.flags & Counter::INVERT) != 0 ? Str{"s"} : Str{"/s"};
            }
        }

        auto cell = String{};
        cell.push(' ');
        if (m_opts.tabular)
        {
            detail::append_right(cell, s.as_str(), name_len - unit.len());
            cell.push_str(unit);
        }
        else
        {
            fmt::write(cell, "{}={}{}", entry.name, s, unit);
        }
        append_colored(row, color, LogColor::Default, cell.as_str());
    }

    if (!result.report_label.is_empty())
    {
        const auto label = string::format(" {}", result.report_label);
        append_colored(row, color, LogColor::Default, label.as_str());
    }

    append_colored(row, color, LogColor::Default, "\n");
    m_out.write_str(row.as_str());
}

void ConsoleReporter::finalize() {}

void ConsoleReporter::list(Slice<const Instance> benchmarks)
{
    auto text = String{};
    for (const auto& benchmark : benchmarks)
    {
        fmt::write(text, "{}\n", benchmark.name().str());
    }
    m_out.write_str(text.as_str());
}

}  // namespace ib::bench
