// Copyright 2015 Google Inc. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/commandlineflags.cc and the flags of src/benchmark.cc to the ib
// standard library (no STL). See docs/THIRD_PARTY.md.

#include "ib/bench/cli.hpp"

namespace ib::bench
{

// The flags are parsed here rather than with `app::Clap`: Clap skips options it does not know, and a mistyped
// flag has to be an error, or the run it was meant to narrow down quietly becomes a run of everything.

namespace detail
{

static auto lower(char c) -> char
{
    return (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c;
}

static auto is_alnum(char c) -> bool
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static auto equals_ignoring_case(Str a, Str b) -> bool
{
    if (a.len() != b.len())
    {
        return false;
    }
    for (auto i = usize{0}; i < a.len(); ++i)
    {
        if (lower(a[i]) != lower(b[i]))
        {
            return false;
        }
    }
    return true;
}

auto is_truthy_flag_value(Str value) -> bool
{
    if (value.len() == 1)
    {
        const auto v = value[0];
        return is_alnum(v) && !(v == '0' || v == 'f' || v == 'F' || v == 'n' || v == 'N');
    }
    if (!value.is_empty())
    {
        return !(equals_ignoring_case(value, "false") || equals_ignoring_case(value, "no") ||
                 equals_ignoring_case(value, "off"));
    }
    return true;
}

}  // namespace detail

// The value `arg` gives the flag `--<flag>`: what follows the '='. A switch that stands alone has an empty value.
// Nothing when `arg` is not this flag.
static auto flag_value(Str arg, Str flag, bool value_optional) -> Option<Str>
{
    if (!arg.starts_with("--"))
    {
        return {};
    }

    const auto body = arg[{2, $}];
    if (!body.starts_with(flag))
    {
        return {};
    }

    const auto rest = body[{flag.len(), $}];
    if (rest.is_empty())
    {
        return value_optional ? Option<Str>{Str{}} : Option<Str>{};
    }
    if (rest[0] != '=')
    {
        return {};
    }
    return rest[{1, $}];
}

// a decimal 32-bit integer, nothing when the text is anything else or does not fit
static auto parse_int32(Str s) -> Option<i32>
{
    const auto negative = !s.is_empty() && s[0] == '-';
    const auto digits = negative ? s[{1, $}] : s;
    if (digits.is_empty() || digits.len() > 10)
    {
        return {};
    }

    auto val = i64{0};
    for (auto i = usize{0}; i < digits.len(); ++i)
    {
        const auto c = digits[i];
        if (c < '0' || c > '9')
        {
            return {};
        }
        val = val * 10 + (c - '0');
    }
    if (negative)
    {
        val = -val;
    }
    if (val < num::I32::MIN || val > num::I32::MAX)
    {
        return {};
    }
    return i32(val);
}

static auto parse_format(Str s) -> Option<Format>
{
    if (s == "console")
    {
        return Format::Console;
    }
    if (s == "json")
    {
        return Format::Json;
    }
    if (s == "csv")
    {
        return Format::Csv;
    }
    return {};
}

static auto expected(Str flag, Str what, Str value) -> String
{
    return string::format(
        "The value of flag --{} is expected to be {}, but actually has value \"{}\".", flag, what, value);
}

// Adds the "key=value" pairs of a comma-separated list to `context`, which stays sorted by key. A key that is
// there already keeps the value it has, as it does in the map upstream collects the pairs in. Returns false when
// a piece of the list is not a key and a value around exactly one '='.
static auto add_context(Vec<ContextEntry>& context, Str list) -> bool
{
    // an empty list has no pieces, any other has one more than it has commas
    auto more = !list.is_empty();
    while (more)
    {
        auto pair = list;
        if (const auto comma = list.find(','))
        {
            pair = list[{0, *comma}];
            list = list[{*comma + 1, $}];
        }
        else
        {
            more = false;
        }

        const auto kv = pair.split_once('=');
        if (kv.is_none() || kv->get<1>().contains('='))
        {
            return false;
        }
        const auto key = kv->get<0>();
        const auto value = kv->get<1>();

        auto pos = usize{0};
        auto is_new = true;
        for (; pos < context.len(); ++pos)
        {
            const auto order = context[pos].key.as_str().cmp(key);
            if (order == 0)
            {
                is_new = false;
            }
            if (order >= 0)
            {
                break;
            }
        }
        if (is_new)
        {
            context.insert(pos, ContextEntry{String::from(key), String::from(value)});
        }
    }
    return true;
}

auto parse_options(Slice<const Str> args) -> Result<Options, String>
{
    auto opts = Options{};

    for (const auto arg : args)
    {
        if (const auto v = flag_value(arg, "benchmark_list_tests", true))
        {
            opts.list_tests = detail::is_truthy_flag_value(*v);
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_filter", false))
        {
            opts.filter = String::from(*v);
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_min_time", false))
        {
            const auto min_time = bench::parse_bench_min_time(*v);
            if (min_time.is_none())
            {
                return string::format(
                    "Malformed value passed to --benchmark_min_time: `{}`. Expected --benchmark_min_time=<integer>x "
                    "or --benchmark_min_time=<float>s.",
                    *v);
            }
            opts.run.min_time = *min_time;
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_min_warmup_time", false))
        {
            const auto seconds = v->parse<f64>();
            if (seconds.is_none() || !(*seconds >= 0.0))
            {
                return expected("benchmark_min_warmup_time", "a number of seconds that is not negative", *v);
            }
            opts.run.min_warmup_time = *seconds;
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_repetitions", false))
        {
            const auto n = parse_int32(*v);
            if (n.is_none())
            {
                return expected("benchmark_repetitions", "a 32-bit integer", *v);
            }
            if (*n < 1)
            {
                return expected("benchmark_repetitions", "at least 1", *v);
            }
            opts.run.repetitions = *n;
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_report_aggregates_only", true))
        {
            opts.run.report_aggregates_only = detail::is_truthy_flag_value(*v);
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_display_aggregates_only", true))
        {
            opts.run.display_aggregates_only = detail::is_truthy_flag_value(*v);
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_format", false))
        {
            const auto format = parse_format(*v);
            if (format.is_none())
            {
                return expected("benchmark_format", "console, json or csv", *v);
            }
            opts.format = *format;
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_out", false))
        {
            opts.out = String::from(*v);
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_out_format", false))
        {
            const auto format = parse_format(*v);
            if (format.is_none())
            {
                return expected("benchmark_out_format", "console, json or csv", *v);
            }
            opts.out_format = *format;
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_color", false))
        {
            if (v->is_empty())
            {
                return expected("benchmark_color", "auto, yes or no", *v);
            }
            if (*v == "auto")
            {
                opts.color = ColorMode::Auto;
            }
            else
            {
                opts.color = detail::is_truthy_flag_value(*v) ? ColorMode::Yes : ColorMode::No;
            }
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_counters_tabular", true))
        {
            opts.counters_tabular = detail::is_truthy_flag_value(*v);
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_time_unit", false))
        {
            const auto unit = bench::time_unit_from_str(*v);
            if (unit.is_none())
            {
                return expected("benchmark_time_unit", "ns, us, ms or s", *v);
            }
            opts.time_unit = *unit;
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_context", false))
        {
            if (!add_context(opts.context, *v))
            {
                return expected("benchmark_context", "a comma-separated list of <key>=<value> strings", *v);
            }
            continue;
        }

        if (const auto v = flag_value(arg, "benchmark_stack_offset", false))
        {
            const auto bytes = parse_int32(*v);
            if (bytes.is_none() || *bytes < 0 || usize(*bytes) > MAX_STACK_OFFSET)
            {
                return expected("benchmark_stack_offset",
                    string::format("a number of bytes from 0 to {}", MAX_STACK_OFFSET).as_str(), *v);
            }
            opts.run.stack_offset = usize(*bytes);
            continue;
        }

        if (flag_value(arg, "help", true).is_some())
        {
            opts.help = true;
            continue;
        }

        return string::format("unrecognized command-line flag: {}", arg);
    }

    return opts;
}

auto usage(Str program) -> String
{
    static constexpr Str FLAGS[] = {
        "[--benchmark_list_tests={true|false}]",
        "[--benchmark_filter=<substring>|<glob>]",
        "[--benchmark_min_time=`<integer>x` OR `<float>s` ]",
        "[--benchmark_min_warmup_time=<min_warmup_time>]",
        "[--benchmark_repetitions=<num_repetitions>]",
        "[--benchmark_report_aggregates_only={true|false}]",
        "[--benchmark_display_aggregates_only={true|false}]",
        "[--benchmark_format=<console|json|csv>]",
        "[--benchmark_out=<filename>]",
        "[--benchmark_out_format=<json|console|csv>]",
        "[--benchmark_color={auto|yes|no}]",
        "[--benchmark_counters_tabular={true|false}]",
        "[--benchmark_context=<key>=<value>,...]",
        "[--benchmark_time_unit={ns|us|ms|s}]",
        "[--benchmark_stack_offset=<bytes>]",
    };

    auto res = String{};
    auto first = true;
    for (const auto flag : FLAGS)
    {
        if (first)
        {
            res.push_str(program);
        }
        else
        {
            for (auto i = usize{0}; i < program.len(); ++i)
            {
                res.push(' ');
            }
        }
        first = false;
        fmt::write(res, " {}\n", flag);
    }
    return res;
}

}  // namespace ib::bench
