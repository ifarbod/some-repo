// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::time
{

struct Instant
{
    u64 m_nanos = 0;

public:
    static auto now() -> Instant;

    auto elapsed() const -> Duration;
    auto duration_since(Instant earlier) const -> Duration;

public:
    auto operator==(Instant other) const -> bool;
    auto operator<=>(Instant other) const -> i32;

    auto operator+(Duration dur) const -> Instant;
    auto operator-(Duration dur) const -> Instant;
    auto operator-(Instant other) const -> Duration;

public:
    void fmt(fmt::Formatter& f) const;
};

}  // namespace ib::time
