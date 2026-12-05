// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "ib/core/tuple.hpp"

namespace ib::tuple::test
{

IB_TEST(visit)
{
    const auto t = Tuple{1, 2.0, Str{"abc"}};
    ib::assert_eq(t.m_0, 1);
    ib::assert_eq(t.m_1, 2.0);
    ib::assert_eq(t.m_2, Str{"abc"});
}

IB_TEST(tuple_bind)
{
    auto a = 1;
    auto b = 2.0;
    auto c = Str{"abc"};
    auto t = bind(a, b, c);
    static_assert(trait::same_<decltype(t), Tuple<i32&, f64&, Str&>>);
    ib::assert_eq(t.m_0, 1);
    ib::assert_eq(t.m_1, 2.0);
    ib::assert_eq(t.m_2, Str{"abc"});
}

IB_TEST(tuple_struct)
{
    const auto t = Tuple{1, 2.0};
    auto [a, b] = t;
    ib::assert_eq(a, 1);
    ib::assert_eq(b, 2.0);
}

IB_TEST(tuple_fmt)
{
    const auto t = Tuple{1, 2, 3};
    ib::assert_eq(string::format("{}", t), "(1, 2, 3)");
}

}  // namespace ib::tuple::test
