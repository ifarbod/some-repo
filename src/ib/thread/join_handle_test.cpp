// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/thread.hpp"

#include "ib/io.hpp"
#include "ib/test/test.hpp"

namespace ib::thread::test
{

IB_TEST(spawn)
{
    auto n1 = 0;
    auto n2 = 0;

    {
        auto scope = thread::Scope{};
        scope.spawn([&]() { n1 += 1; });
        scope.spawn([&]() { n2 += 1; });
    }

    ib::assert_eq(n1, 1);
    ib::assert_eq(n2, 1);
}

}  // namespace ib::thread::test
