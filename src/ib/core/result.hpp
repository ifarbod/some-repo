// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core/option.hpp"

namespace ib::result
{

template <typename T, typename E>
class [[nodiscard("this `Result` may be an `Err` variant, which should be handled")]] Result;

template <typename T = Unit>
struct Ok
{
    T m_ok{};
};

template <typename E>
struct Err
{
    E m_err{};
};

template <typename T>
struct IB_GSL_POINTER Ref
{
    T* m_ptr;

public:
    Ref(T* p IB_LIFETIMEBOUND) : m_ptr{p} {}
    Ref(T& t IB_LIFETIMEBOUND) : m_ptr{&t} {}

public:
    operator T&() const { return *m_ptr; }

    auto operator==(const T& other) const -> bool { return *m_ptr == other; }

    void fmt(auto& f) const { f.write_fmt("{}", *m_ptr); }
};

template <typename T, typename E>
struct RawResult
{
    u8 m_tag;
    union
    {
        T m_ok;
        E m_err;
    };

public:
    RawResult(T t) : m_tag{0}, m_ok{mem::move(t)} {}
    RawResult(E e) : m_tag{1}, m_err{mem::move(e)} {}

    RawResult(Ok<T> ok) : m_tag{0}, m_ok{mem::move(ok.m_ok)} {}
    RawResult(Err<E> err) : m_tag{1}, m_err{mem::move(err.m_err)} {}

    ~RawResult() { m_tag == 0 ? mem::drop(m_ok) : mem::drop(m_err); }

    RawResult(RawResult&& other) : m_tag{other.m_tag}
    {
        m_tag == 0 ? ptr::write(&m_ok, mem::move(other.m_ok)) : ptr::write(&m_err, mem::move(other.m_err));
    }

    RawResult& operator=(RawResult&& other)
    {
        if (this != &other)
        {
            m_tag == 0 ? mem::drop(m_ok) : mem::drop(m_err);
            m_tag = other.m_tag;
            m_tag == 0 ? ptr::write(&m_ok, mem::move(other.m_ok)) : ptr::write(&m_err, mem::move(other.m_err));
        }
        return *this;
    }

public:
    auto is_ok() const -> bool { return m_tag == 0; }

    auto is_err() const -> bool { return m_tag == 1; }
};

template <trait::tv_copy_ T, trait::tv_copy_ E>
struct RawResult<T, E>
{
    u8 m_tag;
    union
    {
        T m_ok;
        E m_err;
    };

public:
    RawResult(T t) : m_tag{0}, m_ok{mem::move(t)} {}
    RawResult(E e) : m_tag{1}, m_err{mem::move(e)} {}

    RawResult(Ok<T> ok) : m_tag{0}, m_ok{mem::move(ok.m_ok)} {}
    RawResult(Err<E> err) : m_tag{1}, m_err{mem::move(err.m_err)} {}

public:
    auto is_ok() const -> bool { return m_tag == 0; }

    auto is_err() const -> bool { return m_tag == 1; }
};

template <typename T, typename E>
struct RawResult<T&, E>
{
    using R = Ref<T>;
    R m_ok{nullptr};
    E m_err{};

public:
    RawResult(T& t IB_LIFETIMEBOUND) : m_ok{t} {}
    RawResult(E e) : m_err{mem::move(e)} {}

    RawResult(Ok<T&> ok) : m_ok{ok.m_ok} {}
    RawResult(Err<E> err) : m_err{mem::move(err.m_err)} {}

public:
    auto is_ok() const -> bool { return m_ok.m_ptr != nullptr; }

    auto is_err() const -> bool { return m_ok.m_ptr == nullptr; }
};

template <typename T, typename E>
class [[nodiscard("this `Result` may be an `Err` variant, which should be handled")]] Result : RawResult<T, E>
{
    using Inn = result::RawResult<T, E>;
    using Inn::m_err;
    using Inn::m_ok;
    using Inn::m_tag;

public:
    using Inn::Inn;
    using Inn::is_err;
    using Inn::is_ok;

public:
    explicit operator bool() const { return this->is_ok(); }

    auto as_ok() const IB_LIFETIMEBOUND -> Option<const T&>
    {
        if (this->is_ok())
        {
            return {m_ok};
        }
        return {};
    }

