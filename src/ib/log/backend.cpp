// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/log/backend.hpp"

#include "ib/io/stdio.hpp"
#include "ib/log/logger.hpp"

namespace ib::log
{

namespace detail
{
static auto level_str(Level level) -> Str
{
    switch (level)
    {
        case Level::Trace:
            return "[TRACE]";
        case Level::Debug:
            return "[DEBUG]";
        case Level::Info:
            return "[INFO] ";
        case Level::Warn:
            return "[WARN] ";
        case Level::Error:
            return "[ERROR]";
        case Level::Fatal:
            return "[FATAL]";
    }
    return "[INFO] ";
}

static auto time_str(time::SystemTime time) -> Str
{
    static thread_local char raw_buf[32];

    static thread_local auto buf = fmt::Buf{raw_buf};
    static thread_local auto prev_sec = u64{0};

    const auto secs = time.as_secs();
    const auto millis = time.subsec_millis();

    // write seconds, only when the seconds changed
    if (secs != prev_sec)
    {
        prev_sec = secs;
        buf.truncate(0);

        const auto t = time::DateTime::from_local(time);
        fmt::write(buf, "{04}-{02}-{02} {02}:{02}:{02}.000", t.year, t.month, t.day, t.hour, t.minute, t.second);
    }

    if (millis != 0 && buf.m_len > 3)
    {
        // drop the ".000" suffix (3 chars), then append the real millis
        buf.truncate(buf.m_len - 3);
        fmt::write(buf, "{03}", millis);
    }

    return buf.as_str();
}

static auto write_record(Slice<char> buf, const Record& record) -> Str
{
    const auto time_str = detail::time_str(record.m_time);
    const auto level_str = detail::level_str(record.m_level);

    auto out = fmt::Buf{buf};
    fmt::write(out, "{} {} {}\n", time_str, level_str, record.m_message);
    return Str{buf.m_ptr, out.m_len};
}

}  // namespace detail

void ConsoleBackend::push(const Record& record)
{
    char buf[1024];
    auto msg = detail::write_record(buf, record);
    io::Stdout().write_str(msg);
}

void ConsoleBackend::flush() {}  // the console handle is unbuffered, nothing to flush

FileBackend::FileBackend(fs::File file) : m_file{mem::move(file)} {}

FileBackend::~FileBackend() = default;

void FileBackend::push(const Record& record)
{
    char buf[1024];
    auto msg = detail::write_record(buf, record);
    static_cast<void>(m_file.write_str(msg));
}

void FileBackend::flush()
{
    static_cast<void>(m_file.flush());
}

void GlobalBackend::set_file(fs::File file)
{
    m_file = mem::move(file);
}

void GlobalBackend::push(const Record& record)
{
    char buf[1024];
    auto msg = detail::write_record(buf, record);

    if (!m_file)
    {
        io::Stdout().write_str(msg);
        return;
    }

    static_cast<void>(m_file->write_str(msg));
}

void GlobalBackend::flush()
{
    if (m_file)
    {
        static_cast<void>(m_file->flush());
    }
}

auto global() -> Logger&
{
    static auto backend = GlobalBackend{};
    static auto logger = Logger{backend};
    return logger;
}

}  // namespace ib::log
