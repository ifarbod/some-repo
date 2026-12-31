// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/parser/event.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_parser/source.hpp"

namespace ib::toml_parser
{

enum class EventKind : u8
{
    StdTableOpen,
    StdTableClose,
    ArrayTableOpen,
    ArrayTableClose,
    InlineTableOpen,
    InlineTableClose,
    ArrayOpen,
    ArrayClose,
    SimpleKey,
    KeySep,
    KeyValSep,
    Scalar,
    ValueSep,
    Whitespace,
    Comment,
    Newline,
    Error,
};

/// the name of the enumerator, for debugging
auto to_str(EventKind kind) -> Str;
auto description(EventKind kind) -> Str;

class Event
{
    EventKind m_kind = EventKind::Error;
    Option<Encoding> m_encoding;
    Span m_span;

public:
    Event(EventKind kind, Option<Encoding> encoding, Span span) : m_kind{kind}, m_encoding{encoding}, m_span{span} {}

    auto kind() const -> EventKind { return m_kind; }

    /// only for `SimpleKey` and `Scalar`
    auto encoding() const -> Option<Encoding> { return m_encoding; }

    auto span() const -> Span { return m_span; }

    auto operator==(const Event& other) const -> bool
    {
        return m_kind == other.m_kind && m_encoding == other.m_encoding && m_span == other.m_span;
    }
};

/// receives the events of the parser: a class with functions named after the events, a callable that takes an `Event`,
/// a `Vec<Event>`, or `Ignore`.
///
/// the functions are
///
/// - `std_table_open`, `std_table_close`, `array_table_open`, `array_table_close`: the brackets of a table header
/// - `inline_table_open`, `array_open`: return whether to go on. the contents are reported as `error` if they do not
/// - `inline_table_close`, `array_close`
/// - `simple_key`, `scalar`: take an `Option<Encoding>` as well
/// - `key_sep`, `key_val_sep`, `value_sep`: the `.`, `=` and `,`
/// - `whitespace`, `comment`, `newline`
/// - `error`: a token that makes no sense, what is wrong with it is in an error
///
/// and take the `Span` of the event and a `Dyn<ErrorSink>`. a class may leave out the ones that it does not need, their
/// events are ignored
struct EventReceiver
{
    struct Impl;
    using Fn = void (*)(void*, Span, Dyn<ErrorSink>);
    using OpenFn = bool (*)(void*, Span, Dyn<ErrorSink>);
    using EncodedFn = void (*)(void*, Span, Option<Encoding>, Dyn<ErrorSink>);

    struct Vtbl
    {
        Fn std_table_open;
        Fn std_table_close;
        Fn array_table_open;
        Fn array_table_close;
        OpenFn inline_table_open;
        Fn inline_table_close;
        OpenFn array_open;
        Fn array_close;
        EncodedFn simple_key;
        Fn key_sep;
        Fn key_val_sep;
        EncodedFn scalar;
        Fn value_sep;
        Fn whitespace;
        Fn comment;
        Fn newline;
        Fn error;
    };

    /// for the receivers that are not a class with functions
    template <typename X>
    static void push(X& x, EventKind kind, Option<Encoding> encoding, Span span)
    {
        if constexpr (trait::same_<X, Vec<Event>>)
        {
            x.push(Event{kind, encoding, span});
        }
        else if constexpr (requires { x(Event{kind, encoding, span}); })
        {
            x(Event{kind, encoding, span});
        }
    }

#define IB_TOML_EVENT(NAME, KIND)                                                 \
    .NAME = [](void* p, Span span,                                                \
                [[maybe_unused]]                                                  \
                Dyn<ErrorSink>                                                    \
                    error)                                                        \
    {                                                                             \
        auto& x = *static_cast<X*>(p);                                            \
        if constexpr (requires(X& r, Span s, Dyn<ErrorSink> e) { r.NAME(s, e); }) \
        {                                                                         \
            x.NAME(span, error);                                                  \
        }                                                                         \
        else                                                                      \
        {                                                                         \
            EventReceiver::push(x, EventKind::KIND, {}, span);                    \
        }                                                                         \
    }
#define IB_TOML_OPEN_EVENT(NAME, KIND)                                            \
    .NAME = [](void* p, Span span,                                                \
                [[maybe_unused]]                                                  \
                Dyn<ErrorSink>                                                    \
                    error) -> bool                                                \
    {                                                                             \
        auto& x = *static_cast<X*>(p);                                            \
        if constexpr (requires(X& r, Span s, Dyn<ErrorSink> e) { r.NAME(s, e); }) \
        {                                                                         \
            return x.NAME(span, error);                                           \
        }                                                                         \
        else                                                                      \
        {                                                                         \
            EventReceiver::push(x, EventKind::KIND, {}, span);                    \
            return true;                                                          \
        }                                                                         \
    }
#define IB_TOML_ENCODED_EVENT(NAME, KIND)                                                                    \
    .NAME = [](void* p, Span span, Option<Encoding> encoding,                                                \
                [[maybe_unused]]                                                                             \
                Dyn<ErrorSink>                                                                               \
                    error)                                                                                   \
    {                                                                                                        \
        auto& x = *static_cast<X*>(p);                                                                       \
        if constexpr (requires(X& r, Span s, Option<Encoding> enc, Dyn<ErrorSink> e) { r.NAME(s, enc, e); }) \
        {                                                                                                    \
            x.NAME(span, encoding, error);                                                                   \
        }                                                                                                    \
        else                                                                                                 \
        {                                                                                                    \
            EventReceiver::push(x, EventKind::KIND, encoding, span);                                         \
        }                                                                                                    \
    }

