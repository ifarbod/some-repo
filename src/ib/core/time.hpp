// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/mod.hpp"

namespace ib::time
{

constexpr u64 MILLIS_PER_SEC = 1000U;
constexpr u64 MICROS_PER_SEC = 1000000U;
constexpr u64 NANOS_PER_SEC = 1000000000U;

constexpr u32 MICROS_PER_MILLI = 1000U;
constexpr u32 NANOS_PER_MICRO = 1000U;
constexpr u32 NANOS_PER_MILLI = 1000000U;

struct Duration
{
    u64 m_nanos = 0U;

public:
    static auto from_secs(u64 secs) -> Duration;
    static auto from_millis(u64 millis) -> Duration;
    static auto from_micros(u64 micros) -> Duration;
    static auto from_nanos(u64 nanos) -> Duration;
    static auto from_secs_f32(f32 secs) -> Duration;
    static auto from_secs_f64(f64 secs) -> Duration;

    auto as_secs() const -> u64;
    auto as_secs_f32() const -> f32;
    auto as_secs_f64() const -> f64;

    auto as_millis() const -> u64;
    auto as_micros() const -> u64;
    auto as_nanos() const -> u64;

    auto subsec_millis() const -> u32;
    auto subsec_micros() const -> u32;
    auto subsec_nanos() const -> u32;

public:
    auto operator==(Duration other) const -> bool;
    auto operator<=>(Duration other) const -> i32;

public:
    void fmt(fmt::Formatter& f) const;
};

}  // namespace ib::time
