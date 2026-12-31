// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"

namespace ib::slice::test
{

IB_TEST(simple)
{
    {
        const auto a = Slice<i32>{};
        ib::assert_eq(a.len(), 0U);
        ib::assert_eq(a.is_empty(), true);
    }

    {
        const i32 v[] = {1, 2, 3};
        const auto b = Slice{v};
        ib::assert_eq(b.as_ptr(), b.m_ptr);
        ib::assert_eq(b.len(), 3U);
        ib::assert_eq(b.is_empty(), false);
    }
}

IB_TEST(index)
{
    const i32 v[] = {1, 2, 3};
    const auto s = Slice{v};
    ib::assert_eq(s.len(), 3U);
    ib::assert_eq(s.is_empty(), false);
    ib::assert_eq(s[0], 1);
    ib::assert_eq(s[1], 2);
    ib::assert_eq(s[2], 3);
}

IB_TEST(slice)
{
    const i32 v[] = {1, 2, 3};
    const auto a = Slice{v};

    {
        const auto b = a[{1, 3}];
        ib::assert_eq(b.len(), 2U);
        ib::assert_eq(b[0], 2);
        ib::assert_eq(b[1], 3);
    }

    {
        const auto c = a[{0, 3}];
        ib::assert_eq(c.len(), 3U);
        ib::assert_eq(c[0], 1);
        ib::assert_eq(c[1], 2);
        ib::assert_eq(c[2], 3);
    }

    {
        const auto d = a[{2, $}];
        ib::assert_eq(d.len(), 1U);
        ib::assert_eq(d[0], 3);
    }

    {
        const auto e = a[{5, 6}];
        ib::assert_eq(e.len(), 0U);
        ib::assert_eq(e.is_empty(), true);
    }
}

IB_TEST(split_at)
{
    const i32 v[] = {1, 2, 3};
    const auto a = Slice{v};

    const auto b_c = a.split_at(1);
    const auto b = b_c.get<0>();
    const auto c = b_c.get<1>();
    ib::assert_eq(b.len(), 1U);
    ib::assert_eq(b[0], 1);
    ib::assert_eq(c.len(), 2U);
    ib::assert_eq(c[0], 2);
    ib::assert_eq(c[1], 3);

    const auto d_e = a.split_at(3);
    const auto d = d_e.get<0>();
    const auto e = d_e.get<1>();
    ib::assert_eq(d.len(), 3U);
    ib::assert_eq(d[0], 1);
    ib::assert_eq(d[1], 2);
    ib::assert_eq(d[2], 3);
    ib::assert_eq(e.len(), 0U);
    ib::assert_eq(e.is_empty(), true);
}

IB_TEST(swap)
{
    i32 v[] = {1, 2, 3};

    auto a = Slice{v};
    a.swap(0, 2);
    ib::assert_eq(a[0], 3);
    ib::assert_eq(a[1], 2);
    ib::assert_eq(a[2], 1);
}

IB_TEST(fill)
{
    i32 v[] = {1, 2, 3};
    auto a = Slice{v};
    a.fill(0);
    ib::assert_eq(a[0], 0);
    ib::assert_eq(a[1], 0);
    ib::assert_eq(a[2], 0);
}

IB_TEST(eq)
{
    const i32 v1[] = {1, 2, 3};
    const i32 v2[] = {1, 2, 3};
    const i32 v3[] = {4, 5, 6};
    const auto a = Slice{v1};
    const auto b = Slice{v2};
    const auto c = Slice{v3};

    ib::assert_eq(a, b);
    ib::assert_ne(a, c);
}

IB_TEST(contains)
{
    const i32 v[] = {1, 2, 3};
    const auto s = Slice{v};
    ib::assert_eq(s.contains(2), true);
    ib::assert_eq(s.contains(4), false);
}

IB_TEST(starts_with)
{
    const i32 v[] = {1, 2, 3};
    const auto s = Slice{v};

    ib::assert_eq(s.starts_with({v + 0, 2}), true);
    ib::assert_eq(s.starts_with({v + 1, 2}), false);
}

IB_TEST(ends_with)
{
    const i32 v[] = {1, 2, 3};
    const auto s = Slice{v};
    ib::assert_eq(s.ends_with({v + 1, 2}), true);
    ib::assert_eq(s.ends_with({v + 0, 2}), false);
}

IB_TEST(iter)
{
    const i32 v[] = {1, 2, 3};
    const auto s = Slice{v};

    auto it = s.iter();
    ib::assert_eq(it.next(), Option{1});
    ib::assert_eq(it.next(), Option{2});
    ib::assert_eq(it.next(), Option{3});
    ib::assert_eq(it.next().is_some(), false);
}

IB_TEST(windows)
{
    const i32 v[] = {1, 2, 3};
    const auto s = Slice{v};

    // forward: 2
    {
        auto w = s.windows(2);
        ib::assert_eq(w.next(), Option{Slice{v + 0, 2}});
        ib::assert_eq(w.next(), Option{Slice{v + 1, 2}});
        ib::assert_eq(w.next().is_some(), false);
    }

    // forward: 3
    {
        auto w = s.windows(3);
        ib::assert_eq(w.next(), Option{Slice{v + 0, 3}});
        ib::assert_eq(w.next().is_some(), false);
    }

    // backward: 2
    {
        auto w = s.windows(2);
        ib::assert_eq(w.next_back(), Option{Slice{v + 1, 2}});
        ib::assert_eq(w.next_back(), Option{Slice{v + 0, 2}});
        ib::assert_eq(w.next_back().is_some(), false);
    }
}

IB_TEST(chunks)
{
    const i32 v[] = {1, 2, 3};
    const auto s = Slice{v};

    {
        auto c = s.chunks(2);
        ib::assert_eq(c.next(), Option{Slice{v + 0, 2}});
        ib::assert_eq(c.next(), Option{Slice{v + 2, 1}});
        ib::assert_eq(c.next().is_some(), false);
    }

    {
        auto c = s.chunks(3);
        ib::assert_eq(c.next(), Option{Slice{v + 0, 3}});
        ib::assert_eq(c.next().is_some(), false);
    }
}

}  // namespace ib::slice::test
