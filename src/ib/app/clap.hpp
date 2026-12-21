// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/alloc.hpp"

namespace ib::app
{

class IB_GSL_OWNER Clap
{
    struct Item;
    String m_name;
    String m_version;
    String m_author;
    String m_about;
    Vec<Item> m_items;

public:
    Clap(Str name);
    ~Clap();

    void set_author(Str s);
    void set_version(Str s);
    void set_about(Str s);
    void print_help() const;

    auto flag(Str name, Str help) IB_LIFETIMEBOUND -> Clap&;
    auto opt(Str name, Str help, Str val) IB_LIFETIMEBOUND -> Clap&;
    auto arg(Str name, Str help, Str val) IB_LIFETIMEBOUND -> Clap&;

public:
    auto get(Str name) const -> Option<Str>;
    auto get_flag(Str name) const -> Option<bool>;

public:
    struct Parser;
    auto parse(Slice<const Str> args) -> bool;
    auto parse_cmdline(i32 argc, const char* argv[]) -> bool;
};

}  // namespace ib::app
