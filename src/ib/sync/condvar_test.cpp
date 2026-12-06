// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "ib/thread.hpp"
#include "ib/sync/condvar.hpp"

namespace ib::sync::test
{

IB_TEST(condvar_notify_one)
{
    auto mtx = Mutex{};
    auto cv = Condvar{};
    auto ready = false;

    {
        auto scope = thread::Scope{};
        scope.spawn(
            [&]()
            {
                auto lock = mtx.lock();
                while (!ready)
                {
                    cv.wait(lock);
                }
            });

        thread::sleep_ms(5);

        {
            auto lock = mtx.lock();
            ready = true;
            cv.notify_one();
        }
    }

    thread::sleep_ms(5);
}

IB_TEST(condvar_notify_all)
{
    static constexpr auto THREAD_CNT = 3U;
    auto mtx = Mutex{};
    auto cv = Condvar{};
    auto ready = false;
    auto finished = 0U;

    {
        auto scope = thread::Scope{};
        for (auto i = 0U; i < THREAD_CNT; ++i)
        {
            scope.spawn(
                [&]()
                {
                    auto lock = mtx.lock();
                    while (!ready)
                    {
                        cv.wait(lock);
                    }
                    ++finished;
                });
        }

        thread::sleep_ms(5);

        {
            auto lock = mtx.lock();
            ready = true;
            cv.notify_all();
        }
    }

    auto lock = mtx.lock();
    ib::assert_eq(finished, THREAD_CNT);
}

IB_TEST(condvar_wait_timeout)
{
    auto mtx = Mutex{};
    auto cv = Condvar{};
    auto ready = false;

    {
        auto lock = mtx.lock();
        auto result = cv.wait_timeout(lock, time::Duration::from_millis(10));
        ib::assert_eq(result, false);
    }

    auto scope = thread::Scope{};
    scope.spawn(
        [&]()
        {
            auto lock = mtx.lock();
            while (!ready)
            {
                auto result = cv.wait_timeout(lock, time::Duration::from_millis(100));
                if (!result)
                {
                    return;
                }
            }
        });

    thread::sleep_ms(5);

    {
        auto lock = mtx.lock();
        ready = true;
        cv.notify_one();
    }
}

IB_TEST(condvar_wait_while)
{
    auto mtx = Mutex{};
    auto cv = Condvar{};
    auto count = 0U;

    auto scope = thread::Scope{};

    scope.spawn(
        [&]()
        {
            auto lock = mtx.lock();
            cv.wait_while(lock, [&]() { return count < 5U; });
            ib::assert_eq(count, 5U);
        });

    thread::sleep_ms(5);

    {
        auto lock = mtx.lock();
        for (auto i = 0U; i < 5U; ++i)
        {
            ++count;
            cv.notify_one();
            thread::sleep_ms(2);
        }
    }
}

IB_TEST(condvar_producer_consumer)
{
    static constexpr auto CNT = 10U;
    auto mtx = Mutex{};
    auto cv = Condvar{};

    auto vec = Vec<i32>::with_capacity(CNT);
    auto produced = 0U;
    auto consumed = 0U;

    {
        auto scope = thread::Scope{};
        scope.spawn(
            [&]()
            {
                for (auto i = 0; i < static_cast<i32>(CNT); ++i)
                {
                    auto lock = mtx.lock();
                    cv.wait_while(lock, [&]() { return vec.len() >= 5U; });
                    vec.push(i);
                    ++produced;
                    cv.notify_one();
                }
            });

        scope.spawn(
            [&]()
            {
                for (auto i = 0; i < static_cast<i32>(CNT); ++i)
                {
                    auto lock = mtx.lock();
                    cv.wait_while(lock, [&]() { return vec.is_empty(); });
                    vec.remove(0);
                    ++consumed;
                    cv.notify_one();
                }
            });
    }

    ib::assert_eq(vec.is_empty(), true);
    ib::assert_eq(produced, CNT);
    ib::assert_eq(consumed, CNT);
}

}  // namespace ib::sync::test
