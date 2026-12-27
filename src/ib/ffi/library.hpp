// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

namespace ib::ffi
{

struct IB_GSL_POINTER Func
{
    void (* IB_NULLABLE m_func)();

public:
    template <typename F>
    operator F() const
    {
        return reinterpret_cast<F>(m_func);
    }
};

class IB_GSL_OWNER Library
{
    using Symbol = void (*)();
    void* IB_NULLABLE m_handle{nullptr};

public:
    Library();
    ~Library();
    Library(Library&& other);
    Library& operator=(Library&& other);

    static auto load(Str path) -> Option<Library>;

public:
    auto func(Str name) const -> Func;
};

}  // namespace ib::ffi
