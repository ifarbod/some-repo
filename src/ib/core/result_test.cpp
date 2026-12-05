// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "ib/core/result.hpp"

namespace ib::result::test
{

enum E
{
    E0,
    EA,
    EB,
};

IB_TEST(simple)
{
    using Res = result::Result<i32, E>;

    const auto ok = Res{1};
    ib::assert_eq(ok.is_ok(), true);
    ib::assert_eq(ok.is_err(), false);

    const auto err = Res{EA};
    ib::assert_eq(err.is_ok(), false);
    ib::assert_eq(err.is_err(), true);
}

IB_TEST(move)
{
    using Res = result::Result<String, E>;

    auto x = Res{String::from("hello")};
    ib::assert_eq(x.as_ok(), Option{"hello"});

    auto y = mem::move(x);
    ib::assert_eq(y.as_ok(), Option{"hello"});
}

IB_TEST(to_option)
{
    using Res = result::Result<i32, E>;

    ib::assert_eq(Res{1}.ok(), Option{1});
    ib::assert_eq(Res{1}.err(), Option<E>{});

    ib::assert_eq(Res{EA}.ok(), Option<i32>{});
    ib::assert_eq(Res{EA}.err(), Option{EA});
}

IB_TEST(unwrap)
{
    using Res = result::Result<i32, E>;

    ib::assert_eq(Res{1}.unwrap(), 1);
    ib::assert_eq(Res{1}.unwrap_or(2), 1);

    ib::assert_eq(Res{EA}.unwrap_or(2), 2);
    ib::assert_eq(Res{EA}.unwrap_err(), EA);
}

IB_TEST(and)
{
    using Res = result::Result<i32, E>;

    ib::assert_eq((Res{1} & Res{2}), Res{2});
    ib::assert_eq((Res{EA} & Res{2}), Res{EA});
}

IB_TEST(or)
{
    using Res = result::Result<i32, E>;
    ib::assert_eq((Res{1} | Res{2}), Res{1});
    ib::assert_eq((Res{EA} | Res{2}), Res{2});
}

IB_TEST(and_then)
{
    using Res = result::Result<i32, E>;

    auto add1 = [](auto x) { return Res{x + 1}; };

    ib::assert_eq(Res{10}.and_then(add1), Res{11});
    ib::assert_eq(Res{EA}.and_then(add1), Res{EA});
}

IB_TEST(or_else)
{
    using Res = result::Result<i32, E>;
    auto ret1 = [] { return Res{1}; };

    ib::assert_eq(Res{10}.or_else(ret1), Res{10});
    ib::assert_eq(Res{EA}.or_else(ret1), Res{1});
}

IB_TEST(map)
{
    using Res = result::Result<i32, E>;
    auto add1 = [](auto x) { return x + 1; };

    ib::assert_eq(Res{10}.map(add1), Res{11});
    ib::assert_eq(Res{EA}.map(add1), Res{EA});
}

IB_TEST(map_err)
{
    using Res = result::Result<i32, E>;
    auto toEB = [](auto) { return EB; };

    ib::assert_eq(Res{10}.map_err(toEB), Res{10});
    ib::assert_eq(Res{EA}.map_err(toEB), Res{EB});
}

IB_TEST(ref)
{
    using Res = result::Result<i32&, E>;

    i32 x = 10;

    {
        auto ok = Res{x};
        ib::assert_eq(ok.as_ok(), Option{10});
        ib::assert_eq(ok.as_ok(), Option{10});
        ib::assert_eq(ok.as_err(), Option<E>{});
    }

    {
        auto err = Res{EA};
        ib::assert_eq(err.as_ok(), Option<i32>{});
        ib::assert_eq(err.as_err(), Option{EA});
    }
}

}  // namespace ib::result::test
