// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/time/systime.hpp"

#include "ib/sys/time.hpp"

namespace ib::time
{

auto SystemTime::now() -> SystemTime
{
    const auto sys_imp = sys::SystemTime::now();
    return SystemTime{sys_imp.micros};
}

auto SystemTime::elapsed() const -> Duration
{
    const auto now = SystemTime::now();
    const auto dur = num::saturating_sub(now.m_micros, m_micros);
    return Duration::from_micros(dur);
}

auto SystemTime::duration_since(SystemTime earlier) const -> Duration
{
    const auto dur = num::saturating_sub(m_micros, earlier.m_micros);
    return Duration::from_micros(dur);
}

auto SystemTime::as_secs() const -> u64
{
    return m_micros / MICROS_PER_SEC;
}

auto SystemTime::subsec_nanos() const -> u32
{
    const auto nanos = m_micros % MICROS_PER_SEC * NANOS_PER_MICRO;
    return u32(nanos);
}

auto SystemTime::subsec_micros() const -> u32
{
    const auto micros = m_micros % MICROS_PER_SEC;
    return u32(micros);
}

auto SystemTime::subsec_millis() const -> u32
{
    const auto millis = m_micros % MICROS_PER_SEC / MICROS_PER_MILLI;
    return u32(millis);
}

auto SystemTime::operator==(SystemTime other) const -> bool
{
    return m_micros == other.m_micros;
}

auto SystemTime::operator<=>(SystemTime other) const -> i32
{
    if (m_micros < other.m_micros)
    {
        return -1;
    }
    if (m_micros > other.m_micros)
    {
        return +1;
    }
    return 0;
}

auto SystemTime::operator+(Duration dur) const -> SystemTime
{
    const auto us = m_micros + dur.as_micros();
    return SystemTime{us};
}

auto SystemTime::operator-(Duration dur) const -> SystemTime
{
    const auto us = num::saturating_sub(m_micros, dur.as_micros());
    return SystemTime{us};
}

auto SystemTime::operator-(SystemTime other) const -> Duration
{
    const auto dur = num::saturating_sub(m_micros, other.m_micros);
    return Duration::from_micros(dur);
}

void SystemTime::fmt(fmt::Formatter& f) const
{
    f.write_fmt("{}us", m_micros);
}

}  // namespace ib::time
