// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#define IB_TYPES_DEFINED 1

using i8 = signed char;
using i16 = short;
using i32 = int;
using i64 = long long;

using u8 = unsigned char;
using u16 = unsigned short;
using u32 = unsigned int;
using u64 = unsigned long long;

using usize = decltype(sizeof(void*));
using isize = decltype(static_cast<char*>(nullptr) - static_cast<char*>(nullptr));

using f32 = float;
using f64 = double;
