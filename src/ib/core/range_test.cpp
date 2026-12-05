// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test.hpp"

namespace ib::range::test
{

IB_TEST(range)
{
    const auto r = Range{0U, 10U};
    ib::assert_eq(r.m_start, 0U);
    ib::assert_eq(r.m_end, 10U);
    ib::assert_eq(r.len(), 10U);

    const auto r2 = Range{5U, End{}};
    ib::assert_eq(r2.m_start, 5U);
    ib::assert_eq(r2.m_end, num::Int<u32>::MAX);
}

IB_TEST(range_wrap)
{
    const auto a = Range{0U, 10U}.wrap(5U);
    ib::assert_eq(a.m_start, 0U);
    ib::assert_eq(a.m_end, 5U);
    ib::assert_eq(a.len(), 5U);

    const auto b = Range{10U, 20U}.wrap(5U);
    ib::assert_eq(b.m_start, 5U);
    ib::assert_eq(b.m_end, 5U);
    ib::assert_eq(b.len(), 0U);
}

IB_TEST(range_fmt)
{
    const auto r = Range{0U, 10U};
    ib::assert_eq(string::format("{}", r), "0..10");

    const auto r2 = Range{5U, $};
    ib::assert_eq(string::format("{}", r2), "5..$");
}

IB_TEST(range_for)
{
    auto sum = 0U;
    for (auto i : Range{0U, 10U})
    {
        sum += i;
    }
    ib::assert_eq(sum, 45U);
}

}  // namespace ib::range::test
