// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/app/clap.hpp"

#include "ib/io/stdio.hpp"

namespace ib::app
{

static auto yes_or_no(Str s) -> Option<bool>
{
    if (s.is_empty())
    {
        return {};
    }

    if (s == "1" || s == "true" || s == "yes" || s == "on")
    {
        return true;
    }

    if (s == "0" || s == "false" || s == "no" || s == "off")
    {
        return false;
    }

    return {};
}

struct Clap::Item
{
    enum Type
    {
        Flag,
        Opt,
        Arg,
    };

    Type m_type = Type::Opt;
    char m_short_name = 0;
    Str m_long_name = {};
    Str m_help = {};
    Str m_hint = {};
    bool m_variadic = false;

    String m_vals = {};
    bool m_is_set = false;

public:
    Item(Type type, Str desc IB_LIFETIMEBOUND, Str help IB_LIFETIMEBOUND, Str hint IB_LIFETIMEBOUND)
        : m_type{type}, m_long_name{desc}, m_help{help}, m_hint{hint}
    {
        if (desc.len() == 1)
        {
            m_short_name = desc[0];
            m_long_name = {};
        }
        else if (desc[1] == ':')
        {
            m_short_name = desc[0];
            m_long_name = desc[{2, $}];
        }

        if (hint.ends_with("..."))
        {
            m_hint = hint[{0, hint.len() - 3}];
            m_variadic = true;
        }
    }

    auto match(Str key) const -> bool
    {
        if (key.is_empty())
        {
            return false;
        }
        if (key.len() == 1)
        {
            return m_short_name == key[0];
        }
        return m_long_name == key;
    }

    auto is_complete() const -> bool
    {
        if (m_type == Type::Flag)
        {
            return true;
        }
        if (!m_is_set || m_vals.is_empty())
        {
            return false;
        }
        return !m_variadic;
    }

    auto value() const -> Option<Str>
    {
        if (!m_is_set)
        {
            return {};
        }
        if (m_vals.is_empty() && m_type == Type::Flag)
        {
            return Str{"1"};
        }
        return m_vals.as_str();
    }

    void show_usage(auto& f) const
    {
        if (m_type == Type::Arg)
        {
            fmt::write(f, " [{}]{}", m_hint, m_variadic ? Str{"..."} : Str{""});
        }
    }

    void show_help(auto& f) const
    {
        static constexpr auto NAME_LEN = 48U;
        auto line_buf = String::with_capacity(128);

        line_buf.push_str("  ");
        if (m_short_name == 0)
        {
            line_buf.push_str("   ");
        }
        else
        {
            char sbuf[] = {'-', m_short_name, ','};
            line_buf.push_str({sbuf, sizeof(sbuf)});
        }
        line_buf.push_str(" --");
        line_buf.push_str(m_long_name);

        if (!m_hint.is_empty())
        {
            line_buf.push_str(" <");
            line_buf.push_str(m_hint);
            line_buf.push_str(">");
            if (m_variadic)
            {
                line_buf.push_str("...");
            }
        }

        while (line_buf.len() < NAME_LEN)
        {
            line_buf.push(' ');
        }

        f.write_str(line_buf.as_str());
        f.write_str(m_help.as_str());
    }

    void push_val(Str val)
    {
        m_is_set = true;
        if (val.is_empty())
        {
            return;
        }

        if (!m_vals.is_empty())
        {
            m_vals.push_str(";");
        }
        m_vals.push_str(val);
    }

    auto push_vals(Slice<const Str> args IB_LIFETIMEBOUND) -> Slice<const Str>
    {
        if (m_type != Type::Arg || m_is_set)
        {
            return args;
        }

        auto cnt = 0U;
        for (auto arg : args)
        {
            this->push_val(arg);
            cnt += 1;
            if (this->is_complete())
            {
                break;
            }
        }

        return args[{cnt, $}];
    }
};

struct Clap::Parser
{
    Slice<Item> m_items;

public:
    auto parse(Slice<const Str> ss) -> bool
    {
        const auto v1 = this->parse_opts(ss);
        const auto v2 = this->parse_args(v1.as_slice());
        return v2.is_empty();
    }

    auto unuset_args_cnt() const -> usize
    {
        auto accum = 0U;
        for (const auto& item : m_items)
        {
            if (item.m_type != Item::Arg)
            {
                continue;
            }
            accum += item.value() ? 0U : 1U;
        }
        return accum;
    }

private:
    static auto parse_kv(Str s) -> Tuple<Str, Str>
    {
        s = s.trim_start_matches('-');

        const auto a_b = s.split_once('=').unwrap_or({s, {}});
        const auto a = a_b.get<0>();
        const auto b = a_b.get<1>();
        return {a, b};
    }

