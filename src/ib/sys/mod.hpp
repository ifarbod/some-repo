// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"
#include "ib/macros.hpp"

namespace ib::sys
{

namespace posix
{
}
namespace windows
{
}

#if !OS(WINDOWS)
using namespace posix;
#endif

#if OS(WINDOWS)
using namespace windows;
#endif

}  // namespace ib::sys
