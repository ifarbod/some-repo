// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/core.hpp"
#include "ib/test/test.hpp"

namespace ib::iter::test
{

IB_TEST(advance_by)
{
    const i32 v[] = {0, 1, 2, 3};

    auto iter = Slice{v}.iter();

    ib::assert_eq(iter.advance_by(2), 2U);
    ib::assert_eq(iter.next(), Option{2});

    ib::assert_eq(iter.advance_by(4), 1U);
    ib::assert_eq(iter.next(), None{});
}

IB_TEST(find)
{
    const i32 v[] = {0, 1, 2, 3};

    auto iter = Slice{v}.iter();
    ib::assert_eq(iter.find([](auto& x) { return x == 1; }), Option{1});
    ib::assert_eq(iter.next(), Option{2});
}

IB_TEST(rfind)
{
    const i32 v[] = {0, 1, 2, 3};

    auto iter = Slice{v}.iter();
    ib::assert_eq(iter.rfind([](auto& x) { return x == 3; }), Option{3});
    ib::assert_eq(iter.next_back(), Option{2});
}

IB_TEST(position)
{
    const i32 v[] = {0, 1, 2, 3};

    auto iter = Slice{v}.iter();
    ib::assert_eq(iter.position([](auto& x) { return x == 2; }), Option{2U});
    ib::assert_eq(iter.next(), Option{3});
}

IB_TEST(rposition)
{
    const i32 v[] = {0, 1, 2, 3};

    auto iter = Slice{v}.iter();
    ib::assert_eq(iter.rposition([](auto& x) { return x == 2; }), Option{2U});
    ib::assert_eq(iter.next_back(), Option{1});
}

IB_TEST(all)
{
    const i32 v[] = {0, 1, 2, 3};

    auto iter = Slice{v}.iter();
    ib::assert_eq(iter.all([](auto x) { return x != 2; }), false);
    ib::assert_eq(iter.next(), Option{3});
}

IB_TEST(any)
{
    const i32 v[] = {0, 1, 2, 3};

    auto iter = Slice{v}.iter();
    ib::assert_eq(iter.any([](auto x) { return x == 2; }), true);
    ib::assert_eq(iter.next(), Option{3});
}

IB_TEST(try_for_each)
{
    const i32 v[] = {0, 1, 2, 3};

    auto iter = Slice{v}.iter();

    auto sum = 0;
    iter.try_for_each(
        [&](auto x)
        {
            sum += x;
            return x != 2;
        });
    ib::assert_eq(sum, 3);
    ib::assert_eq(iter.next(), Option{3});
}

IB_TEST(for_each)
{
    const i32 v[] = {0, 1, 2, 3};

    auto sum = 0;
    Slice{v}.iter().for_each([&](auto x) { sum += x; });
    ib::assert_eq(sum, 6);
}

IB_TEST(fold)
{
    const i32 v[] = {0, 1, 2, 3};

    auto sum = Slice{v}.iter().fold(0, [](auto acc, auto x) { return acc + x; });
    ib::assert_eq(sum, 6);
}

IB_TEST(reduce)
{
    const i32 v[] = {0, 1, 2, 3};

    auto min_ref = Slice{v}.iter().reduce(
        [](auto& a IB_LIFETIMEBOUND, auto& b IB_LIFETIMEBOUND) -> auto& { return a < b ? a : b; });
    ib::assert_eq(min_ref, Option{v[0]});

    auto max_ref = Slice{v}.iter().reduce(
        [](auto& a IB_LIFETIMEBOUND, auto& b IB_LIFETIMEBOUND) -> auto& { return a > b ? a : b; });
    ib::assert_eq(max_ref, Option{v[3]});
}

IB_TEST(count)
{
    const i32 v[] = {0, 1, 2, 3};

    auto iter = Slice{v}.iter();
    ib::assert_eq(iter.count(), 4U);
}

IB_TEST(min)
{
    const i32 v[] = {0, 1, 2, 3, 4, 5};

    auto min_val = Slice{v}.iter().min();
    ib::assert_eq(min_val, Option{0});
}

IB_TEST(max)
{
    const i32 v[] = {0, 1, 2, 3, 4, 5};

    auto max_val = Slice{v}.iter().max();
    ib::assert_eq(max_val, Option{5});
}

IB_TEST(min_by_key)
{
    const i32 v[] = {0, 1, 2, 3, 4, 5};

    auto min_val = Slice{v}.iter().min_by_key([](auto& x) { return -x; });
    ib::assert_eq(min_val, Option{5});
}

IB_TEST(max_by_key)
{
    const i32 v[] = {0, 1, 2, 3, 4, 5};

    auto max_val = Slice{v}.iter().max_by_key([](auto& x) { return -x; });
    ib::assert_eq(max_val, Option{0});
}

IB_TEST(collect)
{
    const i32 v[] = {0, 1, 2, 3};

    auto vec = Slice{v}.iter().collect(Vec<i32>{});
    for (auto x : v)
    {
        ib::assert_eq(x, vec[u32(x)]);
    }
}

IB_TEST(collect_into)
{
    const i32 v[] = {0, 1, 2, 3};

    Vec<i32> vec;
    Slice{v}.iter().collect_into(vec);
    for (auto x : v)
    {
        ib::assert_eq(x, vec[u32(x)]);
    }
}

IB_TEST(take)
{
    const i32 v[] = {0, 1, 2, 3};

    auto iter = Slice{v}.iter().take(2);
    ib::assert_eq(iter.next(), Option{0});
    ib::assert_eq(iter.next(), Option{1});
    ib::assert_eq(iter.next(), None{});
}

}  // namespace ib::iter::test
