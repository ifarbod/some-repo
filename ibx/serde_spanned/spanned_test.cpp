// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/serde_spanned/tests/test.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/collections.hpp"
#include "ib/serde/json.hpp"
#include "ib/test/test.hpp"
#include "serde_spanned.hpp"

namespace ib::serde_spanned::test
{

IB_TEST(operators)
{
    struct Foo
    {
        Spanned<bool> bar;
        Spanned<String> baz;
    };
    const auto f = Foo{{{0, 4}, true}, {{5, 7}, String::from("yes")}};
    const auto g = Foo{{{5, 7}, true}, {{0, 4}, String::from("yes")}};

    ib::assert_eq(f.bar.span().m_start, 0U);
    ib::assert_eq(f.bar.span().m_end, 4U);
    ib::assert_eq(g.baz.span().m_start, 0U);
    ib::assert_eq(g.baz.span().m_end, 4U);

    // the span is not a part of the value
    ib::assert_eq(f.bar, g.bar);
    ib::assert_eq(f.baz, g.baz);
    ib::assert_eq(f.bar.cmp(g.bar), 0);
    ib::assert_eq(f.baz.cmp(g.baz), 0);
    ib::assert_(Spanned<i32>({9, 10}, 1) < Spanned<i32>({0, 1}, 2), "wrong order");
}

IB_TEST(access)
{
    auto x = Spanned<String>{{1, 3}, String::from("a")};
    x->push_str("b");
    ib::assert_eq(x.get_ref(), "ab");
    ib::assert_eq(x.clone().span().m_end, 3U);
    ib::assert_eq(string::format("{}", x), "ab");
    ib::assert_eq(serde::json::to_string(x), "\"ab\"");
    ib::assert_eq(mem::move(x).into_inner(), "ab");
}

IB_TEST(borrow)
{
    auto m = collections::BTreeMap<Spanned<String>, i32>{};
    m.insert(Spanned<String>{{4, 5}, String::from("key")}, 1);
    ib::assert_eq(m.get("key"), Option{1});

    auto n = collections::IndexMap<Spanned<String>, i32>{};
    n.insert(Spanned<String>{{4, 5}, String::from("key")}, 1);
    ib::assert_eq(n.get("key"), Option{1});
}

}  // namespace ib::serde_spanned::test
