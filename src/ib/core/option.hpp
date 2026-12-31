// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/fmts.hpp"
#include "ib/core/mem.hpp"
#include "ib/core/ops.hpp"
#include "ib/core/ptr.hpp"
#include "ib/core/test.hpp"

namespace ib::option
{

struct None
{
    constexpr auto is_none() const -> bool { return true; }

    constexpr auto operator==(const auto& other) const -> bool { return other.is_none(); }

    void fmt(auto& f) const { f.write_str("None()"); }
};

template <typename T>
class Option
{
    bool m_tag;
    union
    {
        T m_1;
    };

public:
    Option() : m_tag{false} {}
    Option(T val) : m_tag{true}, m_1{mem::move(val)} {}
    Option(None) : m_tag{false} {}

    ~Option()
        requires(trait::tv_copy_<T>)
    = default;
    ~Option() { m_tag ? mem::drop(m_1) : void(); }

    Option(const Option& other)
        requires(trait::tv_copy_<T>)
    = default;
    Option& operator=(const Option& other)
        requires(trait::tv_copy_<T>)
    = default;

    Option(Option&& other)
        requires(trait::tv_copy_<T>)
    = default;
    Option(Option&& other) : m_tag{other.m_tag} { m_tag ? ptr::write(&m_1, mem::move(other.m_1)) : void(); }

    Option& operator=(Option&& other)
        requires(trait::tv_copy_<T>)
    = default;
    Option& operator=(Option&& other)
    {
        if (this != &other)
        {
            if (m_tag == other.m_tag)
            {
                if constexpr (trait::assigns_through_<T>)
                {
                    // refers to something else afterwards, a swap would exchange the values that it refers to
                    m_tag ? (mem::drop(m_1), ptr::write(&m_1, mem::move(other.m_1))) : void();
                }
                else
                {
                    m_tag ? mem::swap(m_1, other.m_1) : void();
                }
            }
            else
            {
                m_tag ? mem::drop(m_1) : ptr::write(&m_1, mem::move(other.m_1));
                m_tag = other.m_tag;
            }
        }
        return *this;
    }

public:
    explicit operator bool() const { return m_tag; }

    auto is_none() const -> bool { return !m_tag; }

    auto is_some() const -> bool { return m_tag; }

    auto operator->() const IB_LIFETIMEBOUND->const T* IB_NONNULL
    {
        ib::assert_(this->is_some(), "Option::operator->: deref None()");
        return &m_1;
    }

    auto operator->() IB_LIFETIMEBOUND->T* IB_NONNULL
    {
        ib::assert_(this->is_some(), "Option::operator->: deref None()");
        return &m_1;
    }

    auto operator*() const IB_LIFETIMEBOUND->const T&
    {
        ib::assert_(this->is_some(), "Option::operator*: deref None()");
        return m_1;
    }

    auto operator*() IB_LIFETIMEBOUND->T&
    {
        ib::assert_(this->is_some(), "Option::operator*: deref None()");
        return m_1;
    }

    auto unwrap_unchecked() -> T { return mem::move(m_1); }

    auto unwrap_err_unchecked() const -> None { return {}; }

public:
    auto expect(const fmt::Fmts& fmts, const auto&... args) && -> T
    {
        ib::assert_(this->is_some(), fmts, args...);
        return mem::move(m_1);
    }

    auto unwrap() && -> T
    {
        ib::assert_(this->is_some(), "Option::unwrap: not Some()");
        return mem::move(m_1);
    }

    auto unwrap_or(T default_val) && -> T
    {
        if (this->is_some())
        {
            return mem::move(m_1);
        }
        return mem::move(default_val);
    }

    auto unwrap_or_else(auto&& f) && -> T
    {
        if (this->is_some())
        {
            return mem::move(m_1);
        }
        return f();
    }

    template <typename U>
    auto operator&(Option<U> optb) -> Option<U>
    {
        if (this->is_some())
        {
            return mem::move(optb);
        }
        return {};
    }

    auto operator|(Option<T> optb) && -> Option<T>
    {
        if (this->is_some())
        {
            return mem::move(*this);
        }
        return mem::move(optb);
    }

    template <typename F, typename OptionU = ops::FnOut<F, T>>
    auto and_then(F&& op) && -> OptionU
    {
        if (this->is_some())
        {
            return op(mem::move(m_1));
        }
        return {};
    }

    auto or_else(auto&& f) && -> Option<T>
    {
        if (this->is_some())
        {
            return mem::move(*this);
        }
        return f();
    }

    template <typename F, typename U = ops::FnOut<F, T>>
    auto map(F&& f) && -> Option<U>
    {
        if (this->is_some())
        {
            return f(mem::move(m_1));
        }
        return {};
    }

