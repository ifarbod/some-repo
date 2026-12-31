// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "toml/decoder.hpp"
#include "toml/external/upstream.hpp"
#include "toml_parser/external.hpp"
#include "toml_parser/testdata.hpp"

/// the tests of toml11 and toml++
namespace ib::toml::test::external
{

static auto parse(Str input) -> Option<Decoded>
{
    if (str::validate_utf8(input.as_bytes()))
    {
        return {};
    }
    auto res = toml::from_str<Table>(input);
    return res.is_ok() ? Option<Decoded>{test::to_decoded(*res.as_ok())} : Option<Decoded>{};
}

static auto rewrite(Str input) -> Option<Decoded>
{
    return parse(toml::from_str<Table>(input).unwrap().to_string().as_str());
}

IB_TEST(toml11)
{
    toml_parser::testdata::check_external(toml_parser::testdata::toml11(), parse, rewrite);
}

IB_TEST(tomlplusplus)
{
    toml_parser::testdata::check_external(toml_parser::testdata::tomlplusplus(), parse, rewrite);
}

/// the same text and the same errors as Rust's `toml`, for every document of the toml-test suite
IB_TEST(upstream)
{
    if (Table::PRESERVES_ORDER)
    {
        return;
    }
    for (const auto& test : external::upstream_cases())
    {
        const auto input = toml_parser::testdata::find(toml_parser::testdata::toml_test(), test.path);
        const auto table = toml::from_str<Table>(input);
        ib::assert_(table.is_ok() == test.ok, "{}", test.path);
        if (!test.ok)
        {
            ib::assert_eq(string::format("{}", *table.as_err()), test.text);
            continue;
        }
        ib::assert_eq(toml::to_string(*table.as_ok()).unwrap(), test.text);
        ib::assert_eq(toml::to_string_pretty(*table.as_ok()).unwrap(), test.pretty);
    }
}

}  // namespace ib::toml::test::external
