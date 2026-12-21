// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/mem.hpp"
#include "ib/core/option.hpp"

namespace ib::iter
{

struct End
{
};

template <typename I>
struct Rev;

template <typename I>
struct Take;

template <typename I, typename F>
struct Map;

template <typename I, typename P>
struct Filter;

template <typename T>
struct Iterator
{
    using Item = T;

public:
    // Iterator::next
    // auto next(this auto& self)  -> Option<Item>;

    // DoubleEndedIterator::next_back
    // auto next_back(this auto& self)  -> Option<Item>;

    // ExactSizeIterator::len
    // auto len(this const auto& self)  -> usize;

    // ExactSizeIterator::is_empty
    auto is_empty(this const auto& self) -> bool { return self.len() == 0; }

public:
    auto advance_by(this auto&& self, usize n) -> usize
    {
        for (auto i = usize{0}; i < n; ++i)
        {
            if (!self.next())
            {
                return i;
            }
        }
        return n;
    }

    auto find(this auto&& self, auto&& pred) -> Option<Item>
    {
        while (auto x = self.next())
        {
            if (pred(*x))
            {
                return x;
            }
        }
        return {};
    }

    auto rfind(this auto&& self, auto&& pred) -> Option<Item>
    {
        while (auto x = self.next_back())
        {
            if (pred(*x))
            {
                return x;
            }
        }
        return {};
    }

    auto position(this auto&& self, auto&& pred) -> Option<usize>
    {
        auto idx = 0UL;
        while (auto x = self.next())
        {
            if (pred(*x))
            {
                return idx;
            }
            ++idx;
        }

        return {};
    }

    auto rposition(this auto&& self, auto&& pred) -> Option<usize>
    {
        auto n = self.len();
        if (n == 0)
        {
            return {};
        }
        while (auto x = self.next_back())
        {
            if (pred(*x))
            {
                return n - 1;
            }
            --n;
        }
        return {};
    }

    auto all(this auto&& self, auto&& f) -> bool
    {
        return self.find([&](auto& x) { return !f(x); }).is_none();
    }

    auto any(this auto&& self, auto&& f) -> bool { return self.find(f).is_some(); }

    void try_for_each(this auto&& self, auto&& f)
    {
        while (auto x = self.next())
        {
            if (!f(*x))
            {
                break;
            }
        }
    }

public:
    void for_each(this auto self, auto&& f)
    {
        while (auto x = self.next())
        {
            f(*x);
        }
    }

    template <typename B>
    auto fold(this auto self, B init, auto&& f) -> B
    {
        auto accum = init;
        while (auto x = self.next())
        {
            accum = f(accum, *x);
        }
        return accum;
    }

    template <typename F>
    auto reduce(this auto self, F&& f) -> Option<Item>
    {
        auto res = self.next();
        if (!res)
        {
            return {};
        }

        while (auto x = self.next())
        {
            res = f(*res, *x);
        }
        return res;
    }

    auto count(this auto self) -> usize
    {
        if constexpr (requires { self.len(); })
        {
            return self.len();
        }
        else
        {
            auto cnt = 0UL;
            while (auto x = self.next())
            {
                ++cnt;
            }
            return cnt;
        }
    }

    auto min(this auto self) -> Option<Item>
    {
        return self.reduce([](auto& a IB_LIFETIMEBOUND, auto& b IB_LIFETIMEBOUND) -> Item { return a < b ? a : b; });
    }

    auto max(this auto self) -> Option<Item>
    {
        return self.reduce([](auto& a IB_LIFETIMEBOUND, auto& b IB_LIFETIMEBOUND) -> Item { return a > b ? a : b; });
    }

    auto min_by_key(this auto self, auto&& f) -> Option<Item>
    {
        return self.reduce(
            [&](auto& a IB_LIFETIMEBOUND, auto& b IB_LIFETIMEBOUND) -> Item { return f(a) < f(b) ? a : b; });
    }

    auto max_by_key(this auto self, auto&& f) -> Option<Item>
    {
        return self.reduce(
            [&](auto& a IB_LIFETIMEBOUND, auto& b IB_LIFETIMEBOUND) -> Item { return f(a) > f(b) ? a : b; });
    }

    template <typename B>
    auto collect(this auto self, B res = B{}) -> B
    {
        res.extend(mem::move(self));
        return res;
    }

    auto& collect_into(this auto self, auto& res IB_LIFETIMEBOUND)
    {
        res.extend(mem::move(self));
        return res;
    }

public:
    template <typename Self>
    auto take(this Self self, usize n) -> Take<Self>
    {
        return Take<Self>{{}, mem::move(self), n};
    }

    template <typename Self, typename F>
    auto map(this Self self, F f) -> Map<Self, F>
    {
        return Map<Self, F>{{}, mem::move(self), mem::move(f)};
    }

    template <typename Self, typename P>
    auto filter(this Self self, P pred) -> Filter<Self, P>
    {
        return Filter<Self, P>{{}, mem::move(self), mem::move<P>(pred)};
    }
};

// make DoubleEndedIterator an alias for Iterator
// let c++ compiler handle DoubleEndedIterator functions
template <typename T>
using DoubleEndedIterator = Iterator<T>;

template <typename I>
struct IB_GSL_POINTER Take : Iterator<typename I::Item>
{
    using Item = typename I::Item;
    I m_iter;
    usize m_n;

public:
    auto next() -> Option<Item>
    {
        if (m_n == 0)
        {
            return {};
        }
        m_n -= 1;
        return m_iter.next();
    }
};

template <typename I, typename F>
struct IB_GSL_POINTER Map : Iterator<FnOut<F, typename I::Item>>
{
    using Item = FnOut<F, typename I::Item>;
    I m_iter;
    F m_func;

public:
    auto next() -> Option<Item>
    {
        if (auto x = m_iter.next())
        {
            return Item{m_func(*x)};
        }
        return {};
    }
};

template <typename I, typename P>
struct IB_GSL_POINTER Filter : Iterator<typename I::Item>
{
    using Item = typename I::Item;
    I m_iter;
    P m_pred;

public:
    auto next() -> Option<Item>
    {
        while (auto x = m_iter.next())
        {
            if (m_pred(*x))
            {
                return x;
            }
        }
        return {};
    }

    auto next_back() -> Option<Item>
    {
        while (auto x = m_iter.next_back())
        {
            if (m_pred(*x))
            {
                return x;
            }
        }
        return {};
    }
};

}  // namespace ib::iter
