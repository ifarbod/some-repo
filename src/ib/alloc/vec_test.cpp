// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"

namespace ib::vec::test
{

struct RefCnt
{
    i32* m_cnt;

public:
    RefCnt(i32& cnt IB_LIFETIMEBOUND) : m_cnt{&cnt} { *m_cnt += 1; }

    ~RefCnt()
    {
        if (!m_cnt)
        {
            return;
        }
        *m_cnt -= 1;
    }

    RefCnt(RefCnt&& other) : m_cnt{other.m_cnt} { other.m_cnt = nullptr; }
};

IB_TEST(index)
{
    i32 tmp[] = {0, 1, 2, 3};

    auto v = Vec<i32>::from(tmp);
    ib::assert_eq(v[0], 0);
    ib::assert_eq(v[1], 1);
}

IB_TEST(slice)
{
    i32 tmp[] = {0, 1, 2, 3};

    auto v = Vec<i32>::from(tmp);
    auto s = v.as_slice();
    ib::assert_eq(s.as_ptr(), v.as_ptr());
    ib::assert_eq(s.len(), v.len());
}

IB_TEST(clone)
{
    u32 tmp[] = {0, 1, 2, 3};

    auto x = Vec<u32>::from(tmp);
    auto y = x.clone();
    for (auto i = 0U; i < x.len(); ++i)
    {
        ib::assert_eq(x[i], i);
        ib::assert_eq(y[i], i);
    }
}

IB_TEST(push)
{
    i32 tmp[] = {0, 1, 2, 3};

    auto v = Vec<i32>::from(tmp);
    v.push(4);
    v.push(5);
    ib::assert_eq(v.len(), 6U);
    ib::assert_eq(v[v.len() - 1], 5);
}

IB_TEST(pop)
{
    i32 tmp[] = {0, 1, 2, 3};

    auto v = Vec<i32>::from(tmp);
    ib::assert_eq(v.pop().unwrap(), 3);
    ib::assert_eq(v.pop().unwrap(), 2);
    ib::assert_eq(v.pop().unwrap(), 1);
    ib::assert_eq(v.pop().unwrap(), 0);
};

IB_TEST(insert)
{
    u32 tmp[] = {0, 1, 3};

    auto v = Vec<u32>::from(tmp);
    v.insert(2U, 2);
    v.insert(4U, 4);
    ib::assert_eq(v.len(), 5U);
    for (auto i = 0U; i < 5U; ++i)
    {
        ib::assert_eq(v[i], i);
    }
}

IB_TEST(remove)
{
    i32 tmp[] = {0, 1, 2, 3};

    auto v = Vec<i32>::from(tmp);
    v.remove(1);
    ib::assert_eq(v.len(), 3U);
    ib::assert_eq(v[2], 3);
}

IB_TEST(reserve)
{
    auto v = Vec<i32>::with_capacity(10);
    ib::assert_eq(v.capacity(), 10U);
    for (auto i = 0; i < 10; ++i)
    {
        v.push(i);
    }
    v.reserve(1);
    ib::assert_ge(v.capacity(), 16U);
}

IB_TEST(shrink)
{
    auto v = Vec<i32>::with_capacity(10);
    ib::assert_eq(v.capacity(), 10U);
    v.shrink_to(5);
    ib::assert_ge(v.capacity(), 5U);
}

IB_TEST(shrink_to_fit)
{
    auto v = Vec<i32>::with_capacity(10);
    ib::assert_eq(v.capacity(), 10U);
    v.push(1);
    v.push(2);
    v.shrink_to_fit();
    ib::assert_eq(v.capacity(), 2U);
}

IB_TEST(drain)
{
    i32 tmp[] = {0, 1, 2, 3, 4, 5};

    auto v = Vec<i32>::from(tmp);
    {
        auto drain = v.drain({2, 4});
        auto idx = 2;
        drain.for_each(
            [&idx](const i32& x)
            {
                ib::assert_eq(x, idx);
                idx++;
            });
    }
    ib::assert_eq(v.len(), 4U);
    ib::assert_eq(v[0], 0);
    ib::assert_eq(v[1], 1);
    ib::assert_eq(v[2], 4);
    ib::assert_eq(v[3], 5);
}

IB_TEST(memory)
{
    auto cnt = 0;
    auto v = Vec<RefCnt>{};

    // push
    for (auto i = 0; i < 10; ++i)
    {
        v.push(RefCnt{cnt});
        ib::assert_eq(cnt, i + 1);
    }

    // pop
    v.pop();
    ib::assert_eq(cnt, 9);

    // insert
    v.insert(5, RefCnt{cnt});
    ib::assert_eq(cnt, 10);

    // remove
    v.remove(5);
    ib::assert_eq(cnt, 9);

    // drain
    v.drain({0, 5});
    ib::assert_eq(cnt, 4);
}

IB_TEST(retain)
{
    // empty
    {
        auto v = Vec<i32>{};
        v.retain([](i32) { return false; });
        ib::assert_eq(v.len(), 0U);
    }

    // normal
    {
        u32 tmp[] = {0, 1, 2, 3, 4, 5};
        auto v = Vec<u32>::from(tmp);
        v.retain([](u32 x) { return x % 2 == 0; });
        ib::assert_eq(v.len(), 3U);
        for (auto i = 0U; i < v.len(); ++i)
        {
            ib::assert_eq(v[i], i * 2);
        }
    }

    // all
    {
        u32 tmp[] = {0, 1, 2, 3, 4, 5};
        auto v = Vec<u32>::from(tmp);
        v.retain([](u32) { return true; });
        ib::assert_eq(v.len(), 6U);
        for (auto i = 0U; i < v.len(); ++i)
        {
            ib::assert_eq(v[i], i);
        }
    }

    // none
    {
        i32 tmp[] = {0, 1, 2, 3, 4, 5};
        auto v = Vec<i32>::from(tmp);
        v.retain([](i32) { return false; });
        ib::assert_eq(v.len(), 0U);
    }
}

}  // namespace ib::vec::test
