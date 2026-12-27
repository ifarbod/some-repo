// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/sync/atomic.hpp"

namespace ib::sync
{

template <typename T>
class IB_GSL_OWNER [[nodiscard("if unused, the Arc is dropped immediately")]] Arc
{
    struct Inn
    {
        Atomic<u32> m_cnt;
        T m_val;

        auto inc_count() -> u32
        {
            const auto val = m_cnt.fetch_add(1, Ordering::Relaxed);
            return val;
        }

        auto dec_count() -> u32
        {
            const auto val = m_cnt.fetch_sub(1, Ordering::Release);
            return val;
        }
    };
    Inn* IB_NULLABLE m_ptr{nullptr};

public:
    Arc() = default;

    ~Arc()
    {
        if (m_ptr == nullptr)
        {
            return;
        }

        if (m_ptr->dec_count() == 1)
        {
            sync::fence(Ordering::Acquire);
            delete m_ptr;
        }
    }

    Arc(Arc&& other) : m_ptr{mem::take(other.m_ptr)} {}

    Arc& operator=(Arc&& other)
    {
        if (this == &other)
        {
            return *this;
        }
        mem::swap(m_ptr, other.m_ptr);
        return *this;
    }

    static auto new_(auto&&... args) -> Arc
    {
        auto res = Arc{};
        res.m_ptr = new Inn{{1}, {static_cast<decltype(args)&&>(args)...}};
        return res;
    }

    // trait: Clone
    auto clone() const -> Arc
    {
        if (m_ptr == nullptr)
        {
            return {};
        }

        m_ptr->inc_count();
        auto res = Arc{};
        res.m_ptr = m_ptr;
        return res;
    }

public:
    auto as_ptr() const IB_LIFETIMEBOUND -> const T* IB_NULLABLE { return m_ptr ? &m_ptr->m_val : nullptr; }

    // trait: Deref<const T*>
    auto operator->() const -> const T* IB_NONNULL { return &m_ptr->m_val; }

    // trait: Deref<T*>
    auto operator->() -> T* IB_NONNULL { return &m_ptr->m_val; }

    // trait: Deref<const T&>
    auto operator*() const -> const T& { return m_ptr->m_val; }

    // trait: Deref<T&>
    auto operator*() -> T& { return m_ptr->m_val; }
};

}  // namespace ib::sync

namespace ib
{
using sync::Arc;
}  // namespace ib
