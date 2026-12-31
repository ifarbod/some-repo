// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/collections/queue.hpp"
#include "ib/io.hpp"
#include "ib/test/test.hpp"

namespace ib::collections::queue::test
{

IB_TEST(push_pop)
{
    auto q = Queue<i32>{};
    for (auto i = 0; i < 6; ++i)
    {
        q.push(i);
    }
    ib::assert_eq(q.len(), 6U);
    ib::assert_eq(q.top(), Option{0});

    for (auto i = 0; i < 2; ++i)
    {
        const auto x = q.pop();
        ib::assert_eq(x, Option{i});
    }
    ib::assert_eq(q.len(), 4U);
    ib::assert_eq(q.top(), Option{2});

    for (auto i = 6; i < 8; ++i)
    {
        q.push(i);
    }
    ib::assert_eq(q.len(), 6U);
    ib::assert_eq(q.top(), Option{2});
}

IB_TEST(reserve)
{
    auto q = Queue<i32>{};
    q.push(0);
    q.reserve(10);

    auto sa = q.as_slices();
    for (auto i = 1; i < 10; ++i)
    {
        q.push(i);
    }
    auto sb = q.as_slices();
    ib::assert_eq(sa.get<0>().m_ptr, sb.get<0>().m_ptr);
}

IB_TEST(iter)
{
    auto q = Queue<i32>::with_capacity(10);
    for (auto i = 0; i < 10; ++i)
    {
        q.push(i);
    }

    auto iter = q.iter();
    for (auto i = 0; i < 10; ++i)
    {
        ib::assert_eq(iter.next(), Option{i});
    }
    ib::assert_eq(iter.next(), Option<i32>{});
}

}  // namespace ib::collections::queue::test
