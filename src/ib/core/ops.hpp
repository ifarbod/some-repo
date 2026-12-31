// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/num.hpp"
#include "ib/macros.hpp"

namespace ib::ops
{

template <typename T>
auto declval() -> T;

template <typename T, T... I>
struct Ints
{
    static auto eq(const auto& a, const auto& b) -> bool { return ((a[I] == b[I]) && ...); }

    static auto ne(const auto& a, const auto& b) -> bool { return ((a[I] != b[I]) || ...); }

    static auto lt(const auto& a, const auto& b) -> bool { return ((a[I] < b[I]) && ...); }

    static auto le(const auto& a, const auto& b) -> bool { return ((a[I] <= b[I]) && ...); }

    static auto gt(const auto& a, const auto& b) -> bool { return ((a[I] > b[I]) && ...); }

    static auto ge(const auto& a, const auto& b) -> bool { return ((a[I] >= b[I]) && ...); }

    static auto all(const auto& a) -> bool { return (a[I] && ...); }

    static auto any(const auto& a) -> bool { return (a[I] || ...); }

    static auto accum(const auto& a) { return (a[I] + ...); }

    static auto prod(const auto& a) { return (a[I] * ...); }

    static auto dot(const auto& a, const auto& b) { return ((a[I] * b[I]) + ...); }
};

template <u32... I>
using Idxs = Ints<u32, I...>;

#if COMPILER(GCC) && !COMPILER(CLANG)
template <u32 N>
using IdxsFor = Idxs<__integer_pack(N)...>;
#else
template <u32 N>
using IdxsFor = __make_integer_seq<Ints, u32, N>;
#endif

/// the indices 0, 1, .., N - 1
#if COMPILER(GCC) && !COMPILER(CLANG)
template <usize N>
using IndicesFor = Ints<usize, __integer_pack(N)...>;
#else
template <usize N>
using IndicesFor = __make_integer_seq<Ints, usize, N>;
#endif

namespace detail
{

template <typename F, usize... I>
constexpr auto with_indices(F&& f, trait::Type<Ints<usize, I...>>) -> decltype(auto)
{
    return f.template operator()<I...>();
}

}  // namespace detail

/// calls `f.template operator()<0, 1, .., N - 1>()`
template <usize N, typename F>
constexpr auto with_indices(F&& f) -> decltype(auto)
{
    return detail::with_indices(f, trait::Type<IndicesFor<N>>{});
}

template <typename>
struct Fn;

template <typename>
struct FnMut;

template <typename R, typename... T>
struct IB_GSL_POINTER Fn<R(T...)>
{
    using mfn_t = R (*IB_NONNULL)(const void* IB_NONNULL, T&&...);
    using pfn_t = R (*IB_NONNULL)(T...);

    const void* IB_NULLABLE m_self;
    union
    {
        pfn_t m_pfn;
        mfn_t m_mfn;
    };

    template <typename X>
    static auto op_call(const void* IB_NONNULL p, T&&... t) -> R
    {
        return (*reinterpret_cast<const X*>(p))(static_cast<T&&>(t)...);
    }

public:
    explicit Fn(pfn_t pf IB_LIFETIMEBOUND) : m_self{nullptr}, m_pfn{pf} {}

    template <typename X>
    explicit Fn(const X& x IB_LIFETIMEBOUND, mfn_t mf IB_LIFETIMEBOUND = &Fn::op_call<X>) : m_self{&x}, m_mfn{mf}
    {
    }

public:
    auto operator()(T... t) const -> R
    {
        return m_self ? m_mfn(m_self, static_cast<T&&>(t)...) : m_pfn(static_cast<T&&>(t)...);
    }
};

template <typename R, typename... T>
struct IB_GSL_POINTER FnMut<R(T...)>
{
    using mfn_t = R (*IB_NONNULL)(void* IB_NONNULL, T&&...);
    using pfn_t = R (*IB_NONNULL)(T...);

    void* IB_NULLABLE m_self;
    union
    {
        pfn_t m_pfn;
        mfn_t m_mfn;
    };

    template <typename X>
    static auto op_call(void* IB_NONNULL p, T&&... t) -> R
    {
        return (*reinterpret_cast<X*>(p))(static_cast<T&&>(t)...);
    }

public:
    explicit FnMut(pfn_t pf) : m_self{nullptr}, m_pfn{pf} {}

    template <typename X>
    explicit FnMut(X& x IB_LIFETIMEBOUND, mfn_t mf = &FnMut::op_call<X>) : m_self{&x}, m_mfn{mf}
    {
    }

public:
    auto operator()(T... t) const -> R
    {
        return m_self ? m_mfn(m_self, static_cast<T&&>(t)...) : m_pfn(static_cast<T&&>(t)...);
    }
};

template <typename F, typename... A>
using FnOut = decltype(declval<F>()(declval<A>()...));

}  // namespace ib::ops

namespace ib
{
using ops::FnOut;
using ops::Idxs;
using ops::Ints;
}  // namespace ib