    auto as_err() const IB_LIFETIMEBOUND -> Option<const E&>
    {
        if (this->is_err())
        {
            return {m_err};
        }
        return {};
    }

    auto as_ref() const IB_LIFETIMEBOUND -> Result<const T&, E>
    {
        if (this->is_ok())
        {
            return {m_ok};
        }
        return {m_err};
    }

    auto as_mut() IB_LIFETIMEBOUND -> Result<T&, E>
    {
        if (this->is_ok())
        {
            return {m_ok};
        }
        return {m_err};
    }

    auto unwrap_unchecked() -> T { return mem::move(m_ok); }

    auto unwrap_err_unchecked() -> E { return mem::move(m_err); }

public:
    auto unwrap() && -> T
    {
        ib::assert_(this->is_ok(), "called `Result::unwrap()` on Err({})", m_err);
        return mem::move(m_ok);
    }

    auto unwrap_err() && -> E
    {
        ib::assert_(this->is_err(), "called `Result::unwrap_err()` on Ok({})", m_ok);
        return mem::move(m_err);
    }

    auto unwrap_or(T default_val) && -> T
    {
        if (this->is_ok())
        {
            return mem::move(m_ok);
        }
        return mem::move(default_val);
    }

    auto expect(const auto& msg) -> T
    {
        ib::assert_(this->is_ok(), "{}: Err({})", msg, m_err);
        return mem::move(m_ok);
    }

    auto ok() && -> Option<T>
    {
        if (this->is_ok())
        {
            return mem::move(m_ok);
        }
        return {};
    }

    auto err() && -> Option<E>
    {
        if (this->is_err())
        {
            return mem::move(m_err);
        }
        return {};
    }

    template <typename U>
    auto operator&(Result<U, E> res) && -> Result<U, E>
    {
        if (this->is_ok())
        {
            return mem::move(res);
        }
        return mem::move(m_err);
    }

    template <typename F>
    auto operator|(Result<T, F> res) && -> Result<T, F>
    {
        if (this->is_err())
        {
            return mem::move(res);
        }
        return mem::move(m_ok);
    }

    template <typename F, typename ResultUE = FnOut<F, T>>
    auto and_then(F&& op) && -> ResultUE
    {
        if (this->is_ok())
        {
            return op(mem::move(m_ok));
        }
        return mem::move(m_err);
    }

    template <typename O, typename ResultTF = FnOut<O>>
    auto or_else(O&& op) && -> ResultTF
    {
        if (this->is_err())
        {
            return op();
        }
        return mem::move(m_ok);
    }

    template <typename F, typename U = FnOut<F, T>>
    auto map(F&& op) && -> Result<U, E>
    {
        if (this->is_ok())
        {
            return op(mem::move(m_ok));
        }
        return mem::move(m_err);
    }

    template <typename O, typename F = FnOut<O, E>>
    auto map_err(O&& op) && -> Result<T, F>
    {
        if (this->is_err())
        {
            return op(mem::move(m_err));
        }
        return mem::move(m_ok);
    }

public:
    // trait: ops::Eq
    auto operator==(const Result& other) const -> bool
    {
        if (this == &other)
        {
            return true;
        }
        if (this->is_ok() && other.is_ok())
        {
            return m_ok == other.m_ok;
        }
        if (this->is_err() && other.is_err())
        {
            return m_err == other.m_err;
        }
        return false;
    }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        if (this->is_ok())
        {
            f.write_fmt("Ok({})", m_ok);
        }
        else
        {
            f.write_fmt("Err({})", m_err);
        }
    }
};

template <typename T, typename E>
class [[nodiscard("this `Result` may be an `Err` variant, which should be handled")]] Result<T&, E> : RawResult<T&, E>
{
    using Inn = result::RawResult<T&, E>;
    using Inn::m_err;
    using Inn::m_ok;

public:
    using Inn::Inn;
    using Inn::is_err;
    using Inn::is_ok;

public:
    explicit operator bool() const { return this->is_ok(); }

    auto as_ok() const -> Option<const T&>
    {
        if (this->is_ok())
        {
            return {*m_ok.m_ptr};
        }
        return {};
    }

    auto as_err() const IB_LIFETIMEBOUND -> Option<const E&>
    {
        if (this->is_err())
        {
            return {m_err};
        }
        return {};
    }

    auto unwrap_unchecked() -> T& { return m_ok; }

