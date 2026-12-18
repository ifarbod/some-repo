// Copyright 2016 Ismael Jimenez Martinez. All rights reserved.
// Copyright 2017 Roman Lebedev. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/statistics.h to the ib standard library (no STL); the minimum
// and the maximum are additions. See docs/THIRD_PARTY.md.

#pragma once

#include "ib/bench/runner.hpp"

namespace ib::bench
{

// The aggregates a repeated benchmark is summarized with. Each takes one value per repetition.

auto statistics_mean(Slice<const f64> v) -> f64;
auto statistics_median(Slice<const f64> v) -> f64;

// the sample standard deviation, 0 for fewer than two values
auto statistics_stddev(Slice<const f64> v) -> f64;

// the coefficient of variation: the standard deviation as a fraction of the mean
auto statistics_cv(Slice<const f64> v) -> f64;

auto statistics_min(Slice<const f64> v) -> f64;
auto statistics_max(Slice<const f64> v) -> f64;

// The aggregate reports of the repetitions of one instance: one `Run` per statistic of the instance, computed
// over the runs that were not skipped. Empty when fewer than two runs succeeded.
auto compute_stats(Slice<const Run> reports) -> Vec<Run>;

}  // namespace ib::bench
