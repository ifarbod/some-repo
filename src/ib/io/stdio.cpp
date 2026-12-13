// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/io/stdio.hpp"

#include "ib/io/buf.hpp"
#include "ib/sync/mutex.hpp"
#include "ib/sys/io.hpp"

namespace ib::io
{

struct Stdout::Inn
{
    BufWriter<sys::StdIo> m_inn{BufWriter<sys::StdIo>::new_(sys::StdIo::Output())};
    sync::ReentrantLock m_mtx{};

public:
    static auto instance() -> Inn&
    {
        static auto res = Inn{};
        return res;
    }

    auto is_terminal() -> bool { return m_inn.inner().is_console(); }

    void flush() { static_cast<void>(m_inn.flush()); }

    auto write_str(Str s) -> Result<>
    {
        const auto p = s.rfind('\n');
        if (!p)
        {
            return m_inn.write_str(s);
        }

        const auto [a, b] = s.split_at(*p + 1);
        _TRY(m_inn.write_str(a));
        _TRY(m_inn.flush());
        _TRY(m_inn.write_str(b));
        return Ok{};
    }

    auto lock() -> sync::ReentrantLock::Guard { return m_mtx.lock(); }
};

struct Stderr::Inn
{
    sys::StdIo m_inn{sys::StdIo::Error()};
    sync::ReentrantLock m_mtx{};

public:
    static auto instance() -> Inn&
    {
        static auto res = Stderr::Inn{};
        return res;
    }

    auto is_terminal() -> bool { return m_inn.is_console(); }

    auto write_str(Str s) -> Result<>
    {
        auto buf = s.as_bytes();
        while (!buf.is_empty())
        {
            auto nwrite_res = m_inn.write(buf);
            _TRY(nwrite_res);
            const auto nwrite = nwrite_res.unwrap_unchecked();
            if (nwrite == 0)
            {
                return Error::WriteZero;
            }
            buf = buf[{nwrite, buf.m_len}];
        }
        return Ok{};
    }

    auto lock() -> sync::ReentrantLock::Guard { return m_mtx.lock(); }
};

auto Stdout::is_terminal() -> bool
{
    auto& inn = Inn::instance();
    return inn.is_terminal();
}

auto Stdout::lock() -> LockGuard
{
    auto& inn = Inn::instance();
    auto guard = inn.lock();
    return LockGuard{inn, mem::move(guard)};
}

void Stdout::flush()
{
    return this->lock().flush();
}

void Stdout::write_str(Str s)
{
    return this->lock().write_str(s);
}

auto Stderr::is_terminal() -> bool
{
    auto& inn = Inn::instance();
    return inn.is_terminal();
}

auto Stderr::lock() -> LockGuard
{
    auto& inn = Inn::instance();
    auto lock = inn.lock();
    return LockGuard{inn, mem::move(lock)};
}

void Stderr::write_str(Str s)
{
    return this->lock().write_str(s);
}

void Stderr::flush()
{
    return this->lock().flush();
}

Stdout::LockGuard::LockGuard(Inn& inn, sync::ReentrantLock::Guard lock) : m_inn{inn}, m_lock{mem::move(lock)} {}

Stdout::LockGuard::~LockGuard() = default;

void Stdout::LockGuard::flush()
{
    return m_inn.flush();
}

void Stdout::LockGuard::write_str(Str s)
{
    static_cast<void>(m_inn.write_str(s));
}

Stderr::LockGuard::LockGuard(Inn& inn, sync::ReentrantLock::Guard lock) : m_inn{inn}, m_lock{mem::move(lock)} {}

Stderr::LockGuard::~LockGuard() = default;

void Stderr::LockGuard::flush() {}  // stderr is unbuffered, nothing to flush

void Stderr::LockGuard::write_str(Str s)
{
    static_cast<void>(m_inn.write_str(s));
}

}  // namespace ib::io