    auto unwrap_err_unchecked() -> E { return mem::move(m_err); }

public:
    auto unwrap() -> T&
    {
        ib::assert_(this->is_ok(), "called `Result::unwrap()` on Err({})", this->m_err);
        return this->m_ok;
    }

    auto unwrap_err() -> E
    {
        ib::assert_(this->is_err(), "called `Result::unwrap_err()` on Ok({})", this->m_ok);
        return this->m_err;
    }

    auto unwrap_or(T& default_val) -> T&
    {
        if (this->is_ok())
        {
            return this->m_ok;
        }
        return default_val;
    }

    auto expect(const auto& msg) -> T&
    {
        ib::assert_(this->is_ok(), "{}: Err({})", msg, this->m_err);
        return this->m_ok;
    }

    auto ok() -> Option<T&>
    {
        if (this->is_err())
        {
            return {};
        }
        return m_ok;
    }

    auto err() -> Option<E>
    {
        if (this->is_ok())
        {
            return {};
        }
        return m_err;
    }

    template <typename U>
    auto operator&(Result<U, E> res) -> Result<U, E>
    {
        if (this->is_ok())
        {
            return mem::move(res);
        }
        return m_err;
    }

    template <typename F>
    auto operator|(Result<T&, F> res) -> Result<T&, F>
    {
        if (this->is_ok())
        {
            return m_ok;
        }
        return res;
    }

    template <typename F, typename ResultUE = FnOut<F, T>>
    auto and_then(F&& op) -> ResultUE
    {
        if (this->is_ok())
        {
            return op(m_ok);
        }
        return ResultUE{m_err};
    }

    template <typename O, typename ResultTF = FnOut<O>>
    auto or_else(O&& op) -> ResultTF
    {
        if (this->is_ok())
        {
            return m_ok;
        }
        return op();
    }

    template <typename F, typename U = FnOut<F, T>>
    auto map(F&& op) -> Result<U, E>
    {
        if (this->is_ok())
        {
            return op(m_ok);
        }
        return m_err;
    }

    template <typename O, typename F = FnOut<O, E>>
    auto map_err(O&& op) -> Result<T, F>
    {
        if (this->is_err())
        {
            return op(m_err);
        }
        return m_ok;
    }

public:
    // trait: ops::Eq
    auto operator==(const Result& other) const -> bool
    {
        if (this == &other)
        {
            return true;
        }
        if (m_ok && other.m_ok)
        {
            return m_ok == other.m_ok;
        }
        if (!m_ok && !other.m_ok)
        {
            return m_err == other.m_err;
        }
        return false;
    }

    // trait: fmt::Display
    void fmt(auto& f) const
    {
        if (this->is_ok())
        {
            f.write_fmt("Ok({})", m_ok);
        }
        else
        {
            f.write_fmt("Err({})", m_err);
        }
    }
};

}  // namespace ib::result

namespace ib
{
using result::Err;
using result::Ok;
using result::Result;
}  // namespace ib

#if !defined(__clang_analyzer__) && !defined(__INTELLISENSE__)
// `_TRY(res)` propagates `res`'s error by returning it from the enclosing function, like Rust's `?`. It is a
// statement, so `_TRY(expr);` on its own checks and discards the value, and a value is taken with
//   auto res = (expr);
//   _TRY(res);
//   const auto val = res.unwrap_unchecked();
// A statement rather than a GNU statement expression, so every compiler (MSVC included) accepts it.
// The name is reserved to the implementation by the standard, which clang flags (-Wreserved-macro-identifier); it is
// deliberately short, like the Rust `?` it mirrors. GCC has no such warning, so this is clang-only.
IB_WARNING_DISABLE_CLANG_PUSH("-Wreserved-macro-identifier")
#define _TRY(res)                                   \
    do                                              \
    {                                               \
        auto&& ib_res = (res);                      \
        if (!ib_res)                                \
        {                                           \
            return {ib_res.unwrap_err_unchecked()}; \
        }                                           \
    } while (0)
IB_WARNING_DISABLE_CLANG_POP
#endif

#ifndef _TRY
IB_WARNING_DISABLE_CLANG_PUSH("-Wreserved-macro-identifier")
#define _TRY(res) (static_cast<void>(res))
IB_WARNING_DISABLE_CLANG_POP
#endif
