// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/time.hpp"

#include "ib/test/test.hpp"

namespace ib::time::test
{

IB_TEST(datetime_utc)
{
    auto sys_time = time::SystemTime::now();
    auto dt_utc = DateTime::from_utc(sys_time);

    ib::assert_ge(dt_utc.year, 2025);

    ib::assert_ge(dt_utc.month, 1);
    ib::assert_le(dt_utc.month, 12);

    ib::assert_ge(dt_utc.day, 1);
    ib::assert_le(dt_utc.day, 31);
}

IB_TEST(datetime_local)
{
    auto sys_time = time::SystemTime::now();
    auto dt_local = DateTime::from_local(sys_time);

    ib::assert_ge(dt_local.year, 2025);

    ib::assert_ge(dt_local.month, 1);
    ib::assert_le(dt_local.month, 12);

    ib::assert_ge(dt_local.day, 1);
    ib::assert_le(dt_local.day, 31);
}

}  // namespace ib::time::test
