// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// toml_edit: a document is written like it was read, and what is written is read as the same document

#include "ib/alloc.hpp"
#include "toml.hpp"
#include "toml_edit.hpp"

using namespace ib;

extern "C" int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    const auto bytes = Slice<const u8>{data, size};
    if (str::validate_utf8(bytes))
    {
        return 0;
    }
    const auto input = Str::from_utf8(bytes);
    const auto doc = toml_edit::DocumentMut::from_str(input);
    const auto table = toml::from_str<toml::Table>(input);
    ib::assert_(doc.is_ok() == table.is_ok(), "toml_edit: {}, toml: {}", doc.is_ok(), table.is_ok());
    if (doc.is_err())
    {
        ib::assert_(!string::format("{}", *doc.as_err()).is_empty(), "no message");
        return 0;
    }
    const auto text = doc.as_ok()->to_string();
    const auto again = toml_edit::DocumentMut::from_str(text.as_str());
    ib::assert_(again.is_ok(), "what is written is not TOML: {}", text);
    ib::assert_(again.as_ok()->to_string() == text, "it is not stable: {}", text);
    return 0;
}
