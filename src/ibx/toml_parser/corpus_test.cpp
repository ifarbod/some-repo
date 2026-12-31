// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "toml_parser/event_results.hpp"

namespace ib::toml_parser::test
{

// these parse, but they define something twice or in a way that is not allowed. that is up to what builds the
// document, see the compliance tests of toml_edit and toml
static constexpr const char* SEMANTIC[] = {
    "invalid/array/extend-defined-aot.toml",
    "invalid/array/extending-table.toml",
    "invalid/array/tables-01.toml",
    "invalid/array/tables-02.toml",
    "invalid/inline-table/duplicate-key-01.toml",
    "invalid/inline-table/duplicate-key-02.toml",
    "invalid/inline-table/duplicate-key-03.toml",
    "invalid/inline-table/duplicate-key-04.toml",
    "invalid/inline-table/overwrite-01.toml",
    "invalid/inline-table/overwrite-02.toml",
    "invalid/inline-table/overwrite-03.toml",
    "invalid/inline-table/overwrite-04.toml",
    "invalid/inline-table/overwrite-05.toml",
    "invalid/inline-table/overwrite-06.toml",
    "invalid/inline-table/overwrite-07.toml",
    "invalid/inline-table/overwrite-08.toml",
    "invalid/inline-table/overwrite-09.toml",
    "invalid/inline-table/overwrite-10.toml",
    "invalid/key/dotted-redefine-table-01.toml",
    "invalid/key/dotted-redefine-table-02.toml",
    "invalid/key/duplicate-keys-01.toml",
    "invalid/key/duplicate-keys-02.toml",
    "invalid/key/duplicate-keys-03.toml",
    "invalid/key/duplicate-keys-04.toml",
    "invalid/key/duplicate-keys-05.toml",
    "invalid/key/duplicate-keys-06.toml",
    "invalid/key/duplicate-keys-07.toml",
    "invalid/key/duplicate-keys-08.toml",
    "invalid/key/duplicate-keys-09.toml",
    "invalid/spec-1.1.0/common-46-0.toml",
    "invalid/spec-1.1.0/common-46-1.toml",
    "invalid/spec-1.1.0/common-49-0.toml",
    "invalid/spec-1.1.0/common-50-0.toml",
    "invalid/table/append-with-dotted-keys-01.toml",
    "invalid/table/append-with-dotted-keys-02.toml",
    "invalid/table/append-with-dotted-keys-03.toml",
    "invalid/table/append-with-dotted-keys-04.toml",
    "invalid/table/append-with-dotted-keys-05.toml",
    "invalid/table/append-with-dotted-keys-06.toml",
    "invalid/table/append-with-dotted-keys-07.toml",
    "invalid/table/append-with-dotted-keys-08.toml",
    "invalid/table/array-implicit.toml",
    "invalid/table/duplicate-key-01.toml",
    "invalid/table/duplicate-key-02.toml",
    "invalid/table/duplicate-key-03.toml",
    "invalid/table/duplicate-key-04.toml",
    "invalid/table/duplicate-key-05.toml",
    "invalid/table/duplicate-key-06.toml",
    "invalid/table/duplicate-key-07.toml",
    "invalid/table/duplicate-key-08.toml",
    "invalid/table/duplicate-key-09.toml",
    "invalid/table/duplicate-key-10.toml",
    "invalid/table/duplicate-key-11.toml",
    "invalid/table/duplicate-key-12.toml",
    "invalid/table/duplicate-key-13.toml",
    "invalid/table/duplicate-key-14.toml",
    "invalid/table/overwrite-array-in-parent.toml",
    "invalid/table/overwrite-bool-with-array.toml",
    "invalid/table/overwrite-with-deep-table.toml",
    "invalid/table/redefine-01.toml",
    "invalid/table/redefine-02.toml",
    "invalid/table/redefine-03.toml",
    "invalid/table/super-twice.toml",
};

static auto parse(Str input) -> EventResults
{
    auto res = EventResults{input};
    toml_parser::parse_document(*Source{input}.lex().into_vec(), res.events, res.errors);
    res.decode();
    return res;
}

IB_TEST(toml_test_valid)
{
    auto count = usize{0};
    for (const auto& file : testdata::toml_test())
    {
        if (!file.path.starts_with("valid/") || !file.path.ends_with(".toml") || !testdata::is_toml_1_1(file.path))
        {
            continue;
        }
        const auto res = parse(file.data);
        ib::assert_(res.errors.is_empty(), "{}: {}", file.path, rust_debug::to_string(res.errors));
        // only if there is no error: an array that is not closed ends in front of the last newline, for example
        res.check_spans();
        count += 1;
    }
    ib::assert_(count > 200, "only {} files", count);
}

IB_TEST(toml_test_invalid)
{
    auto count = usize{0};
    auto accepted = String{};
    for (const auto& file : testdata::toml_test())
    {
        if (!file.path.starts_with("invalid/") || !file.path.ends_with(".toml") || !testdata::is_toml_1_1(file.path))
        {
            continue;
        }
        count += 1;
        auto is_semantic = false;
        for (const auto path : SEMANTIC)
        {
            is_semantic |= file.path == path;
        }
        // a `Str` has to be UTF-8, which is checked when it is made
        const auto is_accepted =
            str::validate_utf8(file.data.as_bytes()).is_none() && parse(file.data).errors.is_empty();
        if (is_accepted != is_semantic)
        {
            accepted.push_str("\n    \"");
            accepted.push_str(file.path);
            accepted.push_str("\",");
        }
    }
    ib::assert_(count > 400, "only {} files", count);
    ib::assert_(accepted.is_empty(), "unexpected result: {}", accepted);
}

/// there is no memory needed if the tokens are in a buffer and the strings stay in the source
IB_TEST(no_allocation)
{
    static constexpr const char* INPUT =
        "a.'b' = [1, 2.5, { c = \"d\" }]\n[[e]] # f\ng = 1979-05-27 07:32:00Z\n= 1\n[h\ni = 'j\n";
    static auto s_count = usize{0};
    s_count = 0;
    const auto hook = alloc::Hook{
        .on_allocate = [](void*, alloc::Layout) { s_count += 1; },
    };

    Token buf[80];
    auto len = usize{0};
    auto events = usize{0};
    auto errors = usize{0};

    const auto old_hook = alloc::set_hook(&hook);
    const auto source = Source{INPUT};
    for (auto lexer = source.lex(); const auto token = lexer.next();)
    {
        buf[len++] = *token;
    }
    auto error = [&](const ParseError&) { errors += 1; };
    auto receiver = [&](const Event& event)
    {
        events += 1;
        auto output = Str{};
        const auto raw = source.get(event).unwrap();
        if (event.kind() == EventKind::SimpleKey)
        {
            raw.decode_key(output, error);
        }
        else if (event.kind() == EventKind::Scalar)
        {
            IB_DISCARD(raw.decode_scalar(output, error));
        }
    };
    toml_parser::parse_document(Slice<const Token>{buf, len}, receiver, error);
    alloc::set_hook(old_hook);

    ib::assert_eq(s_count, usize{0});
    ib::assert_eq(events > 40, true);
    ib::assert_eq(errors > 2, true);
}

}  // namespace ib::toml_parser::test
