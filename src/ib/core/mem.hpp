// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/trait.hpp"

namespace ib::mem
{

struct Layout
{
    usize size{0};
    usize align{1};

public:
    template <typename T>
    static auto of() -> Layout
    {
        return {.size = sizeof(T), .align = alignof(T)};
    }

    template <typename T>
    static auto for_value(const T&) -> Layout
    {
        return {.size = sizeof(T), .align = alignof(T)};
    }

    template <typename T>
    static auto array(usize n) -> Layout
    {
        return {.size = n * sizeof(T), .align = alignof(T)};
    }
};

template <typename T>
constexpr auto move(T& x IB_LIFETIMEBOUND) -> T&&
{
    return static_cast<T&&>(x);
}

// generic destruction: the analysis cannot tell which scoped capabilities T owns, and a T such as an
// Option<sync::Mutex::Guard> may hold a guard that try_lock never acquired in its capability model
template <typename T>
IB_NO_THREAD_SAFETY_ANALYSIS inline void drop(T& x)
{
    x.~T();
}

template <typename T>
constexpr void swap(T& x, T& y)
{
    if constexpr (requires { x.swap(y); })
    {
        x.swap(y);
    }
    else
    {
        auto z = static_cast<T&&>(x);
        x = static_cast<T&&>(y);
        y = static_cast<T&&>(z);
    }
}

template <typename T>
inline void assign(T& dst, T src)
{
    dst = static_cast<T&&>(src);
}

template <typename T>
constexpr auto replace(T& dst, T src) -> T
{
    auto tmp = static_cast<T&&>(dst);
    dst = static_cast<T&&>(src);
    return tmp;
}

/// a type with a `clone`, or that can be copied
template <typename T>
concept clone_ = requires(const T& x) { T(x.clone()); } || __is_constructible(T, const T&);

template <typename T>
constexpr auto clone(const T& x) -> T
{
    if constexpr (requires { T(x.clone()); })
    {
        return T(x.clone());
    }
    else
    {
        return T(x);
    }
}

template <typename T>
constexpr auto take(T& dst) -> T
{
    auto res = static_cast<T&&>(dst);
    dst = T{};
    return res;
}

}  // namespace ib::mem

namespace ib
{
using mem::Layout;
}  // namespace ib
