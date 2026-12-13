// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/trait.hpp"

// windows.h defines min/max as macros: keep them for the includer, but get
// them out of the way while declaring our own overloads
#pragma push_macro("min")
#pragma push_macro("max")
#undef min
#undef max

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

#pragma pop_macro("max")
#pragma pop_macro("min")
