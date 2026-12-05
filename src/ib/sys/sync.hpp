// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/macros.hpp"

#include "ib/sys/mod.hpp"

#if !OS(WINDOWS)
#include "ib/sys/posix/sync.hpp"
#endif

#if OS(WINDOWS)
#include "ib/sys/windows/sync.hpp"
#endif
