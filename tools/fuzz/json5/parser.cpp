// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// json5: any bytes, also ones that are not UTF-8

#include "ib/alloc.hpp"
#include "ib/collections.hpp"
#include "json5.hpp"

using namespace ib;

extern "C" int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    const auto text = Str{reinterpret_cast<const char*>(data), size};

    // skipping a value and reading it are not the same code
    const auto val = json5::from_str<serde::Content>(text);
    const auto ignored = json5::from_str<serde::IgnoredAny>(text);
    ib::assert_(val.is_ok() == ignored.is_ok(), "they do not agree");
    if (val.is_err())
    {
        const auto& error = *val.as_err();
        IB_DISCARD(string::format("{}", error));
        if (const auto pos = error.position())
        {
            ib::assert_(pos->line <= size && pos->column <= size, "the position is not in the text");
        }
    }
    return 0;
}
