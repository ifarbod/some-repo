// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/{toml_edit/src/error.rs,toml/src/de/error.rs} to the ib standard library (no
// STL). See docs/THIRD_PARTY.md.

#include "toml_parser/diagnostic.hpp"

#include "ib/core/fmt.hpp"

namespace ib::toml_parser
{

namespace
{

void push_literal(String& out, Str literal)
{
    if (literal == "\n")
    {
        out.push_str("newline");
        return;
    }
    if (literal == "`")
    {
        out.push_str("'`'");
        return;
    }

    auto is_control = true;
    for (const auto c : literal.as_bytes())
    {
        is_control = is_control && (c < 0x20 || c == 0x7F);
    }
    out.push_str("`");
    if (!is_control)
    {
        out.push_str(literal);
    }
    else
    {
        for (const auto c : literal.as_bytes())
        {
            switch (c)
            {
                case '\0':
                    out.push_str("\\0");
                    break;
                case '\t':
                    out.push_str("\\t");
                    break;
                case '\r':
                    out.push_str("\\r");
                    break;
                case '\n':
                    out.push_str("\\n");
                    break;
                default:
                    out.push_str(string::format("\\u{}{x}{}", "{", u32(c), "}").as_str());
                    break;
            }
        }
    }
    out.push_str("`");
}

struct Position
{
    usize line;
    usize column;
};

auto count_chars(Str s) -> usize
{
    auto res = usize{0};
    for (const auto c : s.as_bytes())
    {
        res += (c & 0xC0U) != 0x80U ? 1 : 0;
    }
    return res;
}

auto translate_position(Str input, usize idx) -> Position
{
    if (input.is_empty())
    {
        return {0, idx};
    }

    const auto safe_idx = cmp::min(idx, input.len() - 1);
    const auto column_offset = idx - safe_idx;
    auto line_start = safe_idx;
    while (line_start != 0 && input[line_start - 1] != '\n')
    {
        --line_start;
    }
    auto line = usize{0};
    for (const auto c : input[{0, line_start}].as_bytes())
    {
        line += c == '\n' ? 1 : 0;
    }

    const auto text = input[{line_start, safe_idx + 1}];
    const auto column = str::validate_utf8(text.as_bytes()).is_none() ? count_chars(text) - 1 : safe_idx - line_start;
    return {line, column + column_offset};
}

auto nth_line(Str input, usize idx) -> Str
{
    auto rest = input;
    for (; idx != 0; --idx)
    {
        const auto pos = rest.find('\n');
        if (!pos)
        {
            return {};
        }
        rest = rest[{*pos + 1, rest.len()}];
    }
    const auto end = rest.find('\n');
    return end ? rest[{0, *end}] : rest;
}

void push_repeated(String& out, Str s, usize count)
{
    for (auto i = usize{0}; i < count; ++i)
    {
        out.push_str(s);
    }
}

}  // namespace

Diagnostic::Diagnostic(Arc<String> input, const ParseError& error) : m_input{mem::move(input)}
{
    m_message.push_str(error.description());
    if (const auto expected = error.expected())
    {
        m_message.push_str(", expected ");
        if (expected->is_empty())
        {
            m_message.push_str("nothing");
        }
        auto is_first = true;
        for (const auto& item : *expected)
        {
            m_message.push_str(is_first ? "" : ", ");
            is_first = false;
            if (item.kind == Expected::Kind::Literal)
            {
                push_literal(m_message, item.text);
            }
            else
            {
                m_message.push_str(item.text);
            }
        }
    }
    if (const auto span = error.unexpected())
    {
        m_span = Range<usize>{span->start(), span->end()};
    }
}

auto Diagnostic::custom(String message, Option<Range<usize>> span) -> Diagnostic
{
    auto res = Diagnostic{};
    res.m_message = mem::move(message);
    res.m_span = span;
    return res;
}

auto Diagnostic::clone() const -> Diagnostic
{
    auto res = Diagnostic{};
    res.m_message = m_message.clone();
    res.m_input = m_input.clone();
    res.m_keys.reserve(m_keys.len());
    for (const auto& key : m_keys)
    {
        res.m_keys.push(key.clone());
    }
    res.m_span = m_span;
    return res;
}

auto Diagnostic::operator==(const Diagnostic& other) const -> bool
{
    const auto a = m_input.as_ptr();
    const auto b = other.m_input.as_ptr();
    const auto same_span =
        m_span ? other.m_span && m_span->m_start == other.m_span->m_start && m_span->m_end == other.m_span->m_end
               : !other.m_span;
    return same_span && m_message == other.m_message && m_keys.as_slice() == other.m_keys.as_slice() &&
           (a == b || (a && b && *a == *b));
}

void Diagnostic::add_key(String key)
{
    m_keys.insert(0, mem::move(key));
}

void Diagnostic::set_input(Option<Str> input)
{
    m_input = input ? Arc<String>::new_(String::from(*input)) : Arc<String>{};
}

auto Diagnostic::render(bool styled) const -> String
{
    const auto bold_red = Str{styled ? "\x1b[1m\x1b[31m" : ""};
    const auto bold_blue = Str{styled ? "\x1b[1m\x1b[34m" : ""};
    const auto reset = Str{styled ? "\x1b[0m" : ""};

    auto out = String{};
    const auto has_context = m_input.as_ptr() != nullptr && m_span.is_some();
    if (has_context)
    {
        const auto input = m_input->as_str();
        const auto [line, column] = translate_position(input, m_span->m_start);
        const auto line_num = string::format("{}", line + 1);
        const auto content = nth_line(input, line);
        // it may go one past the line
        const auto max_len = content.len() > column ? content.len() - column : 0;
        const auto highlight_len = cmp::max(cmp::min(m_span->len(), max_len), usize{1});

        out.push_str(bold_red);
        out.push_str("TOML parse error at line ");
        out.push_str(line_num.as_str());
        out.push_str(string::format(", column {}", column + 1).as_str());
        out.push_str(reset);
        out.push_str("\n");

        push_repeated(out, " ", line_num.len() + 1);
        out.push_str(bold_blue);
        out.push_str("|");
        out.push_str(reset);
        out.push_str("\n");

        out.push_str(bold_blue);
        out.push_str(line_num.as_str());
        out.push_str(" |");
        out.push_str(reset);
        out.push_str(" ");
        out.push_str(content);
        out.push_str("\n");

        push_repeated(out, " ", line_num.len() + 1);
        out.push_str(bold_blue);
        out.push_str("|");
        out.push_str(reset);
        push_repeated(out, " ", column + 1);
        out.push_str(bold_red);
        push_repeated(out, "^", highlight_len);
        out.push_str(reset);
        out.push_str("\n");
    }
    out.push_str(m_message.as_str());
    out.push_str("\n");
    if (!has_context && !m_keys.is_empty())
    {
        out.push_str("in `");
        auto is_first = true;
        for (const auto& key : m_keys)
        {
            out.push_str(is_first ? "" : ".");
            is_first = false;
            out.push_str(key.as_str());
        }
        out.push_str("`\n");
    }
    return out;
}

void DiagnosticSink::report_error(const ParseError& error)
{
    if (m_only_first && !m_errors.is_empty())
    {
        return;
    }
    if (m_input.as_ptr() == nullptr)
    {
        m_input = Arc<String>::new_(String::from(m_source.input()));
    }
    m_errors.push(Diagnostic{m_input.clone(), error});
}

}  // namespace ib::toml_parser
