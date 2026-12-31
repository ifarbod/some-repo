// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#pragma once

#include "ib/collections.hpp"
#include "toml_datetime.hpp"
#include "toml_parser/testdata.hpp"

/// the values of the toml-test suite: a document is a JSON object, whose scalars are `{"type": "integer", "value":
/// "1"}`
namespace ib::toml_parser::testdata
{

class Decoded
{
public:
    enum class Kind : u8
    {
        Scalar,
        Array,
        Table,
    };

    Kind kind = Kind::Table;
    String type{};   // of a scalar
    String value{};  // of a scalar
    Vec<Decoded> items{};
    collections::IndexMap<String, Decoded> entries{};

public:
    static auto scalar(Str type, String value) -> Decoded
    {
        auto res = Decoded{};
        res.kind = Kind::Scalar;
        res.type = String::from(type);
        res.value = mem::move(value);
        return res;
    }

    static auto array() -> Decoded
    {
        auto res = Decoded{};
        res.kind = Kind::Array;
        return res;
    }

    static auto integer(i64 val) -> Decoded { return Decoded::scalar("integer", string::format("{}", val)); }

    static auto boolean(bool val) -> Decoded { return Decoded::scalar("bool", String::from(val ? "true" : "false")); }

    static auto floating(f64 val) -> Decoded
    {
        if (__builtin_isnan(val))
        {
            return Decoded::scalar("float", String::from("nan"));
        }
        return Decoded::scalar("float", String::from(flt::Shortest{val}.as_str()));
    }

    static auto datetime(toml_datetime::Datetime val) -> Decoded
    {
        const auto type = val.date && val.time ? (val.offset ? Str{"datetime"} : Str{"datetime-local"})
                                               : (val.date ? Str{"date-local"} : Str{"time-local"});
        return Decoded::scalar(type, string::format("{}", with_seconds(val)));
    }

    /// `path` leads to the value, for the message
    void check(const Decoded& expected, Str path) const
    {
        ib::assert_(kind == expected.kind, "{}: it is of another kind", path);
        if (kind == Kind::Scalar)
        {
            ib::assert_(type == expected.type, "{}: {} instead of {}", path, type, expected.type);
            ib::assert_(this->same_value(expected), "{}: {} instead of {}", path, value, expected.value);
            return;
        }

        ib::assert_(items.len() == expected.items.len(), "{}: another number of elements", path);
        for (auto i = usize{0}; i < items.len(); ++i)
        {
            items[i].check(expected.items[i], string::format("{}[{}]", path, i).as_str());
        }
        ib::assert_(entries.len() == expected.entries.len(), "{}: another number of keys", path);
        for (auto iter = expected.entries.iter(); const auto entry = iter.next();)
        {
            const auto val = entries.get(entry->get<0>());
            const auto val_path = string::format("{}.{}", path, entry->get<0>());
            ib::assert_(val.is_some(), "{}: it is missing", val_path);
            val->check(entry->get<1>(), val_path.as_str());
        }
    }

    static auto from_json(Str json) -> Decoded
    {
        auto res = parse_value(json);
        skip_space(json);
        ib::assert_(json.is_empty(), "Decoded: there is something behind the value");
        return res;
    }

private:
    static auto with_seconds(toml_datetime::Datetime val) -> toml_datetime::Datetime
    {
        if (val.time)
        {
            val.time->second = Option<u8>{val.time->second ? *val.time->second : u8{0}};
            val.time->nanosecond = Option<u32>{val.time->nanosecond ? *val.time->nanosecond : 0};
        }
        return val;
    }

    auto same_value(const Decoded& expected) const -> bool
    {
        if (type == "float")
        {
            const auto a = *flt::parse<f64>(value.as_str());
            const auto b = *flt::parse<f64>(expected.value.as_str());
            return __builtin_isnan(a) ? __builtin_isnan(b) : !(a < b) && !(b < a) && !__builtin_isnan(b);
        }
        if (type == "integer" || type == "bool" || type == "string")
        {
            return value == expected.value;
        }
        const auto a = toml_datetime::Datetime::from_str(value.as_str()).unwrap();
        const auto b = toml_datetime::Datetime::from_str(expected.value.as_str()).unwrap();
        return with_seconds(a) == with_seconds(b);
    }

    static void skip_space(Str& s)
    {
        while (!s.is_empty() && (s[0] == ' ' || s[0] == '\n' || s[0] == '\r' || s[0] == '\t'))
        {
            s = s[{1, s.len()}];
        }
    }

    static auto eat(Str& s, char c) -> bool
    {
        skip_space(s);
        if (s.is_empty() || s[0] != c)
        {
            return false;
        }
        s = s[{1, s.len()}];
        return true;
    }

    static void expect(Str& s, char c) { ib::assert_(eat(s, c), "Decoded: expected {} at {}", c, s); }

    static auto parse_hex(Str& s) -> u32
    {
        const auto res = str::from_str_radix(s[{0, 4}], 16).unwrap();
        s = s[{4, s.len()}];
        return u32(res);
    }

    static auto parse_string(Str& s) -> String
    {
        expect(s, '"');
        auto res = String{};
        while (true)
        {
            auto len = usize{0};
            while (s[len] != '"' && s[len] != '\\')
            {
                ib::assert_(len < s.len(), "Decoded: a string is not closed");
                ++len;
            }
            res.push_str(s[{0, len}]);
            const auto c = s[len];
            s = s[{len + 1, s.len()}];
            if (c == '"')
            {
                return res;
            }

            const auto escape = s[0];
            s = s[{1, s.len()}];
            switch (escape)
            {
                case 'n':
                    res.push_str("\n");
                    break;
                case 't':
                    res.push_str("\t");
                    break;
                case 'r':
                    res.push_str("\r");
                    break;
                case 'b':
                    res.push_str("\b");
                    break;
                case 'f':
                    res.push_str("\f");
                    break;
                case 'u':
                {
                    auto val = parse_hex(s);
                    if (val >= 0xD800 && val < 0xDC00)
                    {
                        s = s[{2, s.len()}];
                        val = 0x10000 + ((val - 0xD800) << 10U) + (parse_hex(s) - 0xDC00);
                    }
                    res.push(char32_t(val));
                    break;
                }
                default:
                    res.push(char32_t(escape));
                    break;
            }
        }
    }

    static auto parse_value(Str& s) -> Decoded
    {
        if (eat(s, '['))
        {
            auto res = Decoded::array();
            while (!eat(s, ']'))
            {
                res.items.is_empty() ? void() : expect(s, ',');
                res.items.push(parse_value(s));
            }
            return res;
        }

        skip_space(s);
        if (!s.is_empty() && s[0] == '"')
        {
            // only the parts of a scalar
            return Decoded::scalar("", parse_string(s));
        }

        expect(s, '{');
        auto res = Decoded{};
        while (!eat(s, '}'))
        {
            res.entries.is_empty() ? void() : expect(s, ',');
            skip_space(s);
            auto key = parse_string(s);
            expect(s, ':');
            res.entries.insert(mem::move(key), parse_value(s));
        }

        const auto type = res.entries.get("type");
        const auto value = res.entries.get("value");
        if (res.entries.len() == 2 && type && value && type->is_raw() && value->is_raw())
        {
            return Decoded::scalar(type->value.as_str(), value->value.clone());
        }
        return res;
    }

    auto is_raw() const -> bool { return kind == Kind::Scalar && type.is_empty(); }
};

}  // namespace ib::toml_parser::testdata
