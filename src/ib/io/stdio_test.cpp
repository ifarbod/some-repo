// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/io/stdio.hpp"
#include "ib/test/test.hpp"

namespace ib::io::test
{

IB_TEST(stdout)
{
    auto out = Stdout();
    out.write_str("  stdout test\n");
    out.flush();
}

IB_TEST(stderr)
{
    auto out = Stderr();
    out.write_str("  stderr test\n");
    out.flush();
}
}  // namespace ib::io::test
