// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/ffi/cstr.hpp"
#include "ib/macros.hpp"

#if OS(WINDOWS)
#include "ib/ffi/wstr.hpp"
#endif

namespace ib::ffi
{

#if OS(WINDOWS)
using OsStr = WCStr;
using OsString = WCString;
#else
using OsStr = CStr;
using OsString = CString;
#endif

}  // namespace ib::ffi
