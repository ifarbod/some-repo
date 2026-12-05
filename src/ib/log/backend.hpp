// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/fs/file.hpp"
#include "ib/log/logger.hpp"

namespace ib::log
{

class ConsoleBackend
{
public:
    void push(const Record& record);
    void flush();
};

class FileBackend
{
    fs::File m_file;

public:
    explicit FileBackend(fs::File file);
    ~FileBackend();

    FileBackend(FileBackend&&) = default;
    FileBackend& operator=(FileBackend&&) = default;

public:
    void push(const Record& record);
    void flush();
};

class GlobalBackend
{
    Option<fs::File> m_file;

public:
    void set_file(fs::File file);

    void push(const Record& record);
    void flush();
};

}  // namespace ib::log
