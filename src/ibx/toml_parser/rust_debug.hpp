// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "toml_parser.hpp"

/// what Rust's `{:#?}` prints for the types of toml_parser, for the snapshots of the upstream tests
namespace ib::toml_parser::rust_debug
{

class Printer
{
    String m_out;
    usize m_depth = 0;

public:
    void print(usize val) { m_out.push_str(string::format("{}", val).as_str()); }

    void print(Str val)
    {
        m_out.push_str("\"");
        for (auto chars = val.chars(); const auto c = chars.next();)
        {
            this->print_char(*c);
        }
        m_out.push_str("\"");
    }

    void print(Span val) { m_out.push_str(string::format("{}..{}", val.start(), val.end()).as_str()); }

    void print(Encoding val) { m_out.push_str(toml_parser::to_str(val)); }

    void print(TokenKind val) { m_out.push_str(toml_parser::to_str(val)); }

    void print(EventKind val) { m_out.push_str(toml_parser::to_str(val)); }

    void print(const Expected& val)
    {
        m_out.push_str(toml_parser::to_str(val.kind));
        this->group("(", ")", [&] { this->item(val.text); });
    }

    template <typename T>
    void print(const Option<T>& val)
    {
        if (!val)
        {
            m_out.push_str("None");
            return;
        }
        m_out.push_str("Some");
        this->group("(", ")", [&] { this->item(*val); });
    }

    template <typename T>
    void print(Slice<const T> vals)
    {
        if (vals.is_empty())
        {
            m_out.push_str("[]");
            return;
        }
        this->group("[", "]",
            [&]
            {
                for (const auto& val : vals)
                {
                    this->item(val);
                }
            });
    }

    template <typename T>
    void print(const Vec<T>& vals)
    {
        this->print(vals.as_slice());
    }

    void print(const Token& val)
    {
        m_out.push_str("Token");
        this->group(" {", "}",
            [&]
            {
                this->field("kind", val.kind());
                this->field("span", val.span());
            });
    }

    void print(const Event& val)
    {
        m_out.push_str("Event");
        this->group(" {", "}",
            [&]
            {
                this->field("kind", val.kind());
                this->field("encoding", val.encoding());
                this->field("span", val.span());
            });
    }

    void print(const ParseError& val)
    {
        m_out.push_str("ParseError");
        this->group(" {", "}",
            [&]
            {
                this->field("context", val.context());
                this->field("description", val.description());
                this->field("expected", val.expected());
                this->field("unexpected", val.unexpected());
            });
    }

    void print(bool val) { m_out.push_str(val ? "true" : "false"); }

    void print(isize val) { m_out.push_str(string::format("{}", val).as_str()); }

    void print(Range<usize> val) { m_out.push_str(string::format("{}..{}", val.m_start, val.m_end).as_str()); }

    /// a type of another crate: it has a function `print_debug(Printer&, const T&)`
    template <typename T>
        requires(requires(Printer& p, const T& val) { print_debug(p, val); })
    void print(const T& val)
    {
        print_debug(*this, val);
    }

    /// an entry of a map
    void entry(const auto& key, const auto& val)
    {
        this->indent();
        this->print(key);
        m_out.push_str(": ");
        this->print(val);
        m_out.push_str(",\n");
    }

    // MSVC LTCG reports C4702 here when the callback or print ends in a noreturn path
    IB_WARNING_DISABLE_MSVC_PUSH(4702)
    void group(Str open, Str close, auto&& f)
    {
        m_out.push_str(open);
        m_out.push_str("\n");
        m_depth += 1;
        f();
        m_depth -= 1;
        this->indent();
        m_out.push_str(close);
    }

    void item(const auto& val)
    {
        this->indent();
        this->print(val);
        m_out.push_str(",\n");
    }
    IB_WARNING_DISABLE_MSVC_POP

    void field(Str name, const auto& val)
    {
        this->indent();
        m_out.push_str(name);
        m_out.push_str(": ");
        this->print(val);
        m_out.push_str(",\n");
    }

    void name(Str val) { m_out.push_str(val); }

    auto finish() && -> String
    {
        m_out.push_str("\n");
        return mem::move(m_out);
    }

private:
    void indent()
    {
        for (auto i = usize{0}; i < m_depth; ++i)
        {
            m_out.push_str("    ");
        }
    }

    void print_char(char32_t c)
    {
        switch (c)
        {
            case U'"':
                return m_out.push_str("\\\"");
            case U'\\':
                return m_out.push_str("\\\\");
            case U'\n':
                return m_out.push_str("\\n");
            case U'\r':
                return m_out.push_str("\\r");
            case U'\t':
                return m_out.push_str("\\t");
            case U'\0':
                return m_out.push_str("\\0");
            default:
                break;
        }
        if (c < 0x20 || (c >= 0x7F && c < 0xA0) || c == 0xFEFF)
        {
            m_out.push_str(string::format("\\u{}{x}{}", "{", u32(c), "}").as_str());
            return;
        }
        m_out.push(c);
    }
};

/// with a newline at the end, like a snapshot
auto to_string(const auto& val) -> String
{
    auto printer = Printer{};
    printer.print(val);
    return mem::move(printer).finish();
}

}  // namespace ib::toml_parser::rust_debug
