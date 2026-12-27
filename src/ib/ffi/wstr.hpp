// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc/string.hpp"

namespace ib::ffi
{

struct IB_GSL_POINTER WStr
{
    const wchar_t* IB_NULLABLE m_ptr;
    usize m_len;

public:
    WStr(const wchar_t* IB_NULLABLE p IB_LIFETIMEBOUND, usize len) : m_ptr{p}, m_len{len} {}

public:
    auto to_string() const -> String;
};

struct IB_GSL_POINTER WCStr
{
    const wchar_t* IB_NULLABLE m_inn;

public:
    WCStr(const wchar_t* IB_NULLABLE p IB_LIFETIMEBOUND) : m_inn{p} {}

public:
    auto to_string() const -> String;
};

class IB_GSL_OWNER WCString
{
    Vec<wchar_t> m_buf;

public:
    static auto from_str(Str s) -> WCString;

public:
    auto as_ptr() const -> const wchar_t* IB_NULLABLE;

    void push(char32_t c);
    void push_str(Str s);

    auto into_string() const -> String;
};

}  // namespace ib::ffi
