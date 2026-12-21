// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/sync/arc.hpp"
#include "ib/test/test.hpp"
#include "ib/thread.hpp"

namespace ib::sync::test
{

struct Cnter
{
    i32* m_cnt;

public:
    Cnter(i32& cnt IB_LIFETIMEBOUND) : m_cnt{&cnt} { *m_cnt += 1; }

    ~Cnter()
    {
        if (!m_cnt)
        {
            return;
        }
        *m_cnt -= 1;
    }

    Cnter(const Cnter& other) = IB_DECL_DELETE("the counter must not be copied");
    Cnter& operator=(const Cnter& other) = IB_DECL_DELETE("the counter must not be copied");
};

IB_TEST(own)
{
    auto cnt = 0;

    {
        auto ra = Arc<Cnter>::new_(cnt);
        ib::assert_eq(cnt, 1);

        auto rb = mem::move(ra);
        ib::assert_eq(cnt, 1);
    }

    ib::assert_eq(cnt, 0);
}

IB_TEST(clone)
{
    auto cnt = 0;

    {
        const auto ra = Arc<Cnter>::new_(cnt);
        ib::assert_eq(cnt, 1);

        const auto rb = ra.clone();
        ib::assert_eq(cnt, 1);
    }

    ib::assert_eq(cnt, 0);
}

IB_TEST(cross_thread)
{
    struct Shared
    {
        sync::Atomic<u32> m_sum{0};
        u32* m_observe;
        i32* m_cnt;

    public:
        Shared(u32* observe IB_LIFETIMEBOUND, i32& cnt IB_LIFETIMEBOUND) : m_observe{observe}, m_cnt{&cnt}
        {
            *m_cnt += 1;
        }

        Shared(const Shared&) = IB_DECL_DELETE("the shared state is owned by the Arc");
        auto operator=(const Shared&) -> Shared& = IB_DECL_DELETE("the shared state is owned by the Arc");

        ~Shared()
        {
            if (!m_cnt)
            {
                return;
            }
            *m_observe = m_sum.load();
            *m_cnt -= 1;
        }
    };

    constexpr auto THREADS = u32{4};
    const auto total = THREADS * (THREADS + 1) / 2;

    auto cnt = 0;
    auto observe = u32{0};

    {
        auto ra = Arc<Shared>::new_(&observe, cnt);
        ib::assert_eq(cnt, 1);

        {
            auto scope = thread::Scope{};
            for (auto i = u32{1}; i <= THREADS; ++i)
            {
                scope.spawn(
                    [&, i]()
                    {
                        auto rb = ra.clone();
                        rb->m_sum.fetch_add(i);
                    });
            }
        }  // joins all workers, dropping every clone

        ib::assert_eq(cnt, 1);  // only the original Arc remains
        ib::assert_eq(ra->m_sum.load(), total);
    }  // last drop: destroys Shared, publishing the final sum to observe

    ib::assert_eq(observe, total);
    ib::assert_eq(cnt, 0);
}

}  // namespace ib::sync::test
