// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/tests/{decoder,encoder}_compliance.rs to the ib standard library (no
// STL). See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_edit/decoder.hpp"
#include "toml_edit/testdata.hpp"

namespace ib::toml_edit::test
{

// calls `f(path, input)` for the files of toml-test that are TOML 1.1, and for the ones of upstream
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
    visit(testdata::fixtures(), false);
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

/// the writer drops the carriage returns that are not in a value
static auto without_cr(Str input) -> String
{
    auto res = String{};
    for (const auto c : input.as_bytes())
    {
        if (c != '\r')
        {
            res.as_mut_vec().push(c);
        }
    }
    return res;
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

IB_TEST(decoder_valid)
{
    const auto count = for_each_file("valid/",
        [](Str path, Str input, Slice<const testdata::File> files)
        {
            auto doc = DocumentMut::from_str(input);
            ib::assert_(doc.is_ok(), "{}: {}", path, doc);
            to_decoded(doc.as_ok()->as_table()).check(expected_of(path, files), path);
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
            auto doc = DocumentMut::from_str(input);
            ib::assert_(doc.is_err(), "{}: it is accepted", path);
            const auto actual = string::format("{}", *doc.as_err());
            ib::assert_(with_lf(actual.as_str()) == expected, "{}:\n{}\n{}", path, actual, expected);
        });
    ib::assert_eq(count, testdata::snapshots().len());
}

IB_TEST(encoder)
{
    for_each_file("valid/",
        [](Str path, Str, Slice<const testdata::File> files)
        {
            const auto expected = expected_of(path, files);
            auto root = Table{};
            expected.entries.iter().for_each(
                [&](const auto& x) { root.insert(x.template get<0>().as_str(), from_decoded(x.template get<1>())); });
            const auto text = DocumentMut{mem::move(root)}.to_string();

            auto doc = DocumentMut::from_str(text.as_str());
            ib::assert_(doc.is_ok(), "{}: {}\n{}", path, doc, text);
            to_decoded(doc.as_ok()->as_table()).check(expected, path);
        });
}

// a table has one key, that is written like the first one, and its dotted keys are written one after another. so these
// are not written as they were: `"a".b = 1` and `a . c = 2` become `"a".b = 1` and `"a". c = 2`
static constexpr const char* DIFFERENT_KEYS[] = {
    "valid/key/dotted-01.toml",
    "valid/key/dotted-02.toml",
    "valid/spec-1.1.0/common-7.toml",
    "valid/spec-1.1.0/common-9.toml",
    "valid/table/empty-name.toml",
    "valid/table/with-literal-string.toml",
    "valid/table/with-single-quotes.toml",
};

IB_TEST(round_trip)
{
    for_each_file("valid/",
        [](Str path, Str input, Slice<const testdata::File>)
        {
            const auto doc = DocumentMut::from_str(input).unwrap();
            const auto actual = doc.to_string();
            auto expected = without_cr(input);
            if (!expected.is_empty() && !expected.ends_with('\n') && !doc->is_empty() &&
                doc.trailing().as_str() == Option<Str>{Str{}})
            {
                expected.push_str("\n");
            }
            auto is_different = false;
            for (const auto x : DIFFERENT_KEYS)
            {
                is_different = is_different || path == x;
            }
            ib::assert_(
                (without_cr(actual.as_str()) == expected) != is_different, "{}:\n{}\n{}", path, actual, expected);
            to_decoded(doc.as_table())
                .check(to_decoded(DocumentMut::from_str(actual.as_str()).unwrap().as_table()), path);

            // it is stable
            const auto again = DocumentMut::from_str(actual.as_str()).unwrap().to_string();
            ib::assert_eq(again, actual);
            ib::assert_eq(doc.clone().to_string(), actual);
        });
}

}  // namespace ib::toml_edit::test
