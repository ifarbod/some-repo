// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/src/parser/key.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_edit/parser/parser.hpp"

namespace ib::toml_edit::parser
{

namespace
{

auto more_key(const Input& input) -> bool
{
    const auto first = input.peek();
    if (first && first->kind() == EventKind::Whitespace)
    {
        const auto second = input.peek(1);
        return second && second->kind() == EventKind::KeySep;
    }
    return first && first->kind() == EventKind::KeySep;
}

struct State
{
    Input& input;
    KeyPath result{};
    Option<Span> prefix{};
    const Event* key;
    Option<Span> suffix{};

public:
    void whitespace(const Event& event) { (key ? suffix : prefix) = event.span(); }

    void close_key()
    {
        const auto event = mem::take(key);
        if (!event)
        {
            return;
        }
        const auto span = event->span();
        auto dotted_decor = Decor{parser::to_raw(mem::take(prefix).unwrap_or(span.before())),
            parser::to_raw(mem::take(suffix).unwrap_or(span.after()))};
        auto next = parser::on_simple_key(*event, input).with_dotted_decor(mem::move(dotted_decor));
        if (result.key)
        {
            result.path.push(mem::replace(*result.key, mem::move(next)));
        }
        else
        {
            result.key = Option<Key>{mem::move(next)};
        }
    }
};

}  // namespace

auto on_key(const Event& key_event, Input& input) -> KeyPath
{
    auto state = State{.input = input, .key = &key_event};
    if (more_key(input))
    {
        while (const auto event = input.next())
        {
            if (event->kind() == EventKind::SimpleKey)
            {
                state.key = event;
                if (!more_key(input))
                {
                    break;
                }
            }
            else if (event->kind() == EventKind::Whitespace)
            {
                state.whitespace(*event);
            }
            else if (event->kind() == EventKind::KeySep)
            {
                state.close_key();
            }
        }
    }
    state.close_key();

    if (input.recursion_limit() <= state.result.path.len())
    {
        input.report_error(ParseError{"recursion limit"});
        return {};
    }
    return mem::move(state.result);
}

auto on_simple_key(const Event& event, Input& input) -> Key
{
    auto key = String{};
    input.source().get(event)->decode_key(key, input.errors());
    return Key{mem::move(key)}.with_repr_unchecked(Repr::new_unchecked(parser::to_raw(event.span())));
}

}  // namespace ib::toml_edit::parser
