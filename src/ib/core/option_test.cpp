// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "ib/core/option.hpp"

namespace ib::option::test
{

IB_TEST(basic)
{
    const auto none = Option<i32>{};
    ib::assert_eq(none.is_none(), true);
    ib::assert_eq(none.is_some(), false);

    const auto some = Option{10};
    ib::assert_eq(some.is_some(), true);
    ib::assert_eq(some.is_none(), false);
    ib::assert_eq(*some, 10);
}

IB_TEST(ref)
{
    auto val = 0;
    auto ref = Option<const i32&>{val};
    auto mut_ref = Option<i32&>{val};

    ib::assert_eq(ref.is_some(), true);
    ib::assert_eq(*ref, 0);

    ib::assert_eq(mut_ref.is_some(), true);
    ib::assert_eq(*mut_ref, 0);
}

IB_TEST(copy_ctor)
{
    const auto none = Option<i32>{};
    const auto some = Option{10};
    ib::assert_eq(auto{none}, None{});
    ib::assert_eq(auto{some}, Option{10});
}

IB_TEST(copy_assign)
{
    const auto none = Option<i32>{};
    const auto some = Option{10};

    auto x = Option<i32>{};
    x = none;
    ib::assert_eq(x.is_none(), true);

    x = some;
    ib::assert_eq(x.is_some(), true);
    ib::assert_eq(*x, 10);
}

IB_TEST(move_ctor)
{
    auto a = Option<String>{};
    auto b = Option{String::from("hello")};

    ib::assert_eq(mem::move(a), None{});
    ib::assert_eq(mem::move(b), Option{"hello"});
}

IB_TEST(move_assign)
{
    auto a = Option<String>{};
    auto b = Option{String::from("hello")};

    auto x = Option<String>{};
    ib::assert_eq(x.is_none(), true);

    x = mem::move(a);
    ib::assert_eq(x, None{});
    ib::assert_eq(x.is_none(), true);

    x = mem::move(b);
    ib::assert_eq(x, Option{"hello"});
    ib::assert_eq(x.is_some(), true);
    ib::assert_eq(*x, "hello");

    auto y = Option{String::from("world")};
    ib::assert_eq(*y, "world");

    y = mem::move(x);
    ib::assert_eq(y.is_some(), true);
    ib::assert_eq(*y, "hello");
}

IB_TEST(eq)
{
    ib::assert_eq(Option{1}, Option{1});
    ib::assert_ne(Option{1}, None{});
    ib::assert_ne(Option{1}, Option{2});
}

IB_TEST(unwrap)
{
    ib::assert_eq(Option{10}.unwrap(), 10);
    ib::assert_eq(Option{10}.unwrap_or(5), 10);
}

IB_TEST(and_or)
{
    ib::assert_eq(Option<i32>{} & Option{1}, None{});
    ib::assert_eq(Option{10} & Option{1}, Option{1});

    ib::assert_eq(Option<i32>{} | Option{1}, Option{1});
    ib::assert_eq(Option{10} | Option{1}, Option{10});
}

IB_TEST(unwrap_or_else)
{
    auto make_opt = [] { return 1; };
    ib::assert_eq(Option{10}.unwrap_or_else(make_opt), 10);
}

IB_TEST(and_then)
{
    auto add1 = [](auto x) { return Option{x + 1}; };

    ib::assert_eq(Option{10}.and_then(add1), Option{11});
    ib::assert_eq(Option<i32>{}.and_then(add1), None{});
}

IB_TEST(or_else)
{
    auto make_opt = [] { return Option{1}; };

    ib::assert_eq(Option<i32>{}.or_else(make_opt), Option{1});
    ib::assert_eq(Option{10}.or_else(make_opt), Option{10});
}

IB_TEST(map)
{
    auto add1 = [](auto x) { return x + 1; };

    ib::assert_eq(Option<i32>{}.map(add1), None{});
    ib::assert_eq(Option{10}.map(add1), Option{11});
}

IB_TEST(map_or)
{
    auto add1 = [](auto x) { return x + 1; };

    ib::assert_eq(Option<i32>{}.map_or(5, add1), 5);
    ib::assert_eq(Option{10}.map_or(5, add1), 11);
}

}  // namespace ib::option::test
