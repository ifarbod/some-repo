// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_parser/src/parser/document.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "toml_parser/parser/document.hpp"

namespace ib::toml_parser
{

static constexpr Expected EXPECT_KEY[] = {Expected::description("key")};
static constexpr Expected EXPECT_VALUE[] = {Expected::description("value")};
static constexpr Expected EXPECT_VALUE_OR_CLOSE[] = {Expected::description("value"), Expected::literal("]")};
static constexpr Expected EXPECT_EQUALS[] = {Expected::literal("=")};
static constexpr Expected EXPECT_COMMA[] = {Expected::literal(",")};
static constexpr Expected EXPECT_LEFT_SQUARE[] = {Expected::literal("[")};
static constexpr Expected EXPECT_RIGHT_SQUARE[] = {Expected::literal("]")};
static constexpr Expected EXPECT_RIGHT_SQUARES[] = {Expected::literal("]]")};
static constexpr Expected EXPECT_LEFT_CURLY[] = {Expected::literal("{")};
static constexpr Expected EXPECT_RIGHT_CURLY[] = {Expected::literal("}")};
static constexpr Expected EXPECT_NEWLINE[] = {Expected::literal("\n")};
static constexpr Expected EXPECT_NEWLINE_OR_COMMENT[] = {Expected::literal("\n"), Expected::literal("#")};
static constexpr Expected EXPECT_SIMPLE_KEY[] = {
    Expected::description("literal string"),
    Expected::description("basic string"),
    Expected::description("unquoted string"),
};

namespace
{

class Parser
{
    const Token* m_start;
    const Token* m_pos;
    const Token* m_end;
    Dyn<EventReceiver> m_receiver;
    Dyn<ErrorSink> m_error;

public:
    Parser(Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
        : m_start{tokens.ptr()}
        , m_pos{tokens.ptr()}
        , m_end{tokens.ptr() + tokens.len()}
        , m_receiver{receiver}
        , m_error{error}
    {
    }

    void document();
    auto key(const char* invalid_description) -> bool;
    void simple_key(const char* invalid_description);
    void value();
    void eof();

private:
    void on_table(const Token& open_token);
    void on_expression_key(const Token& key_token);
    void on_expression_dot(const Token& dot_token);
    void on_expression_equals(const char* missing_description);
    void on_expression_key_val_sep(const Token& eq_token);
    auto opt_dot_keys() -> bool;
    void on_scalar(const Token& scalar);
    void on_array_open(const Token& array_open);
    void on_inline_table_open(const Token& table_open);
    void on_missing_inline_table_open(const Token& close_token);
    void on_missing_array_open(const Token& close_token);

    void opt_whitespace();
    void ws_comment_newline();
    void on_comment(const Token& comment_token);
    void ignore_to_newline();
    auto ignore_to_value_close(TokenKind closing_kind) -> Option<Span>;
    void on_missing_key(const Token& token, const char* invalid_description);
    void on_missing(const Token& token, const char* description, Slice<const Expected> expected);

private:
    auto next_token() -> const Token* { return m_pos == m_end ? nullptr : m_pos++; }

    auto next_token_if(TokenKind kind) -> const Token*
    {
        return m_pos != m_end && m_pos->kind() == kind ? m_pos++ : nullptr;
    }

    /// puts the last token back
    void unread() { --m_pos; }

    /// the last token that is not trivia
    auto previous_span() const -> Span
    {
        for (auto p = m_pos; p != m_start;)
        {
            --p;
            switch (p->kind())
            {
                case TokenKind::Whitespace:
                case TokenKind::Comment:
                case TokenKind::Newline:
                case TokenKind::Eof:
                    break;
                default:
                    return p->span();
            }
        }
        return {};
    }

    void report(const char* description, Slice<const Expected> expected, Span context, Span unexpected)
    {
        m_error.report_error(
            ParseError{description}.with_context(context).with_expected(expected).with_unexpected(unexpected));
    }

    void fake_key(Span span) { m_receiver.simple_key(span, {}, m_error); }

    void fake_string(Span span) { m_receiver.scalar(span, Encoding::LiteralString, m_error); }
};

void Parser::document()
{
    while (const auto token = this->next_token())
    {
        switch (token->kind())
        {
            case TokenKind::LeftSquareBracket:
                this->on_table(*token);
                break;
            case TokenKind::RightSquareBracket:
                this->on_missing(*token, "missing table open", EXPECT_LEFT_SQUARE);
                break;
            case TokenKind::LiteralString:
            case TokenKind::BasicString:
            case TokenKind::MlLiteralString:
            case TokenKind::MlBasicString:
            case TokenKind::Atom:
                this->on_expression_key(*token);
                break;
            case TokenKind::Equals:
                this->fake_key(token->span().before());
                this->on_expression_key_val_sep(*token);
                break;
            case TokenKind::Dot:
                this->on_expression_dot(*token);
                break;
            case TokenKind::Comma:
            case TokenKind::RightCurlyBracket:
            case TokenKind::LeftCurlyBracket:
                this->on_missing(*token, "invalid key-value pair", EXPECT_KEY);
                break;
            case TokenKind::Whitespace:
                m_receiver.whitespace(token->span(), m_error);
                break;
            case TokenKind::Newline:
                m_receiver.newline(token->span(), m_error);
                break;
            case TokenKind::Comment:
                this->on_comment(*token);
                break;
            case TokenKind::Eof:
                return;
        }
    }
}

/// `[key]` or `[[key]]`, up to the end of the line
void Parser::on_table(const Token& open_token)
{
    const auto second_open_token = this->next_token_if(TokenKind::LeftSquareBracket);
    const auto is_array_table = second_open_token != nullptr;
    if (is_array_table)
    {
        m_receiver.array_table_open(open_token.span().append(second_open_token->span()), m_error);
    }
    else
    {
        m_receiver.std_table_open(open_token.span(), m_error);
    }

    this->opt_whitespace();
    const auto valid_key = this->key("invalid table");
    this->opt_whitespace();

    auto success = false;
    if (const auto close_token = this->next_token_if(TokenKind::RightSquareBracket))
    {
        if (!is_array_table)
        {
            m_receiver.std_table_close(close_token->span(), m_error);
            success = true;
        }
        else if (const auto second_close_token = this->next_token_if(TokenKind::RightSquareBracket))
        {
            m_receiver.array_table_close(close_token->span().append(second_close_token->span()), m_error);
            success = true;
        }
        else
        {
            this->report("unclosed array table", EXPECT_RIGHT_SQUARE, open_token.span().append(close_token->span()),
                close_token->span().after());
        }
    }
    else if (valid_key)
    {
        auto last_key_token = m_pos - 1;
        while (last_key_token != m_start && last_key_token->kind() == TokenKind::Whitespace)
        {
            --last_key_token;
        }
        const auto context = open_token.span().append(last_key_token->span());
        const auto unexpected = last_key_token->span().after();
        if (is_array_table)
        {
            this->report("unclosed array table", EXPECT_RIGHT_SQUARES, context, unexpected);
        }
        else
        {
            this->report("unclosed table", EXPECT_RIGHT_SQUARE, context, unexpected);
        }
    }

    if (success)
    {
        this->ws_comment_newline();
    }
    else
    {
        this->ignore_to_newline();
    }
}

/// a dotted key. returns whether it is complete
auto Parser::key(const char* invalid_description) -> bool
{
    while (const auto token = this->next_token())
    {
        switch (token->kind())
        {
            case TokenKind::RightSquareBracket:
            case TokenKind::Comment:
            case TokenKind::Equals:
            case TokenKind::Comma:
            case TokenKind::LeftSquareBracket:
            case TokenKind::LeftCurlyBracket:
            case TokenKind::RightCurlyBracket:
            case TokenKind::Newline:
            case TokenKind::Eof:
                this->fake_key(token->span().before());
                this->unread();
                return false;
            case TokenKind::Whitespace:
                m_receiver.whitespace(token->span(), m_error);
                break;
            case TokenKind::Dot:
                this->fake_key(token->span().before());
                m_receiver.key_sep(token->span(), m_error);
                break;
            case TokenKind::LiteralString:
            case TokenKind::BasicString:
            case TokenKind::MlLiteralString:
            case TokenKind::MlBasicString:
            case TokenKind::Atom:
                m_receiver.simple_key(token->span(), token->encoding(), m_error);
                return this->opt_dot_keys();
        }
    }

    const auto previous = this->previous_span();
    this->report(invalid_description, EXPECT_KEY, previous, previous.after());
    return false;
}

/// `key = value`, where `key` is already read
void Parser::on_expression_key(const Token& key_token)
{
    m_receiver.simple_key(key_token.span(), key_token.encoding(), m_error);
    this->on_expression_equals("key with no value");
}

/// `.key = value`, the first key is missing
void Parser::on_expression_dot(const Token& dot_token)
{
    this->fake_key(dot_token.span().before());
    this->unread();
    this->on_expression_equals("missing value for key");
}

void Parser::on_expression_equals(const char* missing_description)
{
    this->opt_dot_keys();
    this->opt_whitespace();

    if (const auto eq_token = this->next_token_if(TokenKind::Equals))
    {
        return this->on_expression_key_val_sep(*eq_token);
    }
    if (m_pos != m_end)
    {
        const auto span = m_pos->span().before();
        this->report(missing_description, EXPECT_EQUALS, span, span);
    }
    this->ignore_to_newline();
}

void Parser::on_expression_key_val_sep(const Token& eq_token)
{
    m_receiver.key_val_sep(eq_token.span(), m_error);
    this->opt_whitespace();
    this->value();
    this->ws_comment_newline();
}

void Parser::simple_key(const char* invalid_description)
{
    const auto token = this->next_token();
    if (token == nullptr)
    {
        const auto previous = this->previous_span();
        return this->report(invalid_description, EXPECT_KEY, previous, previous.after());
    }

    switch (token->kind())
    {
        case TokenKind::Dot:
        case TokenKind::RightSquareBracket:
        case TokenKind::Comment:
        case TokenKind::Equals:
        case TokenKind::Comma:
        case TokenKind::LeftSquareBracket:
        case TokenKind::LeftCurlyBracket:
        case TokenKind::RightCurlyBracket:
        case TokenKind::Newline:
        case TokenKind::Eof:
        case TokenKind::Whitespace:
            return this->on_missing_key(*token, invalid_description);
        case TokenKind::MlLiteralString:
        case TokenKind::MlBasicString:
            this->report(invalid_description, EXPECT_SIMPLE_KEY, token->span(), token->span());
            break;
        case TokenKind::LiteralString:
        case TokenKind::BasicString:
        case TokenKind::Atom:
            break;
    }
    m_receiver.simple_key(token->span(), token->encoding(), m_error);
}

/// the rest of a dotted key. returns whether it is complete
auto Parser::opt_dot_keys() -> bool
{
    this->opt_whitespace();

    while (const auto dot_token = this->next_token_if(TokenKind::Dot))
    {
        m_receiver.key_sep(dot_token->span(), m_error);

        auto found_key = false;
        while (!found_key)
        {
            const auto token = this->next_token();
            if (token == nullptr)
            {
                this->fake_key(dot_token->span().after());
                break;
            }
            switch (token->kind())
            {
                case TokenKind::Equals:
                case TokenKind::Comma:
                case TokenKind::LeftSquareBracket:
                case TokenKind::RightSquareBracket:
                case TokenKind::LeftCurlyBracket:
                case TokenKind::RightCurlyBracket:
                case TokenKind::Comment:
                case TokenKind::Newline:
                case TokenKind::Eof:
                    this->fake_key(token->span().before());
                    this->unread();
                    return false;
                case TokenKind::Whitespace:
                    m_receiver.whitespace(token->span(), m_error);
                    break;
                case TokenKind::Dot:
                    this->fake_key(token->span().before());
                    m_receiver.key_sep(token->span(), m_error);
                    break;
                case TokenKind::LiteralString:
                case TokenKind::BasicString:
                case TokenKind::MlLiteralString:
                case TokenKind::MlBasicString:
                case TokenKind::Atom:
                    m_receiver.simple_key(token->span(), token->encoding(), m_error);
                    this->opt_whitespace();
                    found_key = true;
                    break;
            }
        }
    }
    return true;
}

void Parser::value()
{
    auto token = this->next_token();
    while (token != nullptr && token->kind() == TokenKind::Equals)
    {
        this->report("extra `=`", {}, token->span(), token->span());
        m_receiver.error(token->span(), m_error);
        token = this->next_token();
    }
    if (token == nullptr)
    {
        const auto previous = this->previous_span();
        return this->report("missing value", EXPECT_VALUE, previous, previous.after());
    }

    switch (token->kind())
    {
        case TokenKind::Comment:
        case TokenKind::Comma:
        case TokenKind::Newline:
        case TokenKind::Eof:
        case TokenKind::Whitespace:
            m_receiver.scalar(token->span().before(), {}, m_error);
            this->unread();
            break;
        case TokenKind::Equals:  // skipped above
            break;
        case TokenKind::LeftCurlyBracket:
            this->on_inline_table_open(*token);
            break;
        case TokenKind::RightCurlyBracket:
            this->on_missing_inline_table_open(*token);
            break;
        case TokenKind::LeftSquareBracket:
            this->on_array_open(*token);
            break;
        case TokenKind::RightSquareBracket:
            this->on_missing_array_open(*token);
            break;
        case TokenKind::LiteralString:
        case TokenKind::BasicString:
        case TokenKind::MlLiteralString:
        case TokenKind::MlBasicString:
        case TokenKind::Dot:
        case TokenKind::Atom:
            this->on_scalar(*token);
            break;
    }
}

void Parser::on_missing_inline_table_open(const Token& close_token)
{
    const auto before = close_token.span().before();
    this->report("missing inline table opening", EXPECT_LEFT_CURLY, close_token.span(), before);
    IB_DISCARD(m_receiver.inline_table_open(before, m_error));
    m_receiver.inline_table_close(close_token.span(), m_error);
}

void Parser::on_missing_array_open(const Token& close_token)
{
    const auto before = close_token.span().before();
    this->report("missing array opening", EXPECT_LEFT_SQUARE, close_token.span(), before);
    IB_DISCARD(m_receiver.array_open(before, m_error));
    m_receiver.array_close(close_token.span(), m_error);
}

/// a scalar may be made of many tokens: `1.5`, or `1979-05-27 07:32:00`
void Parser::on_scalar(const Token& scalar)
{
    auto span = scalar.span();
    if (scalar.kind() == TokenKind::Dot || scalar.kind() == TokenKind::Atom)
    {
        while (m_pos != m_end)
        {
            const auto kind = m_pos->kind();
            if (kind == TokenKind::Dot || kind == TokenKind::Atom)
            {
                span = span.append(m_pos->span());
                m_pos += 1;
            }
            else if (kind == TokenKind::Whitespace && m_end - m_pos > 1 && m_pos[1].kind() == TokenKind::Atom)
            {
                span = span.append(m_pos[1].span());
                m_pos += 2;
            }
            else
            {
                break;
            }
        }
    }
    m_receiver.scalar(span, scalar.encoding(), m_error);
}

void Parser::on_array_open(const Token& array_open)
{
    if (!m_receiver.array_open(array_open.span(), m_error))
    {
        if (const auto span = this->ignore_to_value_close(TokenKind::RightSquareBracket))
        {
            m_receiver.array_close(*span, m_error);
        }
        return;
    }

    auto needs_comma = false;
    const auto before_value = [&](const Token& token)
    {
        if (needs_comma)
        {
            const auto before = token.span().before();
            this->report("missing comma between array elements", EXPECT_COMMA, array_open.span(), before);
            m_receiver.value_sep(before, m_error);
        }
        needs_comma = true;
    };

    auto token = this->next_token();
    for (; token != nullptr && token->kind() != TokenKind::Eof; token = this->next_token())
    {
        switch (token->kind())
        {
            case TokenKind::Comment:
                this->on_comment(*token);
                break;
            case TokenKind::Whitespace:
                m_receiver.whitespace(token->span(), m_error);
                break;
            case TokenKind::Newline:
                m_receiver.newline(token->span(), m_error);
                break;
            case TokenKind::Eof:  // ends the loop
                break;
            case TokenKind::Comma:
                if (needs_comma)
                {
                    m_receiver.value_sep(token->span(), m_error);
                    needs_comma = false;
                }
                else
                {
                    this->report("extra comma in array", EXPECT_VALUE, array_open.span(), token->span());
                    m_receiver.error(token->span(), m_error);
                }
                break;
            case TokenKind::Equals:
                this->report("unexpected `=` in array", EXPECT_VALUE_OR_CLOSE, array_open.span(), token->span());
                m_receiver.error(token->span(), m_error);
                break;
            case TokenKind::LeftCurlyBracket:
                before_value(*token);
                this->on_inline_table_open(*token);
                break;
            case TokenKind::RightCurlyBracket:
                before_value(*token);
                this->on_missing_inline_table_open(*token);
                break;
            case TokenKind::LeftSquareBracket:
                before_value(*token);
                this->on_array_open(*token);
                break;
            case TokenKind::RightSquareBracket:
                return m_receiver.array_close(token->span(), m_error);
            case TokenKind::LiteralString:
            case TokenKind::BasicString:
            case TokenKind::MlLiteralString:
            case TokenKind::MlBasicString:
            case TokenKind::Dot:
            case TokenKind::Atom:
                before_value(*token);
                this->on_scalar(*token);
                break;
        }
    }

    const auto after = this->previous_span().after();
    this->report("unclosed array", EXPECT_RIGHT_SQUARE, array_open.span(), after);
    m_receiver.array_close(after, m_error);
}

void Parser::on_inline_table_open(const Token& table_open)
{
    if (!m_receiver.inline_table_open(table_open.span(), m_error))
    {
        if (const auto span = this->ignore_to_value_close(TokenKind::RightCurlyBracket))
        {
            m_receiver.inline_table_close(*span, m_error);
        }
        return;
    }

    enum class State : u8
    {
        NeedsKey,
        NeedsEquals,
        NeedsValue,
        NeedsComma,
    };
    auto state = State::NeedsKey;

    const auto expected = [&]() -> Slice<const Expected>
    {
        switch (state)
        {
            case State::NeedsKey:
                return EXPECT_KEY;
            case State::NeedsEquals:
                return EXPECT_EQUALS;
            case State::NeedsValue:
                return EXPECT_VALUE;
            case State::NeedsComma:
                return EXPECT_COMMA;
        }
        return {};
    };
    const auto report = [&](const char* description, const Token& token)
    { this->report(description, expected(), table_open.span(), token.span().before()); };

    // what is missing at the end of the table
    const auto complete = [&](Span span)
    {
        if (state == State::NeedsEquals)
        {
            m_receiver.key_val_sep(span, m_error);
        }
        if (state == State::NeedsEquals || state == State::NeedsValue)
        {
            this->fake_string(span);
        }
    };
    const auto on_key = [&](const Token& token)
    {
        if (token.kind() == TokenKind::Dot)
        {
            this->fake_key(token.span().before());
            this->unread();
        }
        else
        {
            m_receiver.simple_key(token.span(), token.encoding(), m_error);
        }
        this->opt_dot_keys();
        state = State::NeedsEquals;
    };
    // an array or an inline table. returns whether there may be one here
    const auto before_nested = [&](const Token& token, TokenKind closing_kind) -> bool
    {
        if (state == State::NeedsKey || state == State::NeedsComma)
        {
            report("missing key for inline table element", token);
            m_receiver.error(token.span(), m_error);
            if (const auto span = this->ignore_to_value_close(closing_kind))
            {
                m_receiver.error(*span, m_error);
            }
            return false;
        }
        if (state == State::NeedsEquals)
        {
            report("missing assignment between key-value pairs", token);
        }
        state = State::NeedsComma;
        return true;
    };

    auto token = this->next_token();
    for (; token != nullptr && token->kind() != TokenKind::Eof; token = this->next_token())
    {
        switch (token->kind())
        {
            case TokenKind::Comment:
                this->on_comment(*token);
                break;
            case TokenKind::Whitespace:
                m_receiver.whitespace(token->span(), m_error);
                break;
            case TokenKind::Newline:
                m_receiver.newline(token->span(), m_error);
                break;
            case TokenKind::Eof:  // ends the loop
                break;
            case TokenKind::Comma:
                if (state == State::NeedsComma)
                {
                    m_receiver.value_sep(token->span(), m_error);
                    state = State::NeedsKey;
                }
                else
                {
                    report("extra comma in inline table", *token);
                    m_receiver.error(token->span(), m_error);
                }
                break;
            case TokenKind::Equals:
                if (state == State::NeedsKey || state == State::NeedsEquals)
                {
                    if (state == State::NeedsKey)
                    {
                        this->fake_key(token->span().before());
                    }
                    m_receiver.key_val_sep(token->span(), m_error);
                    state = State::NeedsValue;
                }
                else
                {
                    report("extra assignment between key-value pairs", *token);
                    m_receiver.error(token->span(), m_error);
                }
                break;
            case TokenKind::LeftCurlyBracket:
                if (before_nested(*token, TokenKind::RightCurlyBracket))
                {
                    this->on_inline_table_open(*token);
                }
                break;
            case TokenKind::RightCurlyBracket:
                complete(token->span().before());
                return m_receiver.inline_table_close(token->span(), m_error);
            case TokenKind::LeftSquareBracket:
                if (before_nested(*token, TokenKind::RightSquareBracket))
                {
                    this->on_array_open(*token);
                }
                break;
            case TokenKind::RightSquareBracket:
                if (state == State::NeedsValue)
                {
                    this->on_missing_array_open(*token);
                    state = State::NeedsComma;
                }
                else
                {
                    report("invalid inline table element", *token);
                    m_receiver.error(token->span(), m_error);
                }
                break;
            case TokenKind::LiteralString:
            case TokenKind::BasicString:
            case TokenKind::MlLiteralString:
            case TokenKind::MlBasicString:
            case TokenKind::Dot:
            case TokenKind::Atom:
                switch (state)
                {
                    case State::NeedsComma:
                        report("missing comma between key-value pairs", *token);
                        on_key(*token);
                        break;
                    case State::NeedsKey:
                        on_key(*token);
                        break;
                    case State::NeedsEquals:
                        report("missing assignment between key-value pairs", *token);
                        this->on_scalar(*token);
                        state = State::NeedsComma;
                        break;
                    case State::NeedsValue:
                        this->on_scalar(*token);
                        state = State::NeedsComma;
                        break;
                }
                break;
        }
    }

    const auto after = this->previous_span().after();
    complete(after);
    this->report("unclosed inline table", EXPECT_RIGHT_CURLY, table_open.span(), after);
    m_receiver.inline_table_close(after, m_error);
}

void Parser::opt_whitespace()
{
    if (const auto token = this->next_token_if(TokenKind::Whitespace))
    {
        m_receiver.whitespace(token->span(), m_error);
    }
}

/// the end of a line behind an expression
void Parser::ws_comment_newline()
{
    auto first = Option<Span>{};
    while (const auto token = this->next_token())
    {
        if (!first)
        {
            first = Option<Span>{token->span()};
        }
        switch (token->kind())
        {
            case TokenKind::Comment:
                return this->on_comment(*token);
            case TokenKind::Whitespace:
                m_receiver.whitespace(token->span(), m_error);
                break;
            case TokenKind::Newline:
                return m_receiver.newline(token->span(), m_error);
            case TokenKind::Eof:
                return;
            default:
                this->report("unexpected key or value", EXPECT_NEWLINE_OR_COMMENT, first->append(token->span()),
                    token->span().before());
                m_receiver.error(token->span(), m_error);
                return this->ignore_to_newline();
        }
    }
}

/// a comment, and the newline behind it
void Parser::on_comment(const Token& comment_token)
{
    m_receiver.comment(comment_token.span(), m_error);

    const auto token = this->next_token();
    if (token == nullptr || token->kind() == TokenKind::Eof)
    {
        return;
    }
    if (token->kind() == TokenKind::Newline)
    {
        return m_receiver.newline(token->span(), m_error);
    }
    this->report("unexpected content between comment and newline", EXPECT_NEWLINE,
        comment_token.span().append(token->span()), token->span().before());
    m_receiver.error(token->span(), m_error);
    this->ignore_to_newline();
}

void Parser::eof()
{
    auto token = this->next_token();
    if (token == nullptr || token->kind() == TokenKind::Eof)
    {
        return;
    }
    this->report("unexpected content", {}, token->span(), token->span().before());
    for (; token != nullptr; token = this->next_token())
    {
        if (token->kind() != TokenKind::Eof)
        {
            m_receiver.error(token->span(), m_error);
        }
    }
}

/// there is no point in recovering before the end of the line
void Parser::ignore_to_newline()
{
    while (const auto token = this->next_token())
    {
        switch (token->kind())
        {
            case TokenKind::Comment:
                return this->on_comment(*token);
            case TokenKind::Whitespace:
                m_receiver.whitespace(token->span(), m_error);
                break;
            case TokenKind::Newline:
                return m_receiver.newline(token->span(), m_error);
            case TokenKind::Eof:
                return;
            default:
                m_receiver.error(token->span(), m_error);
                break;
        }
    }
}

/// skips the rest of an array or an inline table, and returns where it is closed
auto Parser::ignore_to_value_close(TokenKind closing_kind) -> Option<Span>
{
    auto array_count = usize{0};
    auto inline_table_count = usize{0};
    // the closing bracket of a nested value lowers `count`
    const auto is_end = [&](const Token& token, usize& count)
    {
        if (count == 0 && token.kind() == closing_kind)
        {
            return true;
        }
        m_receiver.error(token.span(), m_error);
        count -= count == 0 ? 0 : 1;
        return false;
    };

    while (const auto token = this->next_token())
    {
        switch (token->kind())
        {
            case TokenKind::Comment:
                this->on_comment(*token);
                break;
            case TokenKind::Whitespace:
                m_receiver.whitespace(token->span(), m_error);
                break;
            case TokenKind::Newline:
                m_receiver.newline(token->span(), m_error);
                break;
            case TokenKind::LeftSquareBracket:
                m_receiver.error(token->span(), m_error);
                array_count += 1;
                break;
            case TokenKind::RightSquareBracket:
                if (is_end(*token, array_count))
                {
                    return token->span();
                }
                break;
            case TokenKind::LeftCurlyBracket:
                m_receiver.error(token->span(), m_error);
                inline_table_count += 1;
                break;
            case TokenKind::RightCurlyBracket:
                if (is_end(*token, inline_table_count))
                {
                    return token->span();
                }
                break;
            case TokenKind::Eof:
                return {};
            default:
                m_receiver.error(token->span(), m_error);
                break;
        }
    }
    return {};
}

void Parser::on_missing_key(const Token& token, const char* invalid_description)
{
    this->report(invalid_description, EXPECT_KEY, token.span(), token.span().before());
    switch (token.kind())
    {
        case TokenKind::Eof:
            break;
        case TokenKind::Newline:
            m_receiver.newline(token.span(), m_error);
            break;
        case TokenKind::Comment:
            this->on_comment(token);
            break;
        default:
            m_receiver.error(token.span(), m_error);
            break;
    }
}

/// a token that cannot be at the start of a line
void Parser::on_missing(const Token& token, const char* description, Slice<const Expected> expected)
{
    this->report(description, expected, token.span(), token.span().before());
    m_receiver.error(token.span(), m_error);
    this->ignore_to_newline();
}

}  // namespace

void parse_document(Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
{
    auto parser = Parser{tokens, receiver, error};
    parser.document();
    parser.eof();
}

void parse_key(Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
{
    auto parser = Parser{tokens, receiver, error};
    parser.key("invalid key");
    parser.eof();
}

void parse_simple_key(Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
{
    auto parser = Parser{tokens, receiver, error};
    parser.simple_key("invalid key");
    parser.eof();
}

void parse_value(Slice<const Token> tokens, Dyn<EventReceiver> receiver, Dyn<ErrorSink> error)
{
    auto parser = Parser{tokens, receiver, error};
    parser.value();
    parser.eof();
}

}  // namespace ib::toml_parser
