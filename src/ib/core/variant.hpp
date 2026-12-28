// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/option.hpp"
#include "ib/core/ptr.hpp"

namespace ib::variant
{

namespace detail
{

template <typename... T>
struct Union;

// clang-format off
#define IB_UNION_FUNCS  \
  constexpr Union() {}  \
  constexpr ~Union() {}

template<>
struct Union<> { };

template <typename A>
struct Union<A>{ union{A m_0;}; IB_UNION_FUNCS };

template <typename A, typename B>
struct Union<A, B>{ union{A m_0; B m_1;}; IB_UNION_FUNCS };

template <typename A, typename B, typename C>
struct Union<A, B, C> { union{A m_0; B m_1; C m_2;}; IB_UNION_FUNCS };

template <typename A, typename B, typename C, typename D>
struct Union<A, B, C, D> { union{A m_0; B m_1; C m_2; D m_3;}; IB_UNION_FUNCS };

template <typename A, typename B, typename C, typename D, typename E>
struct Union<A, B, C, D, E> { union{A m_0; B m_1; C m_2; D m_3; E m_4;}; IB_UNION_FUNCS };

template <typename A, typename B, typename C, typename D, typename E, typename F>
struct Union<A, B, C, D, E, F> { union{A m_0; B m_1; C m_2; D m_3; E m_4; F m_5;}; IB_UNION_FUNCS };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G>
struct Union<A, B, C, D, E, F, G> { union{A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6;}; IB_UNION_FUNCS };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H>
struct Union<A, B, C, D, E, F, G, H> { union{A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7;}; IB_UNION_FUNCS };

template <typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I>
struct Union<A, B, C, D, E, F, G, H, I> { union{A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8;}; IB_UNION_FUNCS };

template<typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J>
struct Union<A, B, C, D, E, F, G, H, I, J> { union{A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9;}; IB_UNION_FUNCS };

template<typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K>
struct Union<A, B, C, D, E, F, G, H, I, J, K> { union{A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10;}; IB_UNION_FUNCS };

template<typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K, typename L>
struct Union<A, B, C, D, E, F, G, H, I, J, K, L> { union{A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10; L m_11;}; IB_UNION_FUNCS };

template<typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K, typename L, typename M>
struct Union<A, B, C, D, E, F, G, H, I, J, K, L, M> { union{A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10; L m_11; M m_12;}; IB_UNION_FUNCS };

template<typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K, typename L, typename M, typename N>
struct Union<A, B, C, D, E, F, G, H, I, J, K, L, M, N> { union{A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10; L m_11; M m_12; N m_13;}; IB_UNION_FUNCS };

template<typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K, typename L, typename M, typename N, typename O>
struct Union<A, B, C, D, E, F, G, H, I, J, K, L, M, N, O> { union{A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10; L m_11; M m_12; N m_13; O m_14;}; IB_UNION_FUNCS };

template<typename A, typename B, typename C, typename D, typename E, typename F, typename G, typename H, typename I, typename J, typename K, typename L, typename M, typename N, typename O, typename P>
struct Union<A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P> { union{A m_0; B m_1; C m_2; D m_3; E m_4; F m_5; G m_6; H m_7; I m_8; J m_9; K m_10; L m_11; M m_12; N m_13; O m_14; P m_15;}; IB_UNION_FUNCS };
// clang-format on

template <u32 I>
struct tag_t
{
    static constexpr u32 VALUE = I;

public:
    static auto operator[](auto&& self IB_LIFETIMEBOUND) -> auto&
    {
        static_assert(I < 16, "Variant::at: index out of bounds");
        if constexpr (I == 0)
        {
            return self.m_0;
        }
        if constexpr (I == 1)
        {
            return self.m_1;
        }
        if constexpr (I == 2)
        {
            return self.m_2;
        }
        if constexpr (I == 3)
        {
            return self.m_3;
        }
        if constexpr (I == 4)
        {
            return self.m_4;
        }
        if constexpr (I == 5)
        {
            return self.m_5;
        }
        if constexpr (I == 6)
        {
            return self.m_6;
        }
        if constexpr (I == 7)
        {
            return self.m_7;
        }
        if constexpr (I == 8)
        {
            return self.m_8;
        }
        if constexpr (I == 9)
        {
            return self.m_9;
        }
        if constexpr (I == 10)
        {
            return self.m_10;
        }
        if constexpr (I == 11)
        {
            return self.m_11;
        }
        if constexpr (I == 12)
        {
            return self.m_12;
        }
        if constexpr (I == 13)
        {
            return self.m_13;
        }
        if constexpr (I == 14)
        {
            return self.m_14;
        }
        if constexpr (I == 15)
        {
            return self.m_15;
        }
    }
};

template <typename U, typename T, typename... S>
consteval auto idx()
{
    if constexpr (trait::same_<U, T>)
    {
        return 0;
    }
    else
    {
        return 1 + idx<U, S...>();
    }
}

template <typename U, typename... T>
consteval auto tag()
{
    static constexpr u32 I = detail::idx<U, T...>();
    return tag_t<I>{};
}

template <u32 N>
static void imap(u32 I, auto&& f)
{
    if constexpr (N > 0)
    {
        I == 0 ? f(tag_t<0U>{}) : void();
    }
    if constexpr (N > 1)
    {
        I == 1 ? f(tag_t<1U>{}) : void();
    }
    if constexpr (N > 2)
    {
        I == 2 ? f(tag_t<2U>{}) : void();
    }
    if constexpr (N > 3)
    {
        I == 3 ? f(tag_t<3U>{}) : void();
    }
    if constexpr (N > 4)
    {
        I == 4 ? f(tag_t<4U>{}) : void();
    }
    if constexpr (N > 5)
    {
        I == 5 ? f(tag_t<5U>{}) : void();
    }
    if constexpr (N > 6)
    {
        I == 6 ? f(tag_t<6U>{}) : void();
    }
    if constexpr (N > 7)
    {
        I == 7 ? f(tag_t<7U>{}) : void();
    }
    if constexpr (N > 8)
    {
        I == 8 ? f(tag_t<8U>{}) : void();
    }
    if constexpr (N > 9)
    {
        I == 9 ? f(tag_t<9U>{}) : void();
    }
    if constexpr (N > 10)
    {
        I == 10 ? f(tag_t<10U>{}) : void();
    }
    if constexpr (N > 11)
    {
        I == 11 ? f(tag_t<11U>{}) : void();
    }
    if constexpr (N > 12)
    {
        I == 12 ? f(tag_t<12U>{}) : void();
    }
    if constexpr (N > 13)
    {
        I == 13 ? f(tag_t<13U>{}) : void();
    }
    if constexpr (N > 14)
    {
        I == 14 ? f(tag_t<14U>{}) : void();
    }
    if constexpr (N > 15)
    {
        I == 15 ? f(tag_t<15U>{}) : void();
    }
}

}  // namespace detail

template <typename... T>
class Variant
{
    static constexpr u32 N = sizeof...(T);
    using Inn = detail::Union<T...>;
    u8 m_tag;
    Inn m_inn;

public:
    template <trait::any_<T...> U>
    explicit Variant(U arg)
    {
        static constexpr auto I = detail::tag<U, T...>();
        ptr::write(&I[m_inn], mem::move(arg));
        m_tag = I.VALUE;
    }

