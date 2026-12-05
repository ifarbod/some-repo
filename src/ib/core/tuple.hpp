// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/mod.hpp"

namespace ib::tuple
{

namespace detail
{
template <typename... T>
struct Tuple;

// clang-format off
template <>
struct Tuple<>{ };

template <typename A>
struct Tuple<A>{ A m_0; };

template <typename A, typename B>
struct Tuple<A, B>{ A m_0; B m_1;};

template <typename A, typename B, typename C>
struct Tuple<A, B, C> { A m_0; B m_1; C m_2; };

template <typename A, typename B, typename C, typename D>
struct Tuple<A, B, C, D> { A m_0; B m_1; C m_2; D m_3; };

template <typename A, typename B, typename C, typename D, typename E>
struct Tuple<A, B, C, D, E> { A m_0; B m_1; C m_2; D m_3; E m_4; };

template <typename A, typename B, typename C, typename D, typename E, typename F>
struct Tuple<A, B, C, D, E, F> { A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G>
struct Tuple<A, B, C, D, E, F, G> { A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H>
struct Tuple<A, B, C, D, E, F, G, H> { A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I>
struct Tuple<A, B, C, D, E, F, G, H, I> { A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J>
struct Tuple<A, B, C, D, E, F, G, H, I, J> { A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K>
struct Tuple<A, B, C, D, E, F, G, H, I, J, K> { A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10; };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K, typename L>
struct Tuple<A, B, C, D, E, F, G, H, I, J, K, L> { A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10; L m_11; };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K, typename L, typename M>
struct Tuple<A, B, C, D, E, F, G, H, I, J, K, L, M> { A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10; L m_11; M m_12; };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K, typename L, typename M, typename N>
struct Tuple<A, B, C, D, E, F, G, H, I, J, K, L, M, N> { A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10; L m_11; M m_12; N m_13; };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K, typename L, typename M, typename N, typename O>
struct Tuple<A, B, C, D, E, F, G, H, I, J, K, L, M, N, O> { A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10; L m_11; M m_12; N m_13; O m_14; };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K, typename L, typename M, typename N, typename O, typename P>
struct Tuple<A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P> { A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10; L m_11; M m_12; N m_13; O m_14; P m_15; };
// clang-format on

}  // namespace detail

template <typename... T>
struct Tuple : detail::Tuple<T...>
{
    static constexpr u32 COUNT = sizeof...(T);
    using Inn = detail::Tuple<T...>;

public:
    constexpr Tuple(T... args) : Inn{static_cast<T&&>(args)...} {}

public:
    void fmt(auto& f) const
    {
        auto imp = f.debug_tuple("");
        this->for_each([&](const auto& val) { imp.field(val); });
        imp.finish();
    }

    void hash(auto& state) const
    {
        this->for_each([&](auto& e) { state.write_any(e); });
    }

    void for_each(this auto&& self, auto&& f)
    {
        if constexpr (requires { self.m_0; })
        {
            f(self.m_0);
        }
        if constexpr (requires { self.m_1; })
        {
            f(self.m_1);
        }
        if constexpr (requires { self.m_2; })
        {
            f(self.m_2);
        }
        if constexpr (requires { self.m_3; })
        {
            f(self.m_3);
        }
        if constexpr (requires { self.m_4; })
        {
            f(self.m_4);
        }
        if constexpr (requires { self.m_5; })
        {
            f(self.m_5);
        }
        if constexpr (requires { self.m_6; })
        {
            f(self.m_6);
        }
        if constexpr (requires { self.m_7; })
        {
            f(self.m_7);
        }
        if constexpr (requires { self.m_8; })
        {
            f(self.m_8);
        }
        if constexpr (requires { self.m_9; })
        {
            f(self.m_9);
        }
        if constexpr (requires { self.m_10; })
        {
            f(self.m_10);
        }
        if constexpr (requires { self.m_11; })
        {
            f(self.m_11);
        }
        if constexpr (requires { self.m_12; })
        {
            f(self.m_12);
        }
        if constexpr (requires { self.m_13; })
        {
            f(self.m_13);
        }
        if constexpr (requires { self.m_14; })
        {
            f(self.m_14);
        }
        if constexpr (requires { self.m_15; })
        {
            f(self.m_15);
        }
    }
};

template <typename... T>
Tuple(T...) -> Tuple<T...>;

template <typename... T>
auto bind(T&... args) -> Tuple<T&...>
{
    return Tuple<T&...>{args...};
}

}  // namespace ib::tuple

namespace ib
{
using tuple::Tuple;
}  // namespace ib