    auto find_item(Str key) -> Item*
    {
        for (auto& item : m_items)
        {
            if (item.match(key))
            {
                return &item;
            }
        }
        return nullptr;
    }

    auto parse_opt(Str s) -> Item*
    {
        const auto key_val = parse_kv(s);
        const auto key = key_val.get<0>();
        const auto val = key_val.get<1>();
        if (auto item = this->find_item(key))
        {
            item->push_val(val);
            return val.is_empty() ? item : nullptr;
        }
        return nullptr;
    }

    auto parse_opts(Slice<const Str> vals) -> Vec<Str>
    {
        auto pos_args = Vec<Str>{};
        auto end_of_opts = false;

        auto prev_item = ptr::null<Item>();
        for (auto s : vals)
        {
            if (s.is_empty())
            {
                continue;
            }

            if (end_of_opts)
            {
                pos_args.push(s);
                continue;
            }

            // --
            if (s == "--")
            {
                prev_item = nullptr;
                end_of_opts = true;
                continue;
            }

            // -k, --key, --key=val
            if (s[0] == '-')
            {
                prev_item = this->parse_opt(s);
                continue;
            }

            // val
            if (prev_item && !prev_item->is_complete())
            {
                prev_item->push_val(s);
                continue;
            }

            pos_args.push(s);
        }

        return pos_args;
    }

    auto parse_args(Slice<const Str> vals IB_LIFETIMEBOUND) -> Slice<const Str>
    {
        for (auto& item : m_items)
        {
            if (item.m_type != Item::Type::Arg || item.value())
            {
                continue;
            }
            if (vals.is_empty())
            {
                break;
            }
            vals = item.push_vals(vals);
        }
        return vals;
    }
};

Clap::Clap(Str name) : m_name{String::from(name)} {}

Clap::~Clap() = default;

void Clap::set_author(Str s)
{
    m_author = String::from(s);
}

void Clap::set_version(Str s)
{
    m_version = String::from(s);
}

void Clap::set_about(Str s)
{
    m_about = String::from(s);
}

auto Clap::flag(Str desc, Str help) -> Clap&
{
    m_items.push({Item::Flag, desc, help, {}});
    return *this;
}

auto Clap::opt(Str desc, Str help, Str sval) -> Clap&
{
    m_items.push({Item::Opt, desc, help, sval});
    return *this;
}

auto Clap::arg(Str desc, Str help, Str sval) -> Clap&
{
    m_items.push({Item::Arg, desc, help, sval});
    return *this;
}

auto Clap::get(Str key) const -> Option<Str>
{
    for (auto& item : m_items.as_slice())
    {
        if (item.match(key))
        {
            return item.value();
        }
    }
    return {};
}

auto Clap::get_flag(Str key) const -> Option<bool>
{
    for (auto& item : m_items.as_slice())
    {
        if (item.match(key))
        {
            const auto s = item.value().unwrap_or({});
            const auto b = yes_or_no(s);
            return b;
        }
    }
    return {};
}

void Clap::print_help() const
{
    auto out = io::Stdout().lock();

    if (!m_about.is_empty())
    {
        out.write_str(m_about.as_str());
        out.write_str("\n\n");
    }

    out.write_str("Usage: ");
    out.write_str(m_name.as_str());
    for (auto& item : m_items.as_slice())
    {
        item.show_usage(out);
    }
    out.write_str("\n\n");

    out.write_str("Options:\n");
    for (const auto& item : m_items.as_slice())
    {
        item.show_help(out);
        out.write_str("\n");
    }
}

auto Clap::parse(Slice<const Str> args) -> bool
{
    auto parser = Parser{m_items.as_mut_slice()};
    if (!parser.parse(args))
    {
        return false;
    }
    const auto unset_args_cnt = parser.unuset_args_cnt();
    return unset_args_cnt == 0;
}

auto Clap::parse_cmdline(i32 argc, const char* argv[]) -> bool
{
    if (argc <= 1)
    {
        return true;
    }

    const auto c_args = Slice{argv, num::cast_unsigned(argc)};
    const auto args = c_args[{1, $}].iter().map(&Str::from_cstr).collect<Vec<Str>>();
    return this->parse(args.as_slice());
}

}  // namespace ib::app
