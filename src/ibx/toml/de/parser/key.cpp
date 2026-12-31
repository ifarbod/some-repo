// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml/src/de/parser/key.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml/de/parser/parser.hpp"

namespace ib::toml::de::parser
{

static auto more_key(const Input& input) -> bool
{
    const auto first = input.peek();
    if (first && first->kind() == EventKind::Whitespace)
    {
        const auto second = input.peek(1);
        return second && second->kind() == EventKind::KeySep;
    }
    return first && first->kind() == EventKind::KeySep;
}

static void close_key(const Event*& key, KeyPath& result, Input& input)
{
    const auto event = mem::take(key);
    if (!event)
    {
        return;
    }
    auto decoded = DeString{};
    input.source().get(*event)->decode_key(decoded, input.errors());
    auto next = Spanned<DeString>{parser::to_range(event->span()), mem::move(decoded)};
    if (result.key)
    {
        result.path.push(mem::replace(*result.key, mem::move(next)));
    }
    else
    {
        result.key = Option<Spanned<DeString>>{mem::move(next)};
    }
}

auto on_key(const Event& key_event, Input& input) -> KeyPath
{
    auto result = KeyPath{};
    auto key = &key_event;
    if (more_key(input))
    {
        while (const auto event = input.next())
        {
            if (event->kind() == EventKind::SimpleKey)
            {
                key = event;
                if (!more_key(input))
                {
                    break;
                }
            }
            else if (event->kind() == EventKind::KeySep)
            {
                close_key(key, result, input);
            }
        }
    }
    close_key(key, result, input);

    if (input.recursion_limit() <= result.path.len())
    {
        input.report_error(ParseError{"recursion limit"});
        return {};
    }
    return result;
}

}  // namespace ib::toml::de::parser
