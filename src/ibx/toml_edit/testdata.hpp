// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "toml_parser/testdata.hpp"

/// the files in testdata/, which are compiled into the test program: see tools/toml/embed.py
namespace ib::toml_edit::testdata
{

using toml_parser::testdata::File;

/// the errors of the invalid documents: `invalid/**.stderr`
auto snapshots() -> Slice<const File>;

/// more documents, like the ones of toml-test
auto fixtures() -> Slice<const File>;

}  // namespace ib::toml_edit::testdata
