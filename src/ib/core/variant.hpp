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
union Union;

template <>
union Union<>
{
};

template <typename H, typename... R>
union Union<H, R...>
{
    H m_head;
    Union<R...> m_rest;

    constexpr Union() {}
    constexpr ~Union() {}

    template <u32 I>
        requires(I < 1 + sizeof...(R))
    constexpr auto& get(this auto&& self)
    {
        if constexpr (I == 0)
        {
            return self.m_head;
        }
        else
        {
            return self.m_rest.template get<I - 1>();
        }
    }
};

template <u32 I>
struct tag_t
{
    static constexpr u32 VALUE = I;

public:
    static auto operator[](auto&& self) -> auto& { return self.template get<I>(); }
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

template <u32 N, u32 Is = 0>
static void imap(u32 I, auto&& f)
{
    if constexpr (N > Is)
    {
        I == Is ? f(tag_t<Is>{}) : void();
        imap<N, Is + 1>(I, f);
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
        detail::imap<N>(m_tag, [&]([[maybe_unused]] auto I) { mem::drop(I[m_inn]); });
        m_tag = 0xFF;
    }

    Variant(Variant&& other) : m_tag{other.m_tag}
    {
        detail::imap<N>(m_tag, [&]([[maybe_unused]] auto I) { ptr::write(&I[m_inn], mem::move(I[other.m_inn])); });
    }

    Variant& operator=(Variant&& other)
    {
        if (this != &other)
        {
            detail::imap<N>(m_tag, [&]([[maybe_unused]] auto I) { mem::drop(I[m_inn]); });
            m_tag = other.m_tag;
            detail::imap<N>(m_tag, [&]([[maybe_unused]] auto I) { ptr::write(&I[m_inn], mem::move(I[other.m_inn])); });
        }
        return *this;
    }

public:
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
        detail::imap<N>(m_tag, [&]([[maybe_unused]] auto I) { f(I[m_inn]); });
    }

    void map_mut(auto&& f)
    {
        detail::imap<N>(m_tag, [&]([[maybe_unused]] auto I) { f(I[m_inn]); });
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
