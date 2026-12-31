// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "toml_parser/decoded.hpp"

/// the test cases of other TOML libraries
namespace ib::toml_parser::testdata
{

struct ExternalCase
{
    enum class Kind : u8
    {
        Rejected,
        Accepted,
        /// `expected` is the whole document, written like in the toml-test suite
        Document,
        /// `expected` has some values of the document, with their paths as the keys
        Paths,
    };

    /// the file and the line of the test
    Str name;
    Kind kind;
    Str input;
    Str expected;
};

auto toml11() -> Slice<const ExternalCase>;
auto tomlplusplus() -> Slice<const ExternalCase>;

/// `path` has a key or an index between the slashes
inline auto at_path(const Decoded& root, Str path) -> Option<const Decoded&>
{
    const auto* node = &root;
    while (true)
    {
        const auto end = path.find('/').unwrap_or(path.len());
        const auto part = path[{0, end}];
        if (node->kind == Decoded::Kind::Array)
        {
            const auto idx = part.parse<usize>().unwrap();
            if (idx >= node->items.len())
            {
                return {};
            }
            node = &node->items[idx];
        }
        else
        {
            const auto next = node->entries.get(part);
            if (!next)
            {
                return {};
            }
            node = &*next;
        }
        if (end == path.len())
        {
            return *node;
        }
        path = path[{end + 1, path.len()}];
    }
}

/// checks all cases, and shows all that fail. `parse(input)` returns the document as an `Option<Decoded>`, and
/// `Option<Decoded>` of the text that it is written as
inline void check_external(Slice<const ExternalCase> cases, auto&& parse, auto&& rewrite)
{
    auto failed = String{};
    const auto fail = [&](const ExternalCase& test, Str what)
    { failed.push_str(string::format("\n{}: {}\n{}", test.name, what, test.input).as_str()); };

    for (const auto& test : cases)
    {
        const Option<Decoded> actual = parse(test.input);
        if (actual.is_some() != (test.kind != ExternalCase::Kind::Rejected))
        {
            fail(test, actual ? "is accepted" : "is rejected");
            continue;
        }
        if (!actual)
        {
            continue;
        }
        if (test.kind == ExternalCase::Kind::Document)
        {
            actual->check(Decoded::from_json(test.expected), test.name);
        }
        if (test.kind == ExternalCase::Kind::Paths)
        {
            const auto expected = Decoded::from_json(test.expected);
            expected.entries.iter().for_each(
                [&](const auto& entry)
                {
                    const auto val = at_path(*actual, entry.template get<0>().as_str());
                    ib::assert_(val.is_some(), "{}: no {}", test.name, entry.template get<0>());
                    val->check(
                        entry.template get<1>(), string::format("{}: {}", test.name, entry.template get<0>()).as_str());
                });
        }
        const Option<Decoded> again = rewrite(test.input);
        ib::assert_(again.is_some(), "{}: what is written is not TOML", test.name);
        again->check(*actual, test.name);
    }
    ib::assert_(failed.is_empty(), "{}", failed);
}

}  // namespace ib::toml_parser::testdata
