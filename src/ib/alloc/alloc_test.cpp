// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"

namespace ib::alloc::test
{

IB_TEST(global_alloc_dealloc)
{
    auto a = alloc::Global{};

    const auto layout = Layout::array<u64>(16);

    auto* ptr = a.allocate(layout);
    ib::assert_ne(ptr, nullptr);

    a.deallocate(ptr, layout);
}

IB_TEST(global_grow)
{
    auto a = alloc::Global{};

    const auto layout = Layout::array<u64>(16);
    auto* ptr = a.allocate(layout);
    ib::assert_ne(ptr, nullptr);

    auto* new_ptr = a.grow(ptr, layout, Layout::array<u64>(32));
    ib::assert_ne(new_ptr, nullptr);
    a.deallocate(new_ptr, Layout::array<u64>(32));
}

IB_TEST(global_shrink)
{
    auto a = alloc::Global{};

    const auto layout = Layout::array<u64>(32);
    auto* ptr = a.allocate(layout);
    ib::assert_ne(ptr, nullptr);

    auto* new_ptr = a.shrink(ptr, layout, Layout::array<u64>(16));
    ib::assert_ne(new_ptr, nullptr);
    a.deallocate(new_ptr, Layout::array<u64>(16));
}

// MARK: the hook

// The sizes of the blocks a hook was told about, in order. A hook must not allocate, so there is room for a
// fixed number of them.
struct HookLog
{
    static constexpr usize CAPACITY = 16;

    usize allocated[CAPACITY] = {};
    usize allocated_len = 0;
    usize deallocated[CAPACITY] = {};
    usize deallocated_len = 0;
};

// the log of the calling thread while it watches: what other threads allocate is not its business
static auto hook_log() -> HookLog*&
{
    static thread_local HookLog* log = nullptr;
    return log;
}

// Logs what the system allocator does for the calling thread, for as long as it lives.
class HookWatch
{
    HookLog m_log;
    Hook m_hook;
    const Hook* m_prev;

public:
    HookWatch()
        : m_hook{
              .on_allocate =
                  [](void*, Layout layout)
              {
                  if (auto* const log = hook_log(); log != nullptr && log->allocated_len < HookLog::CAPACITY)
                  {
                      log->allocated[log->allocated_len] = layout.size;
                      log->allocated_len += 1;
                  }
              },
              .on_deallocate =
                  [](void*, Layout layout)
              {
                  if (auto* const log = hook_log(); log != nullptr && log->deallocated_len < HookLog::CAPACITY)
                  {
                      log->deallocated[log->deallocated_len] = layout.size;
                      log->deallocated_len += 1;
                  }
              },
          }
    {
        hook_log() = &m_log;
        m_prev = alloc::set_hook(&m_hook);
    }

    ~HookWatch()
    {
        alloc::set_hook(m_prev);
        hook_log() = nullptr;
    }

    HookWatch(const HookWatch&) = IB_DECL_DELETE("the hook points at this");
    HookWatch& operator=(const HookWatch&) = IB_DECL_DELETE("the hook points at this");

public:
    auto allocated() const -> Slice<const usize>
    {
        return Slice<const usize>{m_log.allocated}[{0, m_log.allocated_len}];
    }

