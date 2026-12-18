// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/app.hpp"
#include "ib/bench.hpp"

// The command line parser, for a small command line and a medium one. A program parses its command line once,
// with a parser it has just described, so a benchmark does both: describe and parse.

namespace ib::bench::suites
{

// what the program of the benchmarks takes: two flags, three options and two kinds of arguments
static void describe(app::Clap& clap)
{
    clap.flag("help", "Show help message");
    clap.flag("verbose", "Enable verbose output");
    clap.opt("c:config", "Configuration file", "CONFIG");
    clap.opt("j:jobs", "Number of jobs", "N");
    clap.opt("l:level", "Log level", "LEVEL");
    clap.arg("i:input", "Input file", "INPUT...");
    clap.arg("o:output", "Output file", "OUTPUT");
}

// Describes the parser and does nothing with it: what the benchmarks below pay before they parse.
static void clap_describe(State& state)
{
    for (auto _ : state)
    {
        auto clap = app::Clap{"bench"};
        describe(clap);
        bench::do_not_optimize(clap);
    }
    state.set_items_processed(state.iterations());
}
BENCHMARK(clap_describe).name("app/clap/describe").unit(TimeUnit::Nanosecond);

// A small command line: six words.
static void clap_parse_small(State& state)
{
    static constexpr Str ARGS[] = {"--verbose", "--output", "output.txt", "-c=config.yaml", "a.txt", "b.txt"};

    for (auto _ : state)
    {
        auto clap = app::Clap{"bench"};
        describe(clap);
        auto ok = clap.parse(ARGS);
        bench::do_not_optimize(ok);
        bench::do_not_optimize(clap);
    }
    state.set_items_processed(state.iterations() * 6);
}
BENCHMARK(clap_parse_small).name("app/clap/parse/small").unit(TimeUnit::Nanosecond);

// A medium one: every flag and option, and two dozen input files.
static void clap_parse_medium(State& state)
{
    static constexpr Str ARGS[] = {
        "--verbose",
        "--config",
        "config.yaml",
        "--jobs",
        "8",
        "-l=debug",
        "--output",
        "output.txt",
        "src/a.txt",
        "src/b.txt",
        "src/c.txt",
        "src/d.txt",
        "src/e.txt",
        "src/f.txt",
        "src/g.txt",
        "src/h.txt",
        "src/i.txt",
        "src/j.txt",
        "src/k.txt",
        "src/l.txt",
        "src/m.txt",
        "src/n.txt",
        "src/o.txt",
        "src/p.txt",
        "src/q.txt",
        "src/r.txt",
        "src/s.txt",
        "src/t.txt",
        "src/u.txt",
        "src/v.txt",
        "src/w.txt",
        "src/x.txt",
    };

    for (auto _ : state)
    {
        auto clap = app::Clap{"bench"};
        describe(clap);
        auto ok = clap.parse(ARGS);
        bench::do_not_optimize(ok);
        bench::do_not_optimize(clap);
    }
    state.set_items_processed(state.iterations() * 32);
}
BENCHMARK(clap_parse_medium).name("app/clap/parse/medium").unit(TimeUnit::Nanosecond);

// Asks a parser that has parsed for what it found.
static void clap_get(State& state)
{
    static constexpr Str ARGS[] = {"--verbose", "--output", "output.txt", "-c=config.yaml", "a.txt", "b.txt"};

    auto clap = app::Clap{"bench"};
    describe(clap);
    if (!clap.parse(ARGS))
    {
        state.skip_with_error("the command line of the benchmark does not parse");
        return;
    }

    for (auto _ : state)
    {
        auto verbose = clap.get_flag("verbose");
        auto output = clap.get("output");
        auto config = clap.get("config");
        auto jobs = clap.get("jobs");
        bench::do_not_optimize(verbose);
        bench::do_not_optimize(output);
        bench::do_not_optimize(config);
        bench::do_not_optimize(jobs);
    }
    state.set_items_processed(state.iterations() * 4);
}
BENCHMARK(clap_get).name("app/clap/get").unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
