// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/log/logger.hpp"

namespace ib::log
{

auto Logger::level() const -> Level
{
    return m_level;
}

void Logger::set_level(Level level)
{
    m_level = level;
}

void Logger::flush()
{
    m_backend.flush();
}

void Logger::write_str(Level level, Str message)
{
    if (level < m_level)
    {
        return;
    }

    const auto time = time::SystemTime::now();
    m_backend.push(Record{time, level, message});
}

void Logger::write_fmt(Level level, const fmt::Args& args)
{
    if (level < m_level)
    {
        return;
    }

    char raw_buf[1024];
    auto buf = fmt::Buf{raw_buf};

    const auto time = time::SystemTime::now();
    fmt::Formatter{buf}.write_val(args);
    m_backend.push(Record{time, level, buf.as_str()});
}

}  // namespace ib::log
