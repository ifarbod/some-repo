// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/parser/document.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#pragma once

#include "toml_parser/parser/event.hpp"

namespace ib::toml_parser
{

// the parsers never stop at an error: they report it and go on, so that one pass finds all of them. the events cover
// all tokens, in order. what the events mean, like a key that is defined twice, is up to the receiver.
//
// `tokens` comes from `Source::lex`, with the `TokenKind::Eof` at the end

/// parses a whole document
void parse_document(Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error);
/// parses a key that may be dotted
void parse_key(Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error);
/// parses a key that is not dotted
void parse_simple_key(Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error);
void parse_value(Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error);

}  // namespace ib::toml_parser
