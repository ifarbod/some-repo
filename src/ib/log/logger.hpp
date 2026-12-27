// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"
#include "ib/time.hpp"

namespace ib::log
{

enum class Level
{
    Trace,
    Debug,
    Info,
    Warn,
    Error,
    Fatal
};

struct Record
{
    time::SystemTime m_time;
    Level m_level;
    Str m_message;
};

struct Backend
{
    struct Impl;
    struct Vtbl
    {
        void (* IB_NONNULL push)(void* IB_NONNULL, const Record& record);
        void (* IB_NONNULL flush)(void* IB_NONNULL);
    };

    template <typename X>
    static constexpr auto VTBL = Vtbl{
        .push = [](void* IB_NONNULL x, const Record& record) { return reinterpret_cast<X*>(x)->push(record); },
        .flush = [](void* IB_NONNULL x) { return reinterpret_cast<X*>(x)->flush(); },
    };
};

struct Backend::Impl
{
    const Vtbl* IB_NONNULL m_vtbl;
    void* IB_NONNULL m_impl;

public:
    auto push(const Record& record) -> void { return (m_vtbl->push)(m_impl, record); }

    void flush() { return (m_vtbl->flush)(m_impl); }
};

class IB_GSL_POINTER Logger
{
    Dyn<Backend> m_backend;
    Level m_level{Level::Info};

public:
    explicit Logger(auto& backend) : m_backend{backend} {}

public:
    auto level() const -> Level;
    void set_level(Level level);

    void flush();
    void write_str(Level level, Str message);
    void write_fmt(Level level, const fmt::Args& args);
};

auto global() -> Logger&;

void trace(const fmt::Fmts& fmts, const auto&... args)
{
    log::global().write_fmt(Level::Trace, {fmts, args...});
}

void debug(const fmt::Fmts& fmts, const auto&... args)
{
    log::global().write_fmt(Level::Debug, {fmts, args...});
}

void info(const fmt::Fmts& fmts, const auto&... args)
{
    log::global().write_fmt(Level::Info, {fmts, args...});
}

void warn(const fmt::Fmts& fmts, const auto&... args)
{
    log::global().write_fmt(Level::Warn, {fmts, args...});
}

void error(const fmt::Fmts& fmts, const auto&... args)
{
    log::global().write_fmt(Level::Error, {fmts, args...});
}

void fatal(const fmt::Fmts& fmts, const auto&... args)
{
    log::global().write_fmt(Level::Fatal, {fmts, args...});
}

}  // namespace ib::log
