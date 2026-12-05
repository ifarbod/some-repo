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
    a.deallocate(new_ptr, Layout{}.array<u64>(16));
}

}  // namespace ib::alloc::test