    template <typename X>
    static constexpr auto VTBL = Vtbl{
        IB_TOML_EVENT(std_table_open, StdTableOpen),
        IB_TOML_EVENT(std_table_close, StdTableClose),
        IB_TOML_EVENT(array_table_open, ArrayTableOpen),
        IB_TOML_EVENT(array_table_close, ArrayTableClose),
        IB_TOML_OPEN_EVENT(inline_table_open, InlineTableOpen),
        IB_TOML_EVENT(inline_table_close, InlineTableClose),
        IB_TOML_OPEN_EVENT(array_open, ArrayOpen),
        IB_TOML_EVENT(array_close, ArrayClose),
        IB_TOML_ENCODED_EVENT(simple_key, SimpleKey),
        IB_TOML_EVENT(key_sep, KeySep),
        IB_TOML_EVENT(key_val_sep, KeyValSep),
        IB_TOML_ENCODED_EVENT(scalar, Scalar),
        IB_TOML_EVENT(value_sep, ValueSep),
        IB_TOML_EVENT(whitespace, Whitespace),
        IB_TOML_EVENT(comment, Comment),
        IB_TOML_EVENT(newline, Newline),
        IB_TOML_EVENT(error, Error),
    };

#undef IB_TOML_EVENT
#undef IB_TOML_OPEN_EVENT
#undef IB_TOML_ENCODED_EVENT
};

struct EventReceiver::Impl
{
    const Vtbl* m_vtbl;
    void* m_impl;

public:
    void std_table_open(Span span, Dyn<ErrorSink> error) { (m_vtbl->std_table_open)(m_impl, span, error); }

    void std_table_close(Span span, Dyn<ErrorSink> error) { (m_vtbl->std_table_close)(m_impl, span, error); }

    void array_table_open(Span span, Dyn<ErrorSink> error) { (m_vtbl->array_table_open)(m_impl, span, error); }

    void array_table_close(Span span, Dyn<ErrorSink> error) { (m_vtbl->array_table_close)(m_impl, span, error); }

    [[nodiscard]]
    auto inline_table_open(Span span, Dyn<ErrorSink> error) -> bool
    {
        return (m_vtbl->inline_table_open)(m_impl, span, error);
    }

    void inline_table_close(Span span, Dyn<ErrorSink> error) { (m_vtbl->inline_table_close)(m_impl, span, error); }

    [[nodiscard]]
    auto array_open(Span span, Dyn<ErrorSink> error) -> bool
    {
        return (m_vtbl->array_open)(m_impl, span, error);
    }

    void array_close(Span span, Dyn<ErrorSink> error) { (m_vtbl->array_close)(m_impl, span, error); }

    void simple_key(Span span, Option<Encoding> encoding, Dyn<ErrorSink> error)
    {
        (m_vtbl->simple_key)(m_impl, span, encoding, error);
    }

    void key_sep(Span span, Dyn<ErrorSink> error) { (m_vtbl->key_sep)(m_impl, span, error); }

    void key_val_sep(Span span, Dyn<ErrorSink> error) { (m_vtbl->key_val_sep)(m_impl, span, error); }

    void scalar(Span span, Option<Encoding> encoding, Dyn<ErrorSink> error)
    {
        (m_vtbl->scalar)(m_impl, span, encoding, error);
    }

    void value_sep(Span span, Dyn<ErrorSink> error) { (m_vtbl->value_sep)(m_impl, span, error); }

    void whitespace(Span span, Dyn<ErrorSink> error) { (m_vtbl->whitespace)(m_impl, span, error); }

    void comment(Span span, Dyn<ErrorSink> error) { (m_vtbl->comment)(m_impl, span, error); }

    void newline(Span span, Dyn<ErrorSink> error) { (m_vtbl->newline)(m_impl, span, error); }

    void error(Span span, Dyn<ErrorSink> error) { (m_vtbl->error)(m_impl, span, error); }
};

// `Dyn<EventReceiver>` has all the functions, so a receiver that adds something to another one derives from it and
// hides the ones it changes

/// checks the comments and the newlines, which are not decoded otherwise
class ValidateWhitespace : public Dyn<EventReceiver>
{
    using Base = Dyn<EventReceiver>;
    Source m_source;

public:
    ValidateWhitespace(Dyn<EventReceiver> receiver, Source source) : Base{receiver}, m_source{source} {}

    void comment(Span span, Dyn<ErrorSink> error);
    void newline(Span span, Dyn<ErrorSink> error);
};

/// limits how deep arrays, inline tables and dotted keys are nested. without it, the depth of a document is only
/// limited by the stack
class RecursionGuard : public Dyn<EventReceiver>
{
    using Base = Dyn<EventReceiver>;
    u32 m_max_depth;
    i64 m_depth = 0;
    u64 m_key_depth = 0;

public:
    RecursionGuard(Dyn<EventReceiver> receiver, u32 max_depth) : Base{receiver}, m_max_depth{max_depth} {}

    auto depth() const -> i64 { return m_depth; }

    void std_table_close(Span span, Dyn<ErrorSink> error);
    void array_table_close(Span span, Dyn<ErrorSink> error);
    auto inline_table_open(Span span, Dyn<ErrorSink> error) -> bool;
    void inline_table_close(Span span, Dyn<ErrorSink> error);
    auto array_open(Span span, Dyn<ErrorSink> error) -> bool;
    void array_close(Span span, Dyn<ErrorSink> error);
    void simple_key(Span span, Option<Encoding> encoding, Dyn<ErrorSink> error);
    void key_sep(Span span, Dyn<ErrorSink> error);
    void key_val_sep(Span span, Dyn<ErrorSink> error);

private:
    auto enter(bool allowed, Span span, Dyn<ErrorSink> error) -> bool;
};

}  // namespace ib::toml_parser
