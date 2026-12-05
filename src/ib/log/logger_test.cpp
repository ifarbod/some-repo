// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/log.hpp"

#include "ib/test/test.hpp"

namespace ib::log::test
{

IB_TEST(log_funcs)
{
    log::global().set_level(log::Level::Trace);

    log::trace("log {}", 1);
    log::debug("log {}", 2);
    log::warn("log {}", 3);
    log::info("log {}", 4);
    log::error("log {}", 5);
    log::fatal("log {}", 6);
}

}  // namespace ib::log::test
