// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc/string.hpp"

namespace ib::ffi
{

struct IB_GSL_POINTER CStr
{
    const char* m_inn;

public:
    CStr(const char* p IB_LIFETIMEBOUND) : m_inn{p} {}

public:
    auto to_str() const -> Str;
    auto to_string() const -> String;
};

class IB_GSL_OWNER CString
{
    Vec<char> m_buf;

public:
    static auto from(CStr s) -> CString;
    static auto from_str(Str s) -> CString;

public:
    auto as_ptr() const -> const char*;

    void push_str(Str s);
    auto into_string() && -> String;
};

}  // namespace ib::ffi
