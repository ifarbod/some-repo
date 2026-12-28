// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/tests/{decoder,encoder,encoder_pretty}_compliance.rs to the ib standard
// library (no STL). See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml/decoder.hpp"
#include "toml/testdata.hpp"
#include "toml_edit/testdata.hpp"

namespace ib::toml::test
{

// calls `f(path, input, files)` for the files of toml-test that are TOML 1.1, and for the ones of upstream, which are
// the same as in toml_edit
static auto for_each_file(Str prefix, auto&& f) -> usize
{
    auto count = usize{0};
    const auto visit = [&](Slice<const testdata::File> files, bool check_version)
    {
        for (const auto& file : files)
        {
            if (file.path.starts_with(prefix) && file.path.ends_with(".toml") &&
                (!check_version || toml_parser::testdata::is_toml_1_1(file.path)))
            {
                f(file.path, file.data, files);
                ++count;
            }
        }
    };
    visit(toml_parser::testdata::toml_test(), true);
    visit(toml_edit::testdata::fixtures(), false);
    return count;
}

static auto with_extension(Str path, Str extension) -> String
{
    auto res = String::from(path[{0, path.len() - Str{"toml"}.len()}]);
    res.push_str(extension);
    return res;
}

static auto expected_of(Str path, Slice<const testdata::File> files) -> Decoded
{
    return Decoded::from_json(toml_parser::testdata::find(files, with_extension(path, "json").as_str()));
}

/// every line ending is a `\n` in the snapshots, a lone `\r` as well
static auto with_lf(Str input) -> String
{
    auto res = String{};
    for (auto i = usize{0}; i < input.len(); ++i)
    {
        if (input[i] == '\r' && i + 1 < input.len() && input[i + 1] == '\n')
        {
            continue;
        }
        res.as_mut_vec().push(input[i] == '\r' ? u8('\n') : u8(input[i]));
    }
    return res;
}

/// the table, or every error
static auto decode(Str input) -> Result<Table, String>
{
    auto res = de::parse_table_recoverable(input);
    if (!res.errors.is_empty())
    {
        auto text = String{};
        for (const auto& error : res.errors)
        {
            text.push_str(text.is_empty() ? "" : "\n---\n");
            text.push_str(string::format("{}", error).as_str());
        }
        return text;
    }
    auto table = Deserializer{mem::move(res.value)}.deserialize<Table>();
    if (table.is_err())
    {
        auto error = table.unwrap_err_unchecked();
        error.set_input(Option<Str>{input});
        return string::format("{}", error);
    }
    return table.unwrap_unchecked();
}

IB_TEST(decoder_valid)
{
    const auto count = for_each_file("valid/",
        [](Str path, Str input, Slice<const testdata::File> files)
        {
            auto table = decode(input);
            ib::assert_(table.is_ok(), "{}: {}", path, table);
            to_decoded(*table.as_ok()).check(expected_of(path, files), path);
        });
    ib::assert_eq(count, 219U);
}

IB_TEST(decoder_invalid)
{
    const auto count = for_each_file("invalid/",
        [](Str path, Str input, Slice<const testdata::File>)
        {
            const auto expected =
                toml_parser::testdata::find(testdata::snapshots(), with_extension(path, "stderr").as_str());
            // the harness decodes the input first
            if (const auto error = str::validate_utf8(input.as_bytes()))
            {
                ib::assert_(string::format("{}", *error) == expected, "{}:\n{}\n{}", path, *error, expected);
                return;
            }
            const auto table = decode(input);
            ib::assert_(table.is_err(), "{}: it is accepted", path);
            const auto actual = with_lf(table.as_err()->as_str());
            ib::assert_(actual == expected, "{}:\n{}\n{}", path, actual, expected);
        });
    ib::assert_eq(count, testdata::snapshots().len());
}

static void check_encoder(auto encode)
{
    const auto count = for_each_file("valid/",
        [&](Str path, Str, Slice<const testdata::File> files)
        {
            const auto expected = expected_of(path, files);
            const auto value = from_decoded(expected);
            const auto text = encode(*value.as_table());
            auto table = decode(text.as_str());
            ib::assert_(table.is_ok(), "{}: {}\n{}", path, table, text);
            to_decoded(*table.as_ok()).check(expected, path);
            ib::assert_eq(encode(*table.as_ok()), text);
        });
    ib::assert_eq(count, 219U);
}

IB_TEST(encoder)
{
    check_encoder([](const Table& table) { return toml::to_string(table).unwrap(); });
}

IB_TEST(encoder_pretty)
{
    check_encoder([](const Table& table) { return toml::to_string_pretty(table).unwrap(); });
}

}  // namespace ib::toml::test
