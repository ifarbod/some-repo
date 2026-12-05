// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/core/variant.hpp"

#include "ib/test/test.hpp"

namespace ib::variant::test
{

IB_TEST(variant_basic)
{
    const auto a = Variant<i32, f32>{2};
    ib::assert_eq(a.is<i32>(), true);
    ib::assert_eq(a.as<i32>(), Option{2});
    ib::assert_eq(a.as<f32>(), Option<f32>{});

    const auto b = Variant<i32, f32>{3.0f};
    ib::assert_eq(b.is<f32>(), true);
    ib::assert_eq(b.as<i32>(), Option<i32>{});
    ib::assert_eq(b.as<f32>(), Option{3.0f});
}

IB_TEST(variant_move)
{
    auto a = Variant<i32, f32>{2};
    auto b = mem::move(a);
    ib::assert_eq(b.as<i32>(), Option{2});
}

// Variant::fmt
IB_TEST(variant_fmt)
{
    auto a = Variant<i32, f32>{2};
    ib::assert_eq(string::format("{}", a), "2");

    auto b = Variant<i32, bool>{false};
    ib::assert_eq(string::format("{}", b), "false");
}

}  // namespace ib::variant::test
