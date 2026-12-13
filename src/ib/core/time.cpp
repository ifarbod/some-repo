// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/core/time.hpp"

#include "ib/core/fmt.hpp"
#include "ib/core/num.hpp"

namespace ib::time
{

auto Duration::from_secs(u64 secs) -> Duration
{
    return {secs * NANOS_PER_SEC};
}

auto Duration::from_millis(u64 millis) -> Duration
{
    return {millis * NANOS_PER_MILLI};
}

auto Duration::from_micros(u64 micros) -> Duration
{
    return {micros * NANOS_PER_MICRO};
}

auto Duration::from_nanos(u64 nanos) -> Duration
{
    return Duration{nanos};
}

auto Duration::from_secs_f32(f32 secs) -> Duration
{
    if (!(secs > 0))
    {
        // match secs<=0 or NaN
        return Duration{0};
    }

    const auto nanos = f64{secs} * f64{NANOS_PER_SEC};
    return Duration{u64(nanos)};
}

auto Duration::from_secs_f64(f64 secs) -> Duration
{
    if (!(secs > 0))
    {
        // match secs<=0 or NaN
        return Duration{0};
    }

    const auto nanos = secs * f64{NANOS_PER_SEC};
    return Duration{u64(nanos)};
}

auto Duration::as_secs() const -> u64
{
    return m_nanos / NANOS_PER_SEC;
}

auto Duration::as_secs_f32() const -> f32
{
    const auto secs_f64 = f64(m_nanos) / f64{NANOS_PER_SEC};
    return f32(secs_f64);
}

auto Duration::as_secs_f64() const -> f64
{
    const auto secs_f64 = f64(m_nanos) / f64{NANOS_PER_SEC};
    return secs_f64;
}

auto Duration::as_nanos() const -> u64
{
    return m_nanos;
}

auto Duration::as_millis() const -> u64
{
    return m_nanos / NANOS_PER_MILLI;
}

auto Duration::as_micros() const -> u64
{
    return m_nanos / NANOS_PER_MICRO;
}

auto Duration::subsec_nanos() const -> u32
{
    const auto nanos_u64 = m_nanos % NANOS_PER_SEC;
    return u32(nanos_u64);
}

auto Duration::subsec_millis() const -> u32
{
    const auto millis_u64 = m_nanos % NANOS_PER_SEC / NANOS_PER_MILLI;
    return u32(millis_u64);
}

auto Duration::subsec_micros() const -> u32
{
    const auto micros_u64 = m_nanos % NANOS_PER_SEC / NANOS_PER_MICRO;
    return u32(micros_u64);
}

auto Duration::operator==(Duration other) const -> bool
{
    return m_nanos == other.m_nanos;
}

auto Duration::operator<=>(Duration other) const -> i32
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

void Duration::fmt(fmt::Formatter& f) const
{
    const auto secs = this->as_secs_f64();
    if (secs >= 1.0)
    {
        f.write_fmt("{.4} s", secs);
    }
    else if (secs >= 1e-3)
    {
        f.write_fmt("{.3} ms", secs * 1e3);
    }
    else if (secs >= 1e-6)
    {
        f.write_fmt("{.3} us", secs * 1e6);
    }
    else
    {
        f.write_fmt("{.3} ns", secs * 1e9);
    }
}

}  // namespace ib::time
