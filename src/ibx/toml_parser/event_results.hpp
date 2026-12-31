// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/tests/testsuite/main.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/core/flt.hpp"
#include "toml_datetime.hpp"
#include "toml_parser/rust_debug.hpp"
#include "toml_parser/testdata.hpp"

/// what a parser reports, for the tests
namespace ib::toml_parser::test
{

struct EventResults
{
    Str input;
    Vec<Event> events;
    Vec<ParseError> errors;

public:
    explicit EventResults(Str source) : input{source} {}

    /// decodes everything there is to decode, to get those errors too
    void decode()
    {
        const auto source = Source{input};
        for (const auto& event : events)
        {
            const auto raw = source.get(event).unwrap();
            switch (event.kind())
            {
                case EventKind::SimpleKey:
                {
                    auto ignored = Ignore{};
                    raw.decode_key(ignored, errors);
                    break;
                }
                case EventKind::Comment:
                    raw.decode_comment(errors);
                    break;
                case EventKind::Newline:
                    raw.decode_newline(errors);
                    break;
                case EventKind::Scalar:
                    this->decode_scalar(raw);
                    break;
                default:
                    break;
            }
        }
    }

    /// the events cover the input
    void check_spans() const
    {
        if (events.is_empty())
        {
            return;
        }
        if (!detail::starts_with(input, "\xEF\xBB\xBF"))
        {
            ib::assert_eq(events[0].span().start(), usize{0});
        }
        for (auto i = usize{1}; i < events.len(); ++i)
        {
            ib::assert_(events[i - 1].span().end() == events[i].span().start(), "gap between {} {} and {} {} in {}",
                toml_parser::to_str(events[i - 1].kind()), events[i - 1].span(), toml_parser::to_str(events[i].kind()),
                events[i].span(), input);
        }
        ib::assert_eq(events[events.len() - 1].span().end(), input.len());
    }

    auto to_debug() const -> String
    {
        auto printer = rust_debug::Printer{};
        printer.name("EventResults");
        printer.group(" {", "}",
            [&]
            {
                printer.field("input", input);
                printer.field("events", events);
                printer.field("errors", errors);
            });
        return mem::move(printer).finish();
    }

private:
    void decode_scalar(const Raw& raw)
    {
        auto value = String{};
        const auto kind = raw.decode_scalar(value, errors);
        const auto check = [&](bool is_valid, const char* description)
        {
            if (!is_valid)
            {
                errors.push(ParseError{description}.with_context(Span{0, raw.len()}).with_unexpected(Span{0, 2}));
            }
        };
        switch (kind.kind)
        {
            case ScalarKind::String:
                break;
            case ScalarKind::Boolean:
                check(value == (kind.boolean ? Str{"true"} : Str{"false"}), "mismatched bool value");
                break;
            case ScalarKind::DateTime:
                check(toml_datetime::Datetime::from_str(value.as_str()).is_ok(), "failed to parse datetime");
                break;
            case ScalarKind::Float:
                check(flt::parse<f64>(value.as_str()).is_some(), "failed to parse f64");
                break;
            case ScalarKind::Integer:
                check(str::from_str_radix(value.as_str(), toml_parser::value(kind.radix)).is_some(),
                    "failed to parse i64");
                break;
        }
    }
};

inline void check_events(auto parse, Str input, Str snapshot)
{
    auto actual = EventResults{input};
    const auto tokens = Source{input}.lex().into_vec();
    parse(*tokens, Dyn<EventReceiver>{actual.events}, Dyn<ErrorSink>{actual.errors});
    actual.decode();

    ib::assert_eq(actual.to_debug(), testdata::find(testdata::snapshots(), snapshot));
    actual.check_spans();
    for (const auto& event : actual.events)
    {
        ib::assert_(event.kind() != EventKind::Error || !actual.errors.is_empty(), "there is no error");
    }
}

}  // namespace ib::toml_parser::test
