// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "ib/thread.hpp"
#include "ib/sync/mpmc.hpp"
#include "ib/io.hpp"

namespace ib::sync::mpmc::test
{

IB_TEST(s1r1)
{
    static const auto CNT = 100U;
    auto chan = Channel<u32>::with_capacity(16);

    auto recv_cnt = 0U;
    auto recv_sum = 0U;
    auto sender = [&]()
    {
        for (auto i = 0U; i < CNT; ++i)
        {
            ib::assert_eq(chan.send(i), Option<u32>{});
        }
    };

    auto receiver = [&]()
    {
        for (auto i = 0U; i < CNT; ++i)
        {
            auto val = chan.recv();
            ib::assert_eq(val, Option{i});
            recv_cnt += 1;
            recv_sum += *val;
        }
    };

    {
        auto scope = thread::Scope{};
        scope.spawn([&]() { sender(); });
        scope.spawn([&]() { receiver(); });
    }

    ib::assert_eq(recv_cnt, CNT);
    ib::assert_eq(recv_sum, CNT * (CNT - 1) / 2);
}

IB_TEST(s1r1_try)
{
    auto chan = Channel<u32>::with_capacity(16);

    // try_recv returns empty when channel is empty
    {
        auto val = chan.try_recv();
        ib::assert_eq(val, Option<u32>{});
    }

    // try_recv returns value when available
    {
        ib::assert_eq(chan.send(7), Option<u32>{});
        auto val = chan.try_recv();
        ib::assert_eq(val, Option{7U});
    }

    // try_recv returns empty after drain
    {
        auto val = chan.try_recv();
        ib::assert_eq(val, Option<u32>{});
    }
}

IB_TEST(s2r1)
{
    static const auto CNT = 50;
    auto chan = Channel<i32>::with_capacity(16);

    auto recv_cnt = 0U;
    auto recv_sum = 0;
    auto sender = [&](i32 k)
    {
        for (auto i = 0; i < CNT; ++i)
        {
            ib::assert_eq(chan.send(k * i), Option<i32>{});
        }
    };

    auto receiver = [&]()
    {
        for (auto i = 0; i < 2 * CNT; ++i)
        {
            auto val = chan.recv();
            ib::assert_eq(val.is_some(), true);
            recv_cnt += 1;
            recv_sum += *val;
        }
    };

    {
        auto scope = thread::Scope{};
        scope.spawn([&]() { sender(+1); });
        scope.spawn([&]() { sender(-1); });
        scope.spawn([&]() { receiver(); });
    }

    ib::assert_eq(recv_cnt, 2 * u32{CNT});
    ib::assert_eq(recv_sum, 0);
}

IB_TEST(s1r2)
{
    static constexpr auto CNT = 50U;
    auto chan = Channel<u32>::with_capacity(16);

    auto recv_cnt = Atomic{0U};
    auto recv_sum = Atomic{0U};
    auto sender = [&]()
    {
        for (auto i = 0U; i < 2 * CNT; ++i)
        {
            ib::assert_eq(chan.send(1U), Option<u32>{});
        }
    };

    auto receiver = [&](u32 limit)
    {
        for (auto i = 0U; i < limit; ++i)
        {
            auto val = chan.recv().unwrap();
            recv_sum.fetch_add(val);
            recv_cnt.fetch_add(1);
        }
    };

    {
        auto scope = thread::Scope{};
        scope.spawn([&]() { receiver(CNT); });
        scope.spawn([&]() { receiver(CNT); });
        scope.spawn([&]() { sender(); });
    }

    ib::assert_eq(recv_cnt.load(), 2 * CNT);
    ib::assert_eq(recv_sum.load(), 2 * CNT);
}

IB_TEST(s2r2)
{
    static const auto CNT = 50;
    auto chan = Channel<i32>::with_capacity(16);

    auto recv_cnt = Atomic{0U};
    auto recv_sum = Atomic{0};
    auto sender = [&](i32 k)
    {
        for (auto i = 0; i < CNT; ++i)
        {
            ib::assert_eq(chan.send(k * i), Option<i32>{});
        }
    };

    auto receiver = [&]()
    {
        for (auto i = 0; i < CNT; ++i)
        {
            auto val = chan.recv();
            ib::assert_eq(val.is_some(), true);
            recv_cnt.fetch_add(1);
            recv_sum.fetch_add(*val);
        }
    };

    {
        auto scope = thread::Scope{};
        scope.spawn([&]() { sender(+1); });
        scope.spawn([&]() { sender(-1); });
        scope.spawn([&]() { receiver(); });
        scope.spawn([&]() { receiver(); });
    }

    ib::assert_eq(recv_cnt.load(), 2 * u32{CNT});
    ib::assert_eq(recv_sum.load(), 0);
}

}  // namespace ib::sync::mpmc::test
