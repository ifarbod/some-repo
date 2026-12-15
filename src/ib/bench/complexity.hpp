// Copyright 2016 Ismael Jimenez Martinez. All rights reserved.
// SPDX-License-Identifier: Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from Google Benchmark's src/complexity.h to the ib standard library (no STL); the curves 2^N
// and N! are additions. See docs/THIRD_PARTY.md.
//
// Source project : https://github.com/ismaelJimenez/cpp.leastsq
// Adapted to be used with google benchmark

#pragma once

#include "ib/bench/runner.hpp"

namespace ib::bench
{

// How well a curve describes the times of a family: time = coef * curve(N).
struct LeastSq
{
    // the coefficient of the curve, in seconds
    f64 coef = 0.0;

    // the root mean square of what the curve misses, as a fraction of the mean time
    f64 rms = 0.0;

    // the curve: the one that was asked for, or after `BigO::Auto` the one that fits best
    BigO complexity = BigO::None;
};

// The two reports of a complexity fit over the runs of a family, which each have their N and their time: "BigO"
// holds the coefficients of the curve for the real and the CPU time, "RMS" how far the times are off it. Empty
// for fewer than two runs, a curve needs two points at least.
//
// The curve is the one the family asked for. With `BigO::Auto` it is the one that fits the CPU times best, out
// of (1), lgN, N, NlgN, N^2, N^3, 2^N and N!.
auto compute_big_o(Slice<const Run> reports) -> Vec<Run>;

namespace detail
{

// The curve of a complexity class as a function of N. `BigO::O1`, and anything that names no curve, is constant.
auto fitting_curve(BigO complexity) -> BigOFunc;

// Fits `fitting_curve` to the points (n[i], time[i]) by least squares. The result names its curve
// `BigO::Lambda`.
auto minimal_least_sq(Slice<const ComplexityN> n, Slice<const f64> time, BigOFunc fitting_curve) -> LeastSq;

// Fits the curve of `complexity`, or with `BigO::Auto` every curve there is, and returns the fit with the
// smallest error. There have to be two points at least.
auto minimal_least_sq(Slice<const ComplexityN> n, Slice<const f64> time, BigO complexity) -> LeastSq;

}  // namespace detail

}  // namespace ib::bench
