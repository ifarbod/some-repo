// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::toml::test::external
{

/// what Rust's `toml` does with a document of the toml-test suite
struct UpstreamCase
{
    Str path;
    bool ok;
    /// the result of `to_string`, or the error
    Str text;
    Str pretty;
};

auto upstream_cases() -> Slice<const UpstreamCase>;

}  // namespace ib::toml::test::external
