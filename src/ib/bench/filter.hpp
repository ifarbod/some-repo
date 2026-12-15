// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::bench
{

namespace detail
{

// whether `text` matches the glob `pattern` from its first character to its last: `*` stands for any run of
// characters, the empty one included, and `?` for any single character
auto glob_match(Str pattern, Str text) -> bool;

}  // namespace detail

// Selects benchmarks by name, the value of `--benchmark_filter`.
//
// A pattern with a `*` or a `?` in it is a glob that has to match the whole name: `alloc/*` selects the names
// that start with "alloc/". Any other pattern selects the names it occurs in: `vec` selects every name with
// "vec" in it. A leading `-` turns the selection around. An empty pattern, or `all`, selects everything.
//
// Upstream matches a regular expression here. `ib` has no regex engine, see docs/BENCHMARKING.md.
class Filter
{
    String m_pattern;
    bool m_negative = false;
    bool m_is_glob = false;

public:
    // the filter that selects everything
    Filter() = default;

    static auto parse(Str spec) -> Filter;

    auto matches(Str name) const -> bool;
};

}  // namespace ib::bench
