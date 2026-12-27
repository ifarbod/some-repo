// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::fs
{

class PathBuf;

struct IB_GSL_POINTER Path
{
    Str m_inn = {};

public:
    Path(const char* IB_NULLABLE s IB_LIFETIMEBOUND) : m_inn{s} {}
    Path(Str s IB_LIFETIMEBOUND) : m_inn{s} {}

    auto as_str() const -> Str;

    auto file_name() const -> Str;
    auto file_stem() const -> Str;
    auto extension() const -> Str;
    auto parent() const -> Path;

    auto join(Str path) const -> PathBuf;

public:
    auto exists() const -> bool;
    auto is_file() const -> bool;
    auto is_dir() const -> bool;

    auto is_root() const -> bool;
    auto is_absolute() const -> bool;
    auto is_relative() const -> bool;

public:
    // trait: ops::Eq
    auto operator==(const Path& p) const -> bool = default;

    // trait: fmt::Display
    void fmt(fmt::Formatter& f) const;
};

class IB_GSL_OWNER PathBuf
{
    String m_inn = {};

public:
    static auto from(String s) -> PathBuf;
    static auto from_str(Str s) -> PathBuf;

    auto as_path() const -> Path;
    auto as_str() const -> Str;

public:
    auto clone() const -> PathBuf;
    void clear();

    void push(Path path);
    auto pop() -> bool;

    void set_file_name(Str file_name);
    void set_extension(Str extension);

    auto join(Path path) const -> PathBuf;

public:
    // trait: deref<Path>
    auto operator*() const -> Path { return this->as_path(); }

    // trait: fmt::Display
    void fmt(auto& f) const { this->as_path().fmt(f); }
};

}  // namespace ib::fs
