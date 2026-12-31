// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "toml.hpp"

/// another name for the serde API of `toml`. upstream's crate has no code, it only points to `toml`
namespace ib::serde_toml
{

namespace de = toml::de;
namespace ser = toml::ser;

using toml::Table;
using toml::Value;

using de::from_slice;
using de::from_str;
using ser::to_string;
using ser::to_string_pretty;
using ser::to_vec;
using ser::to_writer;

}  // namespace ib::serde_toml
