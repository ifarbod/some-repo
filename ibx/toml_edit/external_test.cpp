// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "toml_edit/decoder.hpp"
#include "toml_parser/external.hpp"

/// the tests of toml11 and toml++
namespace ib::toml_edit::test::external
{

static auto parse(Str input) -> Option<Decoded>
{
    if (str::validate_utf8(input.as_bytes()))
    {
        return {};
    }
    auto res = DocumentMut::from_str(input);
    return res.is_ok() ? Option<Decoded>{test::to_decoded(res.as_ok()->as_table())} : Option<Decoded>{};
}

static auto rewrite(Str input) -> Option<Decoded>
{
    return parse(DocumentMut::from_str(input).unwrap().to_string().as_str());
}

IB_TEST(toml11)
{
    toml_parser::testdata::check_external(toml_parser::testdata::toml11(), parse, rewrite);
}

IB_TEST(tomlplusplus)
{
    toml_parser::testdata::check_external(toml_parser::testdata::tomlplusplus(), parse, rewrite);
}

}  // namespace ib::toml_edit::test::external
