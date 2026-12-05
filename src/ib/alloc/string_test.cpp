// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"

namespace ib::string::test
{

IB_TEST(property)
{
    const auto test_str = String::from("abc");
    const auto null_str = String::from("");

    ib::assert_eq(test_str.len(), 3U);
    ib::assert_eq(test_str.is_empty(), false);

    ib::assert_eq(null_str.len(), 0U);
    ib::assert_eq(null_str.is_empty(), true);
}

IB_TEST(index)
{
    const auto s = String::from("abc");

    ib::assert_eq((s[{0, $}]), "abc");
    ib::assert_eq((s[{0, 2}]), "ab");
    ib::assert_eq((s[{0, 8}]), "abc");

    ib::assert_eq((s[{1, $}]), "bc");
    ib::assert_eq((s[{1, 2}]), "b");

    ib::assert_eq((s[{8, 9}]), "");
}

IB_TEST(cmp)
{
    const auto s = String::from("abcd");
    ib::assert_eq(s, "abcd");
    ib::assert_ne(s, "abc");
}

IB_TEST(find)
{
    const auto s = String::from("abc");

    ib::assert_eq(s.find('a'), Option<usize>{0UL});
    ib::assert_eq(s.find('b'), Option<usize>{1UL});
    ib::assert_eq(s.rfind('c'), Option<usize>{2UL});
    ib::assert_eq(s.find('d'), Option<usize>{});
}

IB_TEST(rfind)
{
    const auto s = String::from("abc");

    ib::assert_eq(s.rfind('a'), Option<usize>{0UL});
    ib::assert_eq(s.rfind('b'), Option<usize>{1UL});
    ib::assert_eq(s.rfind('c'), Option<usize>{2UL});
    ib::assert_eq(s.rfind('d'), Option<usize>{});
}

IB_TEST(hash)
{
    const auto s = String::from("hello");

    auto hasher = ib::hash::DefaultHasher{};
    s.hash(hasher);
    const auto hash_value = hasher.finish();
    ib::assert_ne(hash_value, 0UL);
}

}  // namespace ib::string::test
