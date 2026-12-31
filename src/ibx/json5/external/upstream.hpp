// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::json5::test::external
{

/// what Rust's `json5` does with a document of the json5-tests suite
struct UpstreamCase
{
    Str path;
    bool ok;
    /// the value: `n`, `true`, `i1`, `f` with the bits of a float, `"text"`, `[1,]`, `{"key":1,}`
    Str value;
    /// the result of `to_string`, or the error
    Str text;
};

auto upstream_cases() -> Slice<const UpstreamCase>;

}  // namespace ib::json5::test::external
