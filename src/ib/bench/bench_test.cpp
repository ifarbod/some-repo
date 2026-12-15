// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/bench.hpp"
#include "ib/test/test.hpp"

namespace ib::bench::test
{

IB_TEST(time_unit_str)
{
    ib::assert_eq(bench::time_unit_str(TimeUnit::Nanosecond), Str{"ns"});
    ib::assert_eq(bench::time_unit_str(TimeUnit::Microsecond), Str{"us"});
    ib::assert_eq(bench::time_unit_str(TimeUnit::Millisecond), Str{"ms"});
    ib::assert_eq(bench::time_unit_str(TimeUnit::Second), Str{"s"});
}

IB_TEST(time_unit_multiplier)
{
    ib::assert_flt_eq(bench::time_unit_multiplier(TimeUnit::Nanosecond), 1e9);
    ib::assert_flt_eq(bench::time_unit_multiplier(TimeUnit::Microsecond), 1e6);
    ib::assert_flt_eq(bench::time_unit_multiplier(TimeUnit::Millisecond), 1e3);
    ib::assert_flt_eq(bench::time_unit_multiplier(TimeUnit::Second), 1.0);
}

IB_TEST(time_unit_from_str)
{
    const TimeUnit units[] = {TimeUnit::Nanosecond, TimeUnit::Microsecond, TimeUnit::Millisecond, TimeUnit::Second};
    for (const auto unit : units)
    {
        const auto parsed = bench::time_unit_from_str(bench::time_unit_str(unit));
        ib::assert_(parsed.is_some(), "the name of a unit parses back");
        ib::assert_(*parsed == unit, "the name of a unit parses back to the unit");
    }

    ib::assert_(bench::time_unit_from_str("").is_none(), "an empty string is no unit");
    ib::assert_(bench::time_unit_from_str("sec").is_none(), "`sec` is no unit");
    ib::assert_(bench::time_unit_from_str("NS").is_none(), "units are lower case");
}

IB_TEST(version_names_the_port)
{
    ib::assert_(bench::version().starts_with("v1."), "the version starts with the upstream release");
    ib::assert_(bench::version().ends_with("-ib"), "the version marks the ib port");
}

}  // namespace ib::bench::test