    auto deallocated() const -> Slice<const usize>
    {
        return Slice<const usize>{m_log.deallocated}[{0, m_log.deallocated_len}];
    }
};

IB_TEST(hook_is_told_about_a_block_that_comes_and_goes)
{
    auto a = alloc::Global{};
    const auto layout = Layout::array<u64>(16);

    const auto watch = HookWatch{};
    auto* ptr = a.allocate(layout);
    ib::assert_ne(ptr, nullptr);

    const usize one_block[] = {128};
    ib::assert_eq(watch.allocated(), Slice<const usize>{one_block});
    ib::assert_eq(watch.deallocated().len(), 0U);

    a.deallocate(ptr, layout);
    ib::assert_eq(watch.allocated(), Slice<const usize>{one_block});
    ib::assert_eq(watch.deallocated(), Slice<const usize>{one_block});
}

IB_TEST(hook_is_told_about_a_zeroed_block)
{
    auto a = alloc::Global{};
    const auto layout = Layout::array<u32>(5);

    const auto watch = HookWatch{};
    auto* ptr = a.allocate_zeroed(layout);
    ib::assert_ne(ptr, nullptr);
    a.deallocate(ptr, layout);

    const usize one_block[] = {20};
    ib::assert_eq(watch.allocated(), Slice<const usize>{one_block});
    ib::assert_eq(watch.deallocated(), Slice<const usize>{one_block});
}

IB_TEST(hook_takes_a_grow_for_a_block_that_goes_and_one_that_comes)
{
    auto a = alloc::Global{};
    const auto small = Layout::array<u64>(16);
    const auto large = Layout::array<u64>(32);
    auto* ptr = a.allocate(small);
    ib::assert_ne(ptr, nullptr);

    {
        const auto watch = HookWatch{};
        ptr = a.grow(ptr, small, large);
        ib::assert_ne(ptr, nullptr);

        const usize went[] = {128};
        const usize came[] = {256};
        ib::assert_eq(watch.deallocated(), Slice<const usize>{went});
        ib::assert_eq(watch.allocated(), Slice<const usize>{came});
    }
    {
        const auto watch = HookWatch{};
        ptr = a.shrink(ptr, large, small);
        ib::assert_ne(ptr, nullptr);

        const usize went[] = {256};
        const usize came[] = {128};
        ib::assert_eq(watch.deallocated(), Slice<const usize>{went});
        ib::assert_eq(watch.allocated(), Slice<const usize>{came});
    }
    a.deallocate(ptr, small);
}

IB_TEST(hook_takes_a_grow_from_nothing_for_an_allocation_and_a_shrink_to_nothing_for_a_deallocation)
{
    auto a = alloc::Global{};
    const auto layout = Layout::array<u64>(4);

    const auto watch = HookWatch{};
    auto* ptr = a.grow(nullptr, Layout::array<u64>(0), layout);
    ib::assert_ne(ptr, nullptr);

    const usize one_block[] = {32};
    ib::assert_eq(watch.allocated(), Slice<const usize>{one_block});
    ib::assert_eq(watch.deallocated().len(), 0U);

    ib::assert_eq(a.shrink(ptr, layout, Layout::array<u64>(0)), nullptr);
    ib::assert_eq(watch.allocated(), Slice<const usize>{one_block});
    ib::assert_eq(watch.deallocated(), Slice<const usize>{one_block});
}

IB_TEST(hook_is_not_told_about_what_did_not_happen)
{
    auto a = alloc::Global{};
    const auto layout = Layout::array<u64>(16);
    auto* ptr = a.allocate(layout);
    ib::assert_ne(ptr, nullptr);

    {
        const auto watch = HookWatch{};

        // nothing is allocated for no bytes, and nothing is given back that was never handed out
        ib::assert_eq(a.allocate(Layout::array<u64>(0)), nullptr);
        ib::assert_eq(a.allocate_zeroed(Layout::array<u64>(0)), nullptr);
        a.deallocate(nullptr, layout);

        // a block that is large enough is not grown, and one that is small enough is not shrunk
        ib::assert_eq(a.grow(ptr, layout, Layout::array<u64>(8)), ptr);
        ib::assert_eq(a.grow(ptr, layout, layout), ptr);
        ib::assert_eq(a.shrink(ptr, layout, Layout::array<u64>(32)), ptr);
        ib::assert_eq(a.shrink(ptr, layout, layout), ptr);

        ib::assert_eq(watch.allocated().len(), 0U);
        ib::assert_eq(watch.deallocated().len(), 0U);
    }
    a.deallocate(ptr, layout);
}

IB_TEST(hook_is_told_what_the_containers_allocate)
{
    const auto watch = HookWatch{};
    {
        auto v = Vec<u64>::with_capacity(8);
        v.push(1);
        ib::assert_eq(v.len(), 1U);

        auto s = String::from("0123456789");
        ib::assert_eq(s.len(), 10U);

        // the object of a box comes from `new`, which is not the system allocator
        const auto b = Box<u32>::new_(7U);
        ib::assert_eq(*b, 7U);
    }

    // the buffers of the vector and of the string, and both went again
    ib::assert_eq(watch.allocated().len(), 2U);
    ib::assert_eq(watch.allocated()[0], 64U);
    ib::assert_ge(watch.allocated()[1], 10U);
    ib::assert_eq(watch.deallocated().len(), 2U);
    ib::assert_eq(watch.deallocated()[0], watch.allocated()[1]);
    ib::assert_eq(watch.deallocated()[1], 64U);
}

IB_TEST(set_hook_returns_the_hook_it_replaces)
{
    const auto first = Hook{};
    const auto second = Hook{};

    const auto* const before = alloc::set_hook(&first);
    ib::assert_eq(alloc::set_hook(&second), &first);
    ib::assert_eq(alloc::set_hook(nullptr), &second);
    ib::assert_eq(alloc::set_hook(before), nullptr);

    // A hook without functions is set like any other and does nothing. And with no hook set, nothing is called:
    // the allocations of this test went through both states.
    auto a = alloc::Global{};
    static_cast<void>(alloc::set_hook(&first));
    auto* ptr = a.allocate(Layout::array<u64>(2));
    ib::assert_ne(ptr, nullptr);
    a.deallocate(ptr, Layout::array<u64>(2));
    ib::assert_eq(alloc::set_hook(before), &first);
}

}  // namespace ib::alloc::test
