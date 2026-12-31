// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"
#include "ib/bench.hpp"

/// the documents of the TOML benchmarks. `target_len` is the size that a document aims for, it has whole tables
namespace ib::toml_parser::bench_documents
{

/// a manifest like the ones of Cargo: tables, arrays, inline tables, strings, and a few comments
inline auto config(usize target_len) -> String
{
    auto res = String::from("# the manifest\n[package]\nname = \"demo\"\nversion = \"0.1.0\"\nedition = 2024\n");
    for (auto i = usize{0}; res.len() < target_len; ++i)
    {
        res.push_str(
            string::format("\n[dependencies.crate-{}]\nversion = \"1.{}.0\" # pinned\nfeatures = [\"std\", \"alloc\"]\n"
                           "optional = {}\nweight = {}\nlimits = {} low = {}, high = {} {}\n",
                i, i % 40, i % 3 == 0, f64(i % 100) + 0.5, "{", i, i * 2 + 1, "}")
                .as_str());
    }
    return res;
}

/// arrays of tables with numbers and times
inline auto data(usize target_len) -> String
{
    auto res = String{};
    for (auto i = usize{0}; res.is_empty() || res.len() < target_len; ++i)
    {
        res.push_str(string::format("[[rows]]\nid = {}\nat = 1979-05-27T07:32:00Z\nvalues = [{}, {}, {}, {}, {}, {}]\n"
                                    "ratios = [{}, 6.626e-34, -0.01]\n",
            i, i, i * 7, i * 7919, i * 31, i * 1009, i * 65537, f64(i % 1000) + 0.25)
                .as_str());
    }
    return res;
}

/// more comments than values
inline auto comments(usize target_len) -> String
{
    auto res = String{};
    for (auto i = usize{0}; res.is_empty() || res.len() < target_len; ++i)
    {
        res.push_str(string::format("# what the option below does, in a line that is as long as such lines are\n"
                                    "#   - and an item of a list\n\noption-{} = {}  # the default\n",
            i, i)
                .as_str());
    }
    return res;
}

/// strings that have to be decoded
inline auto escapes(usize target_len) -> String
{
    auto res = String{};
    for (auto i = usize{0}; res.is_empty() || res.len() < target_len; ++i)
    {
        res.push_str(
            string::format("\"key \\\"{}\\\"\" = \"C:\\\\dir\\t\\u00E9\\n\\\"quoted\\\" \\U0001F600\"\n", i).as_str());
    }
    return res;
}

/// the allocations of the containers in one call of `f`, as a counter of the benchmark
inline void count_allocations(bench::State& state, auto&& f)
{
    static thread_local auto count = u64{0};
    const auto hook = alloc::Hook{.on_allocate = [](void*, mem::Layout) { ++count; }};
    count = 0;
    const auto* const prev = alloc::set_hook(&hook);
    f();
    alloc::set_hook(prev);
    state.set_counter("allocs", f64(count));
}

}  // namespace ib::toml_parser::bench_documents
