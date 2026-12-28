// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/error.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "ib/alloc.hpp"
#include "toml_parser/span.hpp"

namespace ib::toml_parser
{

/// what the parser would have accepted
struct Expected
{
    enum class Kind : u8
    {
        Literal,
        Description,
    };

    Kind kind;
    Str text;

public:
    static constexpr auto literal(const char* s) -> Expected { return {Kind::Literal, Str{s}}; }

    static constexpr auto description(const char* s) -> Expected { return {Kind::Description, Str{s}}; }

    constexpr auto operator==(const Expected& other) const -> bool { return kind == other.kind && text == other.text; }
};

auto to_str(Expected::Kind kind) -> Str;

class ParseError
{
    Option<Span> m_context;
    Str m_static;
    String m_owned;
    Option<Slice<const Expected>> m_expected;
    Option<Span> m_unexpected;

public:
    /// `description` has to be a literal, or to live as long as the error otherwise. pass a `String` if it does not
    explicit ParseError(Str description) : m_static{description} {}

    explicit ParseError(const char* description) : m_static{description} {}

    explicit ParseError(String description) : m_owned{mem::move(description)} {}

    auto with_context(Span context) && -> ParseError;
    /// `expected` has to have static storage duration
    auto with_expected(Slice<const Expected> expected) && -> ParseError;
    auto with_unexpected(Span unexpected) && -> ParseError;

public:
    /// the range of the item that is wrong
    auto context() const -> Option<Span> { return m_context; }

    auto description() const IB_LIFETIMEBOUND -> Str { return m_owned.is_empty() ? m_static : m_owned.as_str(); }

    /// what would have been correct
    auto expected() const -> Option<Slice<const Expected>> { return m_expected; }

    /// the range that is wrong
    auto unexpected() const -> Option<Span> { return m_unexpected; }

    auto clone() const -> ParseError;

    auto operator==(const ParseError& other) const -> bool;

    /// moves the spans, for an error that is relative to a part of the source
    auto rebase_spans(usize offset) && -> ParseError;
};

/// receives the errors: anything with `report_error(ParseError)`, a callable, a `Vec<ParseError>` for all errors, an
/// `Option<ParseError>` for the first one, or `Ignore`
struct ErrorSink
{
    struct Impl;

    struct Vtbl
    {
        void (*report_error)(void*, ParseError);
    };

    template <typename X>
    static void report(X& x, ParseError error)
    {
        if constexpr (requires { x.report_error(mem::move(error)); })
        {
            x.report_error(mem::move(error));
        }
        else if constexpr (trait::same_<X, Vec<ParseError>>)
        {
            x.push(mem::move(error));
        }
        else if constexpr (trait::same_<X, Option<ParseError>>)
        {
            if (!x)
            {
                x = Option<ParseError>{mem::move(error)};
            }
        }
        else
        {
            x(mem::move(error));
        }
    }

    template <typename X>
    static constexpr auto VTBL = Vtbl{
        .report_error = [](void* x, ParseError error) { ErrorSink::report(*static_cast<X*>(x), mem::move(error)); },
    };
};

struct ErrorSink::Impl
{
    const Vtbl* m_vtbl;
    void* m_impl;

public:
    void report_error(ParseError error) { (m_vtbl->report_error)(m_impl, mem::move(error)); }
};

/// an `ErrorSink`, `StringBuilder` or `EventReceiver` that does nothing
struct Ignore
{
    static void report_error(const ParseError&) {}

    static void clear() {}

    static auto push_str(Str) -> bool { return true; }

    static auto push_char(char32_t) -> bool { return true; }
};

}  // namespace ib::toml_parser
