// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"

namespace ib::boxed::test
{

IB_TEST(obj)
{
    auto b1 = box(42);
    ib::assert_eq(*b1, 42);

    auto b2 = box(43);
    ib::assert_eq(*b2, 43);

    mem::swap(b1, b2);
    ib::assert_eq(*b1, 43);
    ib::assert_eq(*b2, 42);
}

IB_TEST(fun)
{
    auto f1 = [](i32 x) { return 10 * x; };

    auto b1 = Box<i32(i32)>::new_(f1);
    ib::assert_eq(b1(1), 10);

    auto b2 = mem::move(b1);
    ib::assert_eq(b2(2), 20);
}

}  // namespace ib::boxed::test
