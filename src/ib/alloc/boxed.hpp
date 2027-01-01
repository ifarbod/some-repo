// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"
#include "ib/core/trait.hpp"

namespace ib::boxed
{

template <typename T>
class IB_GSL_OWNER [[nodiscard("if unused, the Box is dropped immediately")]] Box
{
    T* IB_NULLABLE m_ptr{nullptr};

public:
    Box() = default;

    ~Box()
    {
        if (!m_ptr)
        {
            return;
        }
        delete m_ptr;
    }

    Box(Box&& other) : m_ptr{mem::take(other.m_ptr)} {}

    Box& operator=(Box&& other)
    {
        if (this != &other)
        {
            mem::swap(m_ptr, other.m_ptr);
        }
        return *this;
    }

    static auto from_raw(T* IB_NULLABLE ptr) -> Box
    {
        auto res = Box{};
        res.m_ptr = ptr;
        return res;
    }

    static auto new_(auto&&... args) -> Box
    {
        auto res = Box{};
        res.m_ptr = new T{static_cast<decltype(args)&&>(args)...};
        return res;
    }

public:
    auto is_null() const -> bool { return m_ptr == nullptr; }

    auto as_ptr() const IB_LIFETIMEBOUND -> T* IB_NULLABLE { return m_ptr; }

    auto into_raw() && -> T* IB_NULLABLE { return mem::take(m_ptr); }

public:
    // trait: Deref<const T*>
    auto operator->() const -> const T* IB_NONNULL { return m_ptr; }

    // trait: Deref<T*>
    auto operator->() -> T* IB_NONNULL { return m_ptr; }

    // trait: Deref<const T&>
    auto operator*() const -> const T& { return *m_ptr; }

    // trait: Deref<T&>
    auto operator*() -> T& { return *m_ptr; }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        if (m_ptr == nullptr)
        {
            f.write_str("Box()");
        }
        else
        {
            f.write_fmt("Box({})", *m_ptr);
        }
    }
};

template <typename R, typename... T>
class IB_GSL_OWNER [[nodiscard("if unused, the Box is dropped immediately")]] Box<R(T...)>
{
    struct Vtbl
    {
        R (*IB_NONNULL call)(void* IB_NONNULL, T&&...);
        void (*IB_NONNULL dtor)(void* IB_NONNULL);
    };

    // The two functions of an implementation. They are functions and not lambdas in the initializer below: of a
    // lambda there, the MSVC of Visual Studio 2026 18.12 got the parameters wrong for a `Box<void(S&)>`.
    template <typename X>
    static auto call_impl(void* IB_NONNULL x, T&&... u) -> R
    {
        return (*reinterpret_cast<X*>(x))(static_cast<T&&>(u)...);
    }

    template <typename X>
    static void drop_impl(void* IB_NONNULL x)
    {
        delete reinterpret_cast<X*>(x);
    }

    template <typename X>
    static constexpr auto VTBL = Vtbl{
        .call = &Box::call_impl<X>,
        .dtor = &Box::drop_impl<X>,
    };

    const Vtbl* IB_NULLABLE m_vptr;
    void* IB_NULLABLE m_impl;

public:
    Box() : m_vptr{nullptr}, m_impl{nullptr} {}
    
    template <typename X>
        requires(!ib::same_<ib::trait::decay_<X>, Box>)
    Box(X&& impl)
    {
        m_vptr = &Box::VTBL<X>;
        m_impl = new X{mem::move(impl)};
    }

    ~Box()
    {
        if (m_impl == nullptr)
        {
            return;
        }
        (m_vptr->dtor)(m_impl);
    }

    Box(Box&& other) : m_vptr{mem::take(other.m_vptr)}, m_impl{mem::take(other.m_impl)} {}

    Box& operator=(Box&& other)
    {
        if (this != &other)
        {
            mem::swap(m_vptr, other.m_vptr);
            mem::swap(m_impl, other.m_impl);
        }
        return *this;
    }

    template <typename X>
    static auto new_(X impl) -> Box
    {
        auto res = Box{};
        res.m_vptr = &Box::VTBL<X>;
        res.m_impl = new X{mem::move(impl)};
        return res;
    }

public:
    auto operator()(T... args) -> R { return (m_vptr->call)(m_impl, static_cast<T&&>(args)...); }
};

template <typename T>
auto box(T val) -> Box<T>
{
    return Box<T>::new_(mem::move(val));
}

}  // namespace ib::boxed

namespace ib
{
using boxed::Box;
}  // namespace ib
