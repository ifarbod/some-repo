// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test.hpp"
#include "ib/io.hpp"

namespace ib::time::test
{

IB_TEST(duration_from)
{
    const auto a = Duration::from_secs(1);
    ib::assert_eq(a.m_nanos, 1000000000U);

    const auto b = Duration::from_millis(1);
    ib::assert_eq(b.m_nanos, 1000000U);

    const auto c = Duration::from_micros(1);
    ib::assert_eq(c.m_nanos, 1000U);

    const auto d = Duration::from_nanos(1);
    ib::assert_eq(d.m_nanos, 1U);

    const auto e = Duration::from_secs_f32(1.5F);
    ib::assert_eq(e.m_nanos, 1500000000U);

    const auto f = Duration::from_secs_f64(1.5);
    ib::assert_eq(f.m_nanos, 1500000000U);
}

IB_TEST(duration_as)
{
    const auto t = Duration::from_millis(15);
    ib::assert_eq(t.as_secs(), 0U);
    ib::assert_eq(t.as_nanos(), 15000000U);
    ib::assert_eq(t.as_millis(), 15U);
    ib::assert_eq(t.as_micros(), 15000U);

    ib::assert_flt_eq(t.as_secs_f32(), 0.015, 1e-6);
    ib::assert_flt_eq(t.as_secs_f64(), 0.015, 1e-10);
}

IB_TEST(duration_subsec)
{
    const auto t = Duration::from_millis(15);
    ib::assert_eq(t.subsec_millis(), 15U);
    ib::assert_eq(t.subsec_micros(), 15000U);
    ib::assert_eq(t.subsec_nanos(), 15000000U);
}

IB_TEST(duration_cmp)
{
    const auto a = Duration::from_millis(15);
    const auto b = Duration::from_millis(20);

    ib::assert_eq(a < b, true);
    ib::assert_eq(a > b, false);
    ib::assert_eq(a <= b, true);
    ib::assert_eq(a >= b, false);

    ib::assert_eq(b < a, false);
    ib::assert_eq(b > a, true);
    ib::assert_eq(b <= a, false);
    ib::assert_eq(b >= a, true);

    ib::assert_eq(a == b, false);
    ib::assert_eq(a != b, true);
}

IB_TEST(duration_fmt)
{
    io::println("1.5s => {}", Duration::from_secs_f32(1.5F));
    io::println("15ms => {}", Duration::from_millis(15));
    io::println("15us => {}", Duration::from_micros(15));
    io::println("15ns => {}", Duration::from_nanos(15));
}

}  // namespace ib::time::test
