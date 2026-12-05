// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::io
{

template <trait::tv_copy_ T>
auto bytes_of(const T& val) -> Slice<const u8>
{
    const auto p = ptr::cast<const u8>(&val);
    const auto n = sizeof(val);
    return Slice{p, n};
}

template <trait::tv_copy_ T>
auto bytes_of_mut(T& val) -> Slice<u8>
{
    const auto p = ptr::cast<u8>(&val);
    const auto n = sizeof(val);
    return Slice{p, n};
}

template <trait::tv_copy_ T>
auto cast_bytes(Slice<const T> v) -> Slice<const u8>
{
    const auto p = ptr::cast<const u8>(v.m_ptr);
    const auto n = v.m_len * sizeof(T);
    return Slice{p, n};
}

template <trait::tv_copy_ T>
auto cast_bytes_mut(Slice<T> v) -> Slice<u8>
{
    const auto p = ptr::cast<u8>(v.m_ptr);
    const auto n = v.m_len * sizeof(T);
    return Slice{p, n};
}

}  // namespace ib::io