    ~Variant()
    {
        detail::imap<N>(m_tag, [&]([[maybe_unused]]
                                   auto I) { mem::drop(I[m_inn]); });
        m_tag = 0xFF;
    }

    Variant(Variant&& other) : m_tag{other.m_tag}
    {
        detail::imap<N>(m_tag, [&]([[maybe_unused]]
                                   auto I) { ptr::write(&I[m_inn], mem::move(I[other.m_inn])); });
    }

    Variant& operator=(Variant&& other)
    {
        if (this != &other)
        {
            detail::imap<N>(m_tag, [&]([[maybe_unused]]
                                       auto I) { mem::drop(I[m_inn]); });
            m_tag = other.m_tag;
            detail::imap<N>(m_tag, [&]([[maybe_unused]]
                                       auto I) { ptr::write(&I[m_inn], mem::move(I[other.m_inn])); });
        }
        return *this;
    }

public:
    /// the index of the alternative that it holds
    auto tag() const -> u32 { return m_tag; }

    template <typename U>
    auto is() const -> bool
    {
        static constexpr auto I = detail::tag<U, T...>();
        return m_tag == I.VALUE;
    }

    template <typename U>
    auto as() const -> Option<const U&>
    {
        static constexpr auto I = detail::tag<U, T...>();
        if (m_tag != I.VALUE)
        {
            return {};
        }
        return I[m_inn];
    }

    template <typename U>
    auto as_mut() -> Option<U&>
    {
        static constexpr auto I = detail::tag<U, T...>();
        if (m_tag != I.VALUE)
        {
            return {};
        }
        return I[m_inn];
    }

public:
    void map(auto&& f) const
    {
        detail::imap<N>(m_tag, [&]([[maybe_unused]]
                                   auto I) { f(I[m_inn]); });
    }

    void map_mut(auto&& f)
    {
        detail::imap<N>(m_tag, [&]([[maybe_unused]]
                                   auto I) { f(I[m_inn]); });
    }

    void fmt(auto& f) const
    {
        this->map([&](auto& val) { f.write_val(val); });
    }
};

}  // namespace ib::variant

namespace ib
{
using variant::Variant;
}  // namespace ib
