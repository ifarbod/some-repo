// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/fs.hpp"

// Paths, taken together and taken apart. The argument is the number of components. Nothing here touches the
// file system.

namespace ib::bench::suites
{

static constexpr Str COMPONENT = "component";

// a path of `n` components
static auto deep_path(usize n) -> fs::PathBuf
{
    auto path = fs::PathBuf::from_str("root");
    for (auto i = usize{1}; i < n; ++i)
    {
        path.push(fs::Path{COMPONENT});
    }
    return path;
}

// Builds a path by pushing one component after the other onto a buffer that is used again.
static void path_push(State& state)
{
    const auto n = usize(state.range(0));
    auto path = fs::PathBuf{};
    for (auto _ : state)
    {
        path.clear();
        path.push(fs::Path{"root"});
        for (auto i = usize{1}; i < n; ++i)
        {
            path.push(fs::Path{COMPONENT});
        }
        bench::do_not_optimize(path);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(path_push).name("fs/path/push").arg(2).arg(4).arg(8).arg(16).unit(TimeUnit::Nanosecond);

// Builds the same path with `join`, which makes a new path of every step.
static void path_join(State& state)
{
    const auto n = usize(state.range(0));
    for (auto _ : state)
    {
        auto path = fs::PathBuf::from_str("root");
        for (auto i = usize{1}; i < n; ++i)
        {
            path = path.as_path().join(COMPONENT);
        }
        bench::do_not_optimize(path);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(path_join).name("fs/path/join").arg(2).arg(4).arg(8).arg(16).unit(TimeUnit::Nanosecond);

// Walks from a path up to its first component, one parent at a time.
static void path_parents(State& state)
{
    const auto path = deep_path(usize(state.range(0)));
    bench::do_not_optimize(path);
    for (auto _ : state)
    {
        auto len = usize{0};
        auto current = path.as_path();
        while (!current.as_str().is_empty())
        {
            len += current.as_str().len();
            const auto parent = current.parent();
            if (parent.as_str().len() == current.as_str().len())
            {
                break;
            }
            current = parent;
        }
        bench::do_not_optimize(len);
    }
    state.set_items_processed(state.iterations() * state.range(0));
}
BENCHMARK(path_parents).name("fs/path/parents").arg(2).arg(4).arg(8).arg(16).unit(TimeUnit::Nanosecond);

// Asks a path for the parts of its last component: the name, the name without its extension, and the extension.
static void path_parts(State& state)
{
    auto path = deep_path(usize(state.range(0)));
    path.push(fs::Path{"archive.tar.gz"});
    bench::do_not_optimize(path);
    for (auto _ : state)
    {
        const auto p = path.as_path();
        auto len = p.file_name().len() + p.file_stem().len() + p.extension().len();
        bench::do_not_optimize(len);
    }
    state.set_items_processed(state.iterations() * 3);
}
BENCHMARK(path_parts).name("fs/path/parts").arg(2).arg(4).arg(8).arg(16).unit(TimeUnit::Nanosecond);

}  // namespace ib::bench::suites
