// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/time/instant.hpp"

#include "ib/sys/time.hpp"

namespace ib::time
{

auto Instant::now() -> Instant
{
    const auto sys_time = sys::Instant::now();
    const auto nanos = sys_time.sec * NANOS_PER_SEC + sys_time.nsec;
    return Instant{nanos};
}

auto Instant::elapsed() const -> Duration
{
    const auto now = Instant::now();
    const auto dur = num::saturating_sub(now.m_nanos, m_nanos);
    return Duration::from_nanos(dur);
}

auto Instant::duration_since(Instant earlier) const -> Duration
{
    const auto dur = num::saturating_sub(m_nanos, earlier.m_nanos);
    return Duration::from_nanos(dur);
}

auto Instant::operator==(Instant other) const -> bool
{
    return m_nanos == other.m_nanos;
}

auto Instant::operator<=>(Instant other) const -> i32
{
    if (m_nanos < other.m_nanos)
    {
        return -1;
    }
    if (m_nanos > other.m_nanos)
    {
        return +1;
    }
    return 0;
}

auto Instant::operator+(Duration dur) const -> Instant
{
    const auto ns = m_nanos + dur.as_nanos();
    return Instant{ns};
}

auto Instant::operator-(Duration dur) const -> Instant
{
    const auto ns = num::saturating_sub(m_nanos, dur.as_nanos());
    return Instant{ns};
}

auto Instant::operator-(Instant other) const -> Duration
{
    const auto dur = num::saturating_sub(m_nanos, other.m_nanos);
    return Duration::from_nanos(dur);
}

void Instant::fmt(fmt::Formatter& f) const
{
    f.write_fmt("{}ns", m_nanos);
}

}  // namespace ib::time
