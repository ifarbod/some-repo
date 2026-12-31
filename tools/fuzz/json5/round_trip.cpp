// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// json5: any value is the same after it was written in any style

#include "ib/alloc.hpp"
#include "ib/collections.hpp"
#include "json5.hpp"

using namespace ib;
using serde::Content;
using serde::Kind;

struct Value
{
    const Content& val;

public:
    void serialize(auto& ser) const
    {
        switch (val.kind())
        {
            case Kind::None:
            case Kind::Datetime:
                return ser.serialize_unit();
            case Kind::Bool:
                return ser.serialize_bool(val.as_bool());
            case Kind::Int:
                return val.as_int().neg ? ser.serialize_num(*val.as_int().to<i64>())
                                        : ser.serialize_num(*val.as_int().to<u64>());
            case Kind::Float:
                return ser.serialize_num(val.as_float());
            case Kind::String:
                return ser.serialize_str(val.as_str());
            case Kind::Seq:
            {
                auto seq = ser.serialize_seq();
                for (const auto& item : val.seq())
                {
                    seq.serialize_element(Value{item});
                }
                return;
            }
            case Kind::Map:
            {
                auto obj = ser.serialize_obj();
                for (const auto& entry : val.map())
                {
                    obj.serialize_entry(entry.key, Value{entry.val});
                }
                return;
            }
        }
    }
};

/// a float without a fraction is written like an integer, and read as one
static auto same_number(const Content& a, const Content& b) -> bool
{
    const auto to_flt = [](const Content& x)
    { return x.kind() == Kind::Float ? x.as_float() : *flt::parse<f64>(string::format("{}", x.as_int()).as_str()); };
    const auto x = to_flt(a);
    const auto y = to_flt(b);
    return __builtin_bit_cast(u64, x) == __builtin_bit_cast(u64, y) || (x != x && y != y);
}

static auto same(const Content& a, const Content& b) -> bool
{
    const auto is_num = [](const Content& x) { return x.kind() == Kind::Int || x.kind() == Kind::Float; };
    if (is_num(a) && is_num(b))
    {
        return same_number(a, b);
    }
    if (a.kind() != b.kind() || a.as_bool() != b.as_bool() || a.as_str() != b.as_str() ||
        a.seq().len() != b.seq().len() || a.map().len() != b.map().len())
    {
        return false;
    }
    for (auto i = usize{0}; i < a.seq().len(); ++i)
    {
        if (!same(a.seq()[i], b.seq()[i]))
        {
            return false;
        }
    }
    for (auto i = usize{0}; i < a.map().len(); ++i)
    {
        if (a.map()[i].key != b.map()[i].key || !same(a.map()[i].val, b.map()[i].val))
        {
            return false;
        }
    }
    return true;
}

extern "C" int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    if (str::validate_utf8(Slice<const u8>{data, size}))
    {
        return 0;
    }
    const auto val = json5::from_str<Content>(Str{reinterpret_cast<const char*>(data), size});
    if (val.is_err())
    {
        return 0;
    }

    using Keys = json5::Options::KeyStyle;
    using Quotes = json5::Options::QuoteStyle;
    for (const auto indent : Array{0U, 1U, 2U})
    {
        for (const auto commas : Array{false, true})
        {
            for (const auto keys : Array{Keys::Auto, Keys::AlwaysQuote})
            {
                for (const auto quotes : Array{Quotes::Auto, Quotes::AlwaysDouble, Quotes::AlwaysSingle})
                {
                    const auto style = json5::Options{indent, commas, keys, quotes};
                    const auto text = json5::to_string_with(Value{*val.as_ok()}, style).unwrap();
                    const auto again = json5::from_str<Content>(text.as_str());
                    ib::assert_(again.is_ok(), "it cannot be read: {}", text);
                    ib::assert_(same(*val.as_ok(), *again.as_ok()), "it changed: {}", text);
                }
            }
        }
    }
    return 0;
}
