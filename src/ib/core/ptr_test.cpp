// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"

namespace ib::ptr::test
{

struct Cnt
{
    i32 ctor = 0;
    i32 dtor = 0;

public:
    auto operator==(const Cnt& other) const { return ctor == other.ctor && dtor == other.dtor; }

    void fmt(auto& f) const { f.write_fmt("({},{})", ctor, dtor); }
};

struct RefCnt
{
    Cnt* m_cnt;

public:
    RefCnt(Cnt& cnt) : m_cnt{&cnt} { m_cnt->ctor += 1; }

    ~RefCnt()
    {
        if (m_cnt)
        {
            m_cnt->dtor += 1;
        }
        m_cnt = nullptr;
    }

    RefCnt(RefCnt&& other) : m_cnt{other.m_cnt}
    {
        if (m_cnt)
        {
            m_cnt->ctor += 1;
        }
    }
};

IB_TEST(unique)
{
    using UPtr = ptr::Unique<i32>;

    auto p1 = UPtr{};
    ib::assert_eq(p1.ptr(), nullptr);

    auto val = 3;
    auto u2 = UPtr{&val};
    auto& u2_ptr = u2.m_ptr;
    ib::assert_eq(u2.ptr(), &val);
    ib::assert_eq(u2.ptr(), &val);

    auto u3 = mem::move(u2);
    ib::assert_eq(u3.ptr(), &val);
    ib::assert_eq(u2_ptr, nullptr);
}

IB_TEST(write)
{
    auto cnt = Cnt{};

    usize buf[1];
    auto ptr = ptr::cast<RefCnt>(buf);
    {
        ptr::write(ptr, RefCnt{cnt});
        ib::assert_eq(cnt, Cnt{2, 1});
    }
}

IB_TEST(read)
{
    auto cnt = Cnt{};

    usize buf[1];
    auto t = ptr::cast<RefCnt>(buf);
    ptr::write(t, RefCnt{cnt});
    ib::assert_eq(cnt, Cnt{2, 1});
    {
        auto a = ptr::read(t);
        ib::assert_eq(cnt, Cnt{3, 2});
    }
    ib::assert_eq(cnt, Cnt{3, 3});
}

IB_TEST(write_bytes)
{
    auto x = u32{0U};
    ptr::write_bytes(&x, 1, 1);
    ib::assert_eq(x, 0x01010101U);
}

IB_TEST(drop_in_place)
{
    auto cnt = Cnt{};

    usize buf[1];
    auto t = ptr::cast<RefCnt>(buf);
    ptr::write(t, RefCnt{cnt});
    ib::assert_eq(cnt, Cnt{2, 1});
    ptr::drop_in_place(t);
    ib::assert_eq(cnt, Cnt{2, 2});
}

IB_TEST(copy)
{
    i32 v[] = {1, 1, 2, 2};
    ptr::copy(v, v + 2, 2);
    ib::assert_eq(v[0], 1);
    ib::assert_eq(v[1], 1);
    ib::assert_eq(v[2], 1);
    ib::assert_eq(v[3], 1);
}

IB_TEST(copy_nonoverlapping)
{
    i32 v[] = {1, 1, 2, 2};
    ptr::copy_nonoverlapping(v, v + 2, 2);
    ib::assert_eq(v[0], 1);
    ib::assert_eq(v[1], 1);
    ib::assert_eq(v[2], 1);
    ib::assert_eq(v[3], 1);
}

IB_TEST(shift_elements_left)
{
    i32 v[] = {0, 1, 2, 3, 4};
    ptr::shift_elements_left(v + 1, 4, 1);
    ib::assert_eq(v[0], 1);
    ib::assert_eq(v[1], 2);
    ib::assert_eq(v[2], 3);
    ib::assert_eq(v[3], 4);
    ib::assert_eq(v[4], 4);
}

IB_TEST(shift_elements_right)
{
    i32 v[] = {0, 1, 2, 3, 4};
    ptr::shift_elements_right(v, 4, 1);
    ib::assert_eq(v[0], 0);
    ib::assert_eq(v[1], 0);
    ib::assert_eq(v[2], 1);
    ib::assert_eq(v[3], 2);
    ib::assert_eq(v[4], 3);
}

}  // namespace ib::ptr::test
