// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "ib/log.hpp"
#include "ib/thread.hpp"
#include "ib/sync/mutex.hpp"

namespace ib::sync::test
{

IB_TEST(mutex)
{
    static constexpr auto CNT = 10U;
    auto vec = Vec<usize>::with_capacity(2 * CNT);
    auto mtx = Mutex{};

    auto thread_func = [&]()
    {
        for (auto i = 0U; i < CNT; ++i)
        {
            auto lock = mtx.lock();
            const auto n = vec.len();
            vec.push(n);
            thread::sleep_ms(1);
            vec.push(n + 1);
            thread::sleep_ms(1);
        }
    };

    {
        auto scope = thread::Scope{};
        scope.spawn([&]() { thread_func(); });
        scope.spawn([&]() { thread_func(); });
    }

    for (auto i = 0U; i < vec.len(); ++i)
    {
        ib::assert_eq(vec[i], i);
    }
}

IB_TEST(mutex_try_lock)
{
    auto mtx = Mutex{};

    {
        auto guard = mtx.try_lock();
        ib::assert_eq(guard.is_some(), true);
    }

    {
        auto guard1 = mtx.try_lock();
        ib::assert_eq(guard1.is_some(), true);

        auto guard2 = mtx.try_lock();
        ib::assert_eq(guard2.is_some(), false);
    }
}

IB_TEST(reentrant_lock)
{
    static constexpr auto CNT = 10U;
    auto vec = Vec<usize>::with_capacity(4 * CNT);
    auto mtx = ReentrantLock{};

    auto push = [&]([[maybe_unused]]
                    Str name)
    {
        for (auto i = 0U; i < CNT; ++i)
        {
            auto lock1 = mtx.lock();
            const auto n = vec.len();
            vec.push(n);
            thread::sleep_ms(1);
            auto lock2 = mtx.lock();
            vec.push(n + 1);
            thread::sleep_ms(1);
        }
    };

    {
        auto scope = thread::Scope{};
        scope.spawn([&]() { push("a"); });
        scope.spawn([&]() { push("b"); });
    }

    for (auto i = 0UL; i < vec.len(); ++i)
    {
        ib::assert_eq(vec[i], i);
    }
}

}  // namespace ib::sync::test
