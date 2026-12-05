// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::time
{

struct SystemTime
{
    u64 m_micros = 0;

public:
    static auto now() -> SystemTime;

    auto elapsed() const -> Duration;
    auto duration_since(SystemTime earlier) const -> Duration;

    auto as_secs() const -> u64;
    auto subsec_nanos() const -> u32;
    auto subsec_micros() const -> u32;
    auto subsec_millis() const -> u32;

public:
    auto operator==(SystemTime other) const -> bool;
    auto operator<=>(SystemTime other) const -> i32;

    auto operator+(Duration dur) const -> SystemTime;
    auto operator-(Duration dur) const -> SystemTime;
    auto operator-(SystemTime other) const -> Duration;

public:
    void fmt(fmt::Formatter& f) const;
};

}  // namespace ib::time
