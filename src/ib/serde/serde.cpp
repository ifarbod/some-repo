// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/serde/serde.hpp"

namespace ib::serde
{

auto Int::from_str(Str s) -> Option<Int>
{
    auto res = Int{};
    auto pos = usize{0};
    if (s[0] == '-' || s[0] == '+')
    {
        res.neg = s[0] == '-';
        pos = 1;
    }
    if (pos == s.len())
    {
        return {};
    }
    for (; pos < s.len(); ++pos)
    {
        const auto digit = u32(u8(s[pos])) - '0';
        // the product fits if it does not shrink, `/` would need a function of the runtime for 128 bits
        constexpr auto MAX = ~u128{0};
        constexpr auto MAX_DIV_10 = u128(MAX >> 4) + (MAX >> 5) + (MAX >> 8) + (MAX >> 9);
        if (digit > 9)
        {
            return {};
        }
        if (res.abs > MAX_DIV_10)
        {
            // close to the limit: with 32 bits more it cannot overflow
            const auto low = u64(u32(res.abs)) * 10 + digit;
            const auto high = u128(res.abs >> 32) * 10 + (low >> 32);
            if (high >> (sizeof(u128) * 8 - 32) != 0)
            {
                return {};
            }
            res.abs = (high << 32) | u32(low);
            continue;
        }
        res.abs = res.abs * 10 + digit;
    }
    return res;
}

void Int::fmt(fmt::Formatter& f) const
{
    char buf[48];
    auto pos = sizeof(buf);
    auto val = abs;
    do
    {
        // a long division by 10, 32 bits at a time
        auto rem = u64{0};
        auto quot = u128{0};
        for (auto shift = u32(sizeof(u128) * 8); shift != 0;)
        {
            shift -= 32;
            const auto part = (rem << 32) | u32(val >> shift);
            quot |= u128(part / 10) << shift;
            rem = part % 10;
        }
        buf[--pos] = char('0' + rem);
        val = quot;
    } while (val != 0);
    if (neg)
    {
        buf[--pos] = '-';
    }
    f.write_str(Str{&buf[pos], sizeof(buf) - pos});
}

auto Unexpected::boolean(bool val) -> String
{
    return string::format("boolean `{}`", val);
}

auto Unexpected::integer(Int val) -> String
{
    return string::format("integer `{}`", val);
}

auto Unexpected::floating(f64 val) -> String
{
    const auto text = flt::Shortest{val};
    const auto is_whole = !__builtin_isnan(val) && !__builtin_isinf(val) && !text.as_str().contains('.');
    return string::format("floating point `{}{}`", text, is_whole ? ".0" : "");
}

auto Unexpected::string(Str val) -> String
{
    auto res = String::from("string \"");
    auto chars = val.chars();
    while (const auto next = chars.next())
    {
        const auto c = *next;
        switch (c)
        {
            case U'\0':
                res.push_str("\\0");
                break;
            case U'"':
                res.push_str("\\\"");
                break;
            case U'\\':
                res.push_str("\\\\");
                break;
            case U'\n':
                res.push_str("\\n");
                break;
            case U'\r':
                res.push_str("\\r");
                break;
            case U'\t':
                res.push_str("\\t");
                break;
            default:
                if (chr::is_printable(c))
                {
                    res.push(c);
                }
                else
                {
                    res.push_str("\\u{");
                    res.push_str(string::format("{x}", u32(c)).as_str());
                    res.push_str("}");
                }
                break;
        }
    }
    res.push_str("\"");
    return res;
}

auto invalid_type(Str unexpected, Str expected) -> String
{
    return string::format("invalid type: {}, expected {}", unexpected, expected);
}

auto invalid_value(Str unexpected, Str expected) -> String
{
    return string::format("invalid value: {}, expected {}", unexpected, expected);
}

auto invalid_length(usize len, Str expected) -> String
{
    return string::format("invalid length {}, expected {}", len, expected);
}

auto missing_field(Str name) -> String
{
    return string::format("missing field `{}`", name);
}

auto duplicate_field(Str name) -> String
{
    return string::format("duplicate field `{}`", name);
}

static auto one_of(Slice<const Str> names, Str kind) -> String
{
    if (names.len() == 0)
    {
        return string::format("there are no {}", kind);
    }
    if (names.len() == 1)
    {
        return string::format("expected `{}`", names[0]);
    }
    if (names.len() == 2)
    {
        return string::format("expected `{}` or `{}`", names[0], names[1]);
    }
    auto res = String::from("expected one of ");
    for (auto i = usize{0}; i < names.len(); ++i)
    {
        res.push_str(i == 0 ? "`" : ", `");
        res.push_str(names[i]);
        res.push_str("`");
    }
    return res;
}

auto unknown_field(Str name, Slice<const Str> expected) -> String
{
    return string::format("unknown field `{}`, {}", name, one_of(expected, "fields"));
}

auto unknown_variant(Str name, Slice<const Str> expected) -> String
{
    return string::format("unknown variant `{}`, {}", name, one_of(expected, "variants"));
}

auto invalid_int_key(Str key) -> Str
{
    if (key.is_empty())
    {
        return "cannot parse integer from empty string";
    }
    const auto digits = key[0] == '-' || key[0] == '+' ? key[{1, key.len()}] : key;
    for (const auto c : digits.as_bytes())
    {
        if (c < '0' || c > '9')
        {
            return "invalid digit found in string";
        }
    }
    if (digits.is_empty())
    {
        return "invalid digit found in string";
    }
    return key[0] == '-' ? "number too small to fit in target type" : "number too large to fit in target type";
}

auto single_char(Str s) -> Option<char32_t>
{
    auto iter = s.chars();
    const auto res = iter.next();
    if (!res || iter.next())
    {
        return {};
    }
    return char32_t(*res);
}

Content::Content() = default;
Content::~Content() = default;
Content::Content(Content&& other) = default;
Content& Content::operator=(Content&& other) = default;

auto Content::from_bool(bool val) -> Content
{
    auto res = Content{};
    res.m_kind = Kind::Bool;
    res.m_bool = val;
    return res;
}

auto Content::from_int(Int val) -> Content
{
    auto res = Content{};
    res.m_kind = Kind::Int;
    res.m_int = val;
    return res;
}

auto Content::from_float(f64 val) -> Content
{
    auto res = Content{};
    res.m_kind = Kind::Float;
    res.m_float = val;
    return res;
}

auto Content::from_string(String val) -> Content
{
    auto res = Content{};
    res.m_kind = Kind::String;
    res.m_str = mem::move(val);
    return res;
}

auto Content::from_datetime(String val) -> Content
{
    auto res = Content{};
    res.m_kind = Kind::Datetime;
    res.m_str = mem::move(val);
    return res;
}

auto Content::from_seq(Vec<Content> items) -> Content
{
    auto res = Content{};
    res.m_kind = Kind::Seq;
    res.m_seq = mem::move(items);
    return res;
}

auto Content::from_map(Vec<Entry> entries) -> Content
{
    if (entries.len() == 1 && entries[0].key == DATETIME_KEY && entries[0].val.m_kind == Kind::String)
    {
        return Content::from_datetime(mem::move(entries[0].val.m_str));
    }
    auto res = Content{};
    res.m_kind = Kind::Map;
    res.m_map = mem::move(entries);
    return res;
}

auto Content::seq() const -> Slice<const Content>
{
    return {m_seq.as_ptr(), m_seq.len()};
}

auto Content::map() const -> Slice<const Entry>
{
    return {m_map.as_ptr(), m_map.len()};
}

auto Content::take(Str key) -> Option<Content>
{
    for (auto i = usize{0}; i < m_map.len(); ++i)
    {
        if (m_map[i].key == key)
        {
            auto entry = m_map.remove(i);
            return mem::move(entry.val);
        }
    }
    return {};
}

}  // namespace ib::serde
