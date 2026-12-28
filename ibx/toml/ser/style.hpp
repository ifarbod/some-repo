// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/ser/style.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml/ser/error.hpp"

namespace ib::toml::ser
{

struct Style
{
    /// the elements of an array with more than one have their own lines
    bool multiline_array = false;
};

namespace detail
{

/// the first error of a serializer and the ones that it has created
struct Status
{
    Option<Error> error{};

public:
    void fail(Error err)
    {
        if (!error)
        {
            error = Option<Error>{mem::move(err)};
        }
    }
};

}  // namespace detail

}  // namespace ib::toml::ser
