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

/// how two values compare: what `<=>` of the types with elements returns. it is compared with 0, like the orderings of
/// C++. it is not less, equal or greater if the values have no order, like NaN
struct Order
{
    static constexpr i32 UNORDERED = 2;
    i32 m_val = 0;

public:
    constexpr Order(i32 val) : m_val{val} {}

    constexpr auto is_ordered() const -> bool { return m_val != UNORDERED; }

    friend constexpr auto operator==(Order x, i32 zero) -> bool { return x.m_val == zero; }

    friend constexpr auto operator<(Order x, i32 zero) -> bool { return x.m_val < zero; }

    friend constexpr auto operator>(Order x, i32 zero) -> bool { return x.is_ordered() && x.m_val > zero; }

    friend constexpr auto operator<=(Order x, i32 zero) -> bool { return x.m_val <= zero; }

    friend constexpr auto operator>=(Order x, i32 zero) -> bool { return x.is_ordered() && x.m_val >= zero; }
};

/// two types that have an order
template <typename A, typename B>
concept order_ = requires(const A& a, const B& b) {
    a < b;
    b < a;
    a == b;
};

template <typename A, typename B>
constexpr auto compare(const A& a, const B& b) -> Order
{
    // the `<=>` of the builtin types needs the standard library
    if constexpr (trait::class_<A> && requires { Order{a <=> b}; })
    {
        return Order{a <=> b};
    }
    else
    {
        return a < b ? -1 : b < a ? 1 : a == b ? 0 : Order::UNORDERED;
    }
}

}  // namespace ib::cmp

#pragma pop_macro("max")
#pragma pop_macro("min")
