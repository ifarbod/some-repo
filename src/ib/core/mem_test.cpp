// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test.hpp"

namespace ib::mem::test
{

IB_TEST(layout_of)
{
    using A = u32;
    ib::assert_eq(Layout::of<A>().size, sizeof(A));
    ib::assert_eq(Layout::of<A>().align, alignof(A));

    using B = u64;
    ib::assert_eq(Layout::of<B>().size, sizeof(B));
    ib::assert_eq(Layout::of<B>().align, alignof(B));

    using C = Tuple<u32, u64>;
    ib::assert_eq(Layout::of<C>().size, sizeof(C));
    ib::assert_eq(Layout::of<C>().align, alignof(C));
}

IB_TEST(layout_for_value)
{
    const auto a = 0U;
    ib::assert_eq(Layout::for_value(a).size, sizeof(u32));
    ib::assert_eq(Layout::for_value(a).align, alignof(u32));

    const auto b = 0ULL;
    ib::assert_eq(Layout::for_value(b).size, sizeof(u64));
    ib::assert_eq(Layout::for_value(b).align, alignof(u64));

    const auto c = Tuple{0U, 0ULL};
    ib::assert_eq(Layout::for_value(c).size, sizeof(u64) * 2);
    ib::assert_eq(Layout::for_value(c).align, alignof(u64));
    
    const auto d = RawBuf<u32>{};
    ib::assert_eq(Layout::for_value(d).size, sizeof(usize) * 2);
    ib::assert_eq(Layout::for_value(d).align, alignof(usize));
}

IB_TEST(layout_array)
{
    ib::assert_eq(Layout::array<u32>(3).size, sizeof(u32) * 3);
    ib::assert_eq(Layout::array<u32>(3).align, alignof(u32));

    ib::assert_eq(Layout::array<u64>(5).size, sizeof(u64) * 5);
    ib::assert_eq(Layout::array<u64>(5).align, alignof(u64));
}

IB_TEST(move)
{
    auto a = String::from("a");
    ib::assert_eq(a, "a");

    auto b = mem::move(a);
    ib::assert_eq(b, "a");
}

IB_TEST(swap)
{
    auto a = String::from("a");
    auto b = String::from("b");

    mem::swap(a, b);
    ib::assert_eq(a, "b");
    ib::assert_eq(b, "a");
}

struct RefCount
{
    i32* m_cnt;

public:
    RefCount(i32& cnt IB_LIFETIMEBOUND) : m_cnt{&cnt} { *m_cnt += 1; }

    ~RefCount()
    {
        if (m_cnt == nullptr)
        {
            return;
        }
        *m_cnt -= 1;
    }

    RefCount(RefCount&& other) : m_cnt{other.m_cnt} { other.m_cnt = nullptr; }
};

IB_TEST(assign)
{
    auto a = String::from("a");
    ib::assert_eq(a, "a");

    mem::assign(a, String::from("b"));
    ib::assert_eq(a, "b");
}

IB_TEST(replace)
{
    auto a = String::from("a");
    ib::assert_eq(a, "a");

    auto b = mem::replace(a, String::from("b"));
    ib::assert_eq(a, "b");
    ib::assert_eq(b, "a");
}

IB_TEST(take)
{
    auto a = 2;
    ib::assert_eq(a, 2);

    auto b = mem::take(a);
    ib::assert_eq(a, 0);
    ib::assert_eq(b, 2);
}

}  // namespace ib::mem::test
