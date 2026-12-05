// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/collections/hash/hash_map.hpp"
#include "ib/test/test.hpp"

namespace ib::collections::hash::test
{

IB_TEST(map_get)
{
    auto t = HashMap<i32, i32>{};
    t.insert(1, 10);
    auto v = t.get_mut(1);
    ib::assert_eq(v.is_some(), true);

    *v = 11;
    ib::assert_eq(t.get(1), Option{11});
}

IB_TEST(map_try_insert)
{
    auto t = HashMap<u32, u32>{};

    for (auto i = 0U; i < 5U; ++i)
    {
        t.try_insert(i, i * 10);
        ib::assert_eq(t.len(), i + 1);
    }

    ib::assert_eq(t.get(0U), Option{0U});
    ib::assert_eq(t.get(1U), Option{10U});
    ib::assert_eq(t.get(5U), Option<u32>{});

    for (auto i = 5U; i < 10U; ++i)
    {
        t.try_insert(i, i * 10);
        ib::assert_eq(t.len(), i + 1);
    }

    ib::assert_eq(t.get(5U), Option{50U});
    ib::assert_eq(t.get(9U), Option{90U});
    ib::assert_eq(t.get(10U), Option<u32>{});
    for (auto i = 10U; i < 100U; ++i)
    {
        t.try_insert(i, i * 10);
        ib::assert_eq(t.len(), i + 1);
        ib::assert_eq(t.get(i), Option{i * 10});
    }

    for (auto i = 0U; i < 100U; ++i)
    {
        ib::assert_eq(t.get(i), Option{i * 10});
    }

    ib::assert_lt(t.capacity(), t.len() * 4);
}

IB_TEST(map_insert)
{
    auto t = HashMap<u32, u32>{};
    for (auto i = 0U; i < 10U; ++i)
    {
        t.insert(i, i * 10);
        ib::assert_eq(t.get(i), Option{i * 10});
        ib::assert_eq(t.len(), i + 1);
        t.insert(i, i * 100);
        ib::assert_eq(t.get(i), Option{i * 100});
        ib::assert_eq(t.len(), i + 1);
    }

    ib::assert_eq(t.len(), 10U);
}

IB_TEST(map_remove)
{
    auto t = HashMap<i32, i32>{};
    for (auto i = 0; i < 3; ++i)
    {
        t.insert(i, i * 10);
    }

    for (auto i = 0; i < 3; ++i)
    {
        ib::assert_eq(t.remove(i), Option{i * 10});
        ib::assert_eq(t.get(i), Option<i32>{});
    }

    for (auto i = 0; i < 100; ++i)
    {
        t.insert(i, i * 10);
        ib::assert_eq(t.get(i), Option{i * 10});
    }

    for (auto i = 0; i < 100; ++i)
    {
        ib::assert_eq(t.remove(i), Option{i * 10});
    }

    ib::assert_eq(t.len(), 0U);
}

}  // namespace ib::collections::hash::test
