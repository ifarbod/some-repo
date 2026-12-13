// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/io/mod.hpp"

#include "ib/sys/io.hpp"

namespace ib::io
{

auto last_os_error() -> Error
{
    const auto os_err = sys::os_error();
    const auto io_err = sys::io_error(os_err);
    return io_err;
}

}  // namespace ib::io
