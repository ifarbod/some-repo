// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/ffi/cstr.hpp"

namespace ib::ffi
{

auto CStr::to_str() const -> Str
{
    const auto n = m_inn ? __builtin_strlen(m_inn) : 0;
    return Str{m_inn, n};
}

auto CStr::to_string() const -> String
{
    const auto s = this->to_str();
    return String::from(s);
}

auto CString::from(CStr s) -> CString
{
    auto res = CString{};
    res.push_str(s.to_str());
    return res;
}

auto CString::from_str(Str s) -> CString
{
    auto res = CString{};
    res.push_str(s);
    return res;
}

auto CString::as_ptr() const -> const char* IB_NULLABLE
{
    const auto p = m_buf.as_ptr();
    return ptr::cast<const char>(p);
}

void CString::push_str(Str s)
{
    if (s.m_len == 0)
    {
        return;
    }

    if (!m_buf.is_empty())
    {
        m_buf.pop();
    }

    m_buf.extend_from_slice({s.m_ptr, s.m_len});
    m_buf.push(0);
}

auto CString::into_string() && -> String
{
    // remove the trailing null character if exists
    if (!m_buf.is_empty())
    {
        m_buf.pop();
    }

    auto& u8_buf = *ptr::cast<Vec<u8>>(&m_buf);
    return String::from_utf8(mem::move(u8_buf));
}

}  // namespace ib::ffi
