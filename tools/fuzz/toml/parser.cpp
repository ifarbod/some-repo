// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// the lexer, the parser and the decoder: spans are inside of the input, and any input ends

#include "ib/alloc.hpp"
#include "toml_parser.hpp"

using namespace ib;

extern "C" int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    const auto bytes = Slice<const u8>{data, size};
    if (str::validate_utf8(bytes))
    {
        return 0;
    }
    const auto source = toml_parser::Source{Str::from_utf8(bytes)};
    const auto tokens = source.lex().into_vec();
    // the byte order mark at the start is skipped
    auto end = Str::from_utf8(bytes).starts_with("\xEF\xBB\xBF") ? usize{3} : usize{0};
    for (const auto& token : *tokens)
    {
        // the tokens are the whole input, without gaps
        ib::assert_(token.span().start() == end, "a gap at {}", end);
        end = token.span().end();
    }
    ib::assert_(end == size, "the tokens end at {}", end);

    auto errors = Vec<toml_parser::ParseError>{};
    auto text = String{};
    auto receiver = [&](const toml_parser::Event& event)
    {
        const auto raw = source.get(event);
        ib::assert_(raw.is_some(), "an event is outside of the input");
        if (event.kind() == toml_parser::EventKind::Scalar)
        {
            IB_DISCARD((raw->decode_scalar(text, errors)));
        }
        else if (event.kind() == toml_parser::EventKind::SimpleKey)
        {
            raw->decode_key(text, errors);
        }
    };
    toml_parser::parse_document(*tokens, receiver, errors);
    return 0;
}
