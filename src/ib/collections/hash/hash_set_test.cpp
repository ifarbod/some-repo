// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/collections/hash.hpp"
#include "ib/test/test.hpp"

namespace ib::collections::hash::test
{

IB_TEST(set_contains)
{
    auto t = HashSet<i32>{};
    ib::assert_eq(t.contains(1), false);

    t.insert(1);
    ib::assert_eq(t.contains(1), true);
    ib::assert_eq(t.contains(2), false);

    t.insert(2);
    t.insert(3);
    ib::assert_eq(t.contains(1), true);
    ib::assert_eq(t.contains(2), true);
    ib::assert_eq(t.contains(3), true);
    ib::assert_eq(t.contains(4), false);
}

IB_TEST(set_insert)
{
    auto t = HashSet<i32>{};

    // First insert should return true (newly inserted)
    ib::assert_eq(t.insert(1), true);
    ib::assert_eq(t.len(), 1U);
    ib::assert_eq(t.contains(1), true);

    // Second insert of same value should return false (already exists)
    ib::assert_eq(t.insert(1), false);
    ib::assert_eq(t.len(), 1U);  // Length unchanged

    // Insert new values
    ib::assert_eq(t.insert(2), true);
    ib::assert_eq(t.insert(3), true);
    ib::assert_eq(t.len(), 3U);

    // Verify all values present
    ib::assert_eq(t.contains(1), true);
    ib::assert_eq(t.contains(2), true);
    ib::assert_eq(t.contains(3), true);
}

IB_TEST(set_remove)
{
    auto t = HashSet<i32>{};

    // Remove from empty set
    ib::assert_eq(t.remove(1), false);

    // Add some values
    for (auto i = 0; i < 3; ++i)
    {
        t.insert(i);
    }
    ib::assert_eq(t.len(), 3U);

    // Remove existing values
    ib::assert_eq(t.remove(0), true);
    ib::assert_eq(t.contains(0), false);
    ib::assert_eq(t.len(), 2U);

    ib::assert_eq(t.remove(1), true);
    ib::assert_eq(t.contains(1), false);
    ib::assert_eq(t.len(), 1U);

    ib::assert_eq(t.remove(2), true);
    ib::assert_eq(t.contains(2), false);
    ib::assert_eq(t.len(), 0U);

    // Remove already removed value
    ib::assert_eq(t.remove(2), false);
}

IB_TEST(set_clear)
{
    auto t = HashSet<i32>{};

    for (auto i = 0; i < 100; ++i)
    {
        t.insert(i);
    }
    ib::assert_eq(t.len(), 100U);

    t.clear();
    ib::assert_eq(t.len(), 0U);

    // Verify all values gone
    for (auto i = 0; i < 100; ++i)
    {
        ib::assert_eq(t.contains(i), false);
    }

    // Can insert again after clear
    t.insert(42);
    ib::assert_eq(t.contains(42), true);
    ib::assert_eq(t.len(), 1U);
}

IB_TEST(set_with_capacity)
{
    auto t = HashSet<i32>::with_capacity(50);
    ib::assert_eq(t.len(), 0U);
    ib::assert_ge(t.capacity(), 50U);

    for (auto i = 0; i < 100; ++i)
    {
        t.insert(i);
    }
    ib::assert_eq(t.len(), 100U);
}

IB_TEST(set_reserve)
{
    auto t = HashSet<i32>{};
    ib::assert_eq(t.capacity(), 0U);

    t.reserve(100);
    ib::assert_ge(t.capacity(), 100U);

    // Should not reallocate when inserting within capacity
    auto cap_before = t.capacity();
    for (auto i = 0; i < 50; ++i)
    {
        t.insert(i);
    }
    ib::assert_eq(t.capacity(), cap_before);
}

IB_TEST(set_duplicate_inserts)
{
    auto t = HashSet<i32>{};

    // Insert same value multiple times
    for (auto i = 0; i < 10; ++i)
    {
        auto result = t.insert(42);
        if (i == 0)
        {
            ib::assert_eq(result, true);  // First insert
        }
        else
        {
            ib::assert_eq(result, false);  // Subsequent inserts
        }
    }

    ib::assert_eq(t.len(), 1U);
    ib::assert_eq(t.contains(42), true);
}

}  // namespace ib::collections::hash::test
