// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/core.hpp"

/// the files in testdata/, which are compiled into the test program: see tools/toml/embed.py
namespace ib::toml_parser::testdata
{

struct File
{
    Str path;
    Str data;
};

/// the snapshots of the tests of toml_parser
auto snapshots() -> Slice<const File>;

/// the toml-test suite: `valid/**.toml` with the expected `.json`, and `invalid/**.toml`
auto toml_test() -> Slice<const File>;

/// a file that has to exist
inline auto find(Slice<const File> files, Str path) -> Str
{
    for (const auto& file : files)
    {
        if (file.path == path)
        {
            return file.data;
        }
    }
    ib::assert_(false, "there is no file {}", path);
    return {};
}

/// whether the toml-test suite uses a file for TOML 1.1
inline auto is_toml_1_1(Str path) -> bool
{
    auto list = testdata::find(testdata::toml_test(), "files-toml-1.1.0");
    while (const auto parts = list.split_once('\n'))
    {
        if (parts->get<0>() == path)
        {
            return true;
        }
        list = parts->get<1>();
    }
    return list == path;
}

}  // namespace ib::toml_parser::testdata
