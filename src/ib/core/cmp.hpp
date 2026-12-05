// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/trait.hpp"

#ifdef min
#undef min
#endif

#ifdef max
#undef max
#endif

namespace ib::cmp
{

template <typename T>
constexpr auto min(T a, trait::arg_t<T> b) -> T
{
    return a < b ? a : b;
}

template <typename T>
constexpr auto max(T a, trait::arg_t<T> b) -> T
{
    return a > b ? a : b;
}

}  // namespace ib::cmp
