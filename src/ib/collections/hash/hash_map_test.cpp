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

IB_TEST(map_iter)
{
    auto t = HashMap<u32, u32>{};

    // an empty map yields nothing
    ib::assert_eq(t.iter().count(), 0U);

    for (auto i = 0U; i < 100U; ++i)
    {
        t.insert(i, i * 10);
    }

    // every entry is yielded exactly once, under its own key
    auto cnt = 0U;
    auto key_sum = u64{0};
    t.iter().for_each(
        [&](Tuple<const u32&, const u32&> kv)
        {
            const auto& k = kv.get<0>();
            const auto& v = kv.get<1>();
            ib::assert_eq(t.get(k), Option{v});
            key_sum += k;
            cnt += 1;
        });
    ib::assert_eq(cnt, t.len());
    ib::assert_eq(key_sum, u64{99U * 100U / 2U});

    // removed entries are not yielded
    for (auto i = 0U; i < 100U; i += 2)
    {
        t.remove(i);
    }

    cnt = 0;
    t.iter().for_each(
        [&](Tuple<const u32&, const u32&> kv)
        {
            const auto& k = kv.get<0>();
            const auto& v = kv.get<1>();
            ib::assert_eq(k % 2, 1U);
            ib::assert_eq(t.get(k), Option{v});
            cnt += 1;
        });
    ib::assert_eq(cnt, t.len());
    ib::assert_eq(cnt, 50U);
}

IB_TEST(map_iter_mut)
{
    auto t = HashMap<u32, u32>{};
    for (auto i = 0U; i < 100U; ++i)
    {
        t.insert(i, i);
    }

    // values are mutable through iter_mut
    t.iter_mut().for_each(
        [](Tuple<const u32&, u32&> kv)
        {
            auto& k = kv.get<0>();
            auto& v = kv.get<1>();
            v = k * 10;
        });

    for (auto i = 0U; i < 100U; ++i)
    {
        ib::assert_eq(t.get(i), Option{i * 10});
    }

    // mutate only a subset
    t.iter_mut().for_each(
        [](Tuple<const u32&, u32&> kv)
        {
            auto& k = kv.get<0>();
            auto& v = kv.get<1>();
            if (k % 2 == 0)
            {
                v += 1;
            }
        });

    for (auto i = 0U; i < 100U; ++i)
    {
        ib::assert_eq(t.get(i), Option{i * 10 + (i % 2 == 0 ? 1U : 0U)});
    }
}

IB_TEST(map_iter_mut_string)
{
    auto t = HashMap<u32, String>{};
    for (auto i = 0U; i < 10U; ++i)
    {
        t.insert(i, String::from("v"));
    }

    t.iter_mut().for_each([](Tuple<const u32&, String&> kv) { kv.get<1>().push_str("!"); });

    for (auto i = 0U; i < 10U; ++i)
    {
        ib::assert_eq(t.get(i).unwrap(), String::from("v!"));
    }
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