    template <typename U>
    auto map_or(U default_val, auto&& f) && -> U
    {
        if (this->is_some())
        {
            return f(mem::move(m_1));
        }
        return mem::move(default_val);
    }

public:
    template <typename U>
    auto operator==(const Option<U>& other) const -> bool
    {
        if (this->is_none())
        {
            return other.is_none();
        }
        if (other.is_none())
        {
            return false;
        }
        return m_1 == *other;
    }

    // to result
    template <typename E>
    auto ok_or(E err) -> result::Result<T, E>
    {
        if (this->is_some())
        {
            return mem::move(m_1);
        }
        return mem::move(err);
    }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        if (this->is_none())
        {
            f.write_str("None()");
        }
        else
        {
            f.write_fmt("Some({})", m_1);
        }
    }
};

template <typename T>
class IB_GSL_POINTER Option<T&>
{
    T* IB_NULLABLE m_1;

public:
    constexpr Option() : m_1{nullptr} {}
    constexpr Option(None) : m_1{nullptr} {}
    constexpr Option(T& val IB_LIFETIMEBOUND) : m_1{&val} {}
    constexpr Option(T* IB_NULLABLE ptr IB_LIFETIMEBOUND) : m_1{ptr} {}

public:
    explicit operator bool() const { return m_1 != nullptr; }

    auto is_none() const -> bool { return m_1 == nullptr; }

    auto is_some() const -> bool { return m_1 != nullptr; }

    auto operator->() const -> const T* IB_NULLABLE { return m_1; }

    auto operator->() -> T* IB_NULLABLE { return m_1; }

    auto operator*() const -> const T& { return *m_1; }

    auto operator*() -> T& { return *m_1; }

    auto unwrap_unchecked() -> T& { return *m_1; }

    auto unwrap_err_unchecked() const -> None { return {}; }

public:
    auto expect(const auto& msg) -> T&
    {
        ib::assert_(this->is_some(), "Option::expect: {}", msg);
        return *m_1;
    }

    auto unwrap() -> T&
    {
        ib::assert_(this->is_some(), "Option::unwrap: None()");
        return *m_1;
    }

    auto unwrap_or(T& default_val) -> T&
    {
        if (this->is_some())
        {
            return *m_1;
        }
        return default_val;
    }

    auto unwrap_or_else(auto&& f) -> T&
    {
        if (this->is_some())
        {
            return *m_1;
        }
        return f();
    }

    template <typename U>
    auto operator&(Option<U> optb) -> Option<U>
    {
        if (this->is_some())
        {
            return mem::move(optb);
        }
        return {};
    }

    auto operator|(Option<T&> optb) && -> Option<T&>
    {
        if (this->is_some())
        {
            return *this;
        }
        return mem::move(optb);
    }

    template <typename F, typename OptionU = ops::FnOut<F, T&>>
    auto and_then(F&& op) -> OptionU
    {
        if (this->is_some())
        {
            return op(*m_1);
        }
        return OptionU{};
    }

    auto or_else(auto&& f) -> Option<T&>
    {
        if (this->is_some())
        {
            return *this;
        }
        return f();
    }

    template <typename F, typename U = ops::FnOut<F, T&>>
    auto map(F&& f) -> Option<U>
    {
        if (this->is_some())
        {
            return Option<U>{f(*m_1)};
        }
        return Option<U>{};
    }

    template <typename U>
    auto map_or(U default_val, auto&& f) -> U
    {
        if (this->is_some())
        {
            return f(*m_1);
        }
        return mem::move(default_val);
    }

public:
    template <typename U>
    auto operator==(const Option<U>& other) const -> bool
    {
        if (this->is_none())
        {
            return other.is_none();
        }
        if (other.is_none())
        {
            return false;
        }
        return *m_1 == *other;
    }

    auto to_owned() const -> Option<T>
    {
        if (this->is_none())
        {
            return {};
        }
        return T{*m_1};
    }

    template <typename E>
    auto ok_or(E err) -> result::Result<T&, E>
    {
        if (this->is_some())
        {
            return {*m_1};
        }
        return mem::move(err);
    }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        if (!this->is_some())
        {
            f.write_str("None()");
        }
        else
        {
            f.write_fmt("Some({})", *m_1);
        }
    }
};

template <typename T>
class Option<Option<T>>;  // disable

template <typename T>
Option(T) -> Option<T>;

template <typename T>
Option(T* IB_NULLABLE) -> Option<T&>;

Option(const char* IB_NULLABLE) -> Option<str::Str>;

}  // namespace ib::option

namespace ib
{
using option::None;
using option::Option;
}  // namespace ib
