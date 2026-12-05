// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc/string.hpp"

namespace ib::ffi
{

struct WStr
{
    const wchar_t* m_ptr;
    usize m_len;

public:
    auto to_string() const -> String;
};

struct WCStr
{
    const wchar_t* m_inn;

public:
    WCStr(const wchar_t* p) : m_inn{p} {}

public:
    auto to_string() const -> String;
};

class WCString
{
    Vec<wchar_t> m_buf;

public:
    static auto from_str(Str s) -> WCString;

public:
    auto as_ptr() const -> const wchar_t*;

    void push(char32_t c);
    void push_str(Str s);

    auto into_string() const -> String;
};

}  // namespace ib::ffi
