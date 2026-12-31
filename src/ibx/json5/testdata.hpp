// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "toml_parser/testdata.hpp"

/// the files in testdata/, which are compiled into the test program: see tools/json5/embed.py
namespace ib::json5::testdata
{

using toml_parser::testdata::File;

/// the official test suite, the extension of a file says what is expected
auto json5_tests() -> Slice<const File>;

/// the files of json5-rs' tests. a large one has several entries, with its parts
auto upstream() -> Slice<const File>;

}  // namespace ib::json5::testdata
