// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// the driver for `ibx`, see README.md

#include "ib/alloc.hpp"
#include "ib/collections.hpp"
#include "measure.hpp"
#include "toml.hpp"
#include "toml_edit.hpp"

using namespace ib;

struct Row
{
    i64 id = 0;
    toml::Datetime at{};
    Vec<i64> values{};
    Vec<f64> ratios{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("id", id);
        obj.serialize_entry("at", at);
        obj.serialize_entry("values", values);
        obj.serialize_entry("ratios", ratios);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Row>
    {
        auto res = Row{};
        auto fields = serde::deserialize_struct(des, serde::StructInfo{"Row"}, serde::field("id", res.id),
            serde::field("at", res.at), serde::field("values", res.values), serde::field("ratios", res.ratios));
        _TRY(fields);
        return res;
    }
};

struct Data
{
    Vec<Row> rows{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("rows", rows);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Data>
    {
        auto res = Data{};
        auto fields = serde::deserialize_struct(des, serde::StructInfo{"Data"}, serde::field("rows", res.rows));
        _TRY(fields);
        return res;
    }
};

static void put_str(std::string& out, Str text)
{
    json_str(out, text.as_ptr(), text.len());
}

static void put(std::string& out, const char* kind, const String& text)
{
    out += std::string("[\"") + kind + "\",";
    put_str(out, text.as_str());
    out += ']';
}

static void tagged(std::string& out, const toml::Table& table);

static void tagged(std::string& out, const toml::Value& val)
{
    using Kind = toml::Value::Kind;
    switch (val.kind())
    {
        case Kind::String:
            return put(out, "string", String::from(*val.as_str()));
        case Kind::Integer:
            return put(out, "integer", string::format("{}", *val.as_integer()));
        case Kind::Float:
            return put(out, "float", String::from(flt::Shortest{*val.as_float()}.as_str()));
        case Kind::Boolean:
            return put(out, "bool", string::format("{}", *val.as_bool()));
        case Kind::Datetime:
            return put(out, "datetime", string::format("{}", *val.as_datetime()));
        case Kind::Array:
            out += "[\"array\"";
            for (const auto& item : *val.as_array())
            {
                out += ',';
                tagged(out, item);
            }
            out += ']';
            return;
        case Kind::Table:
            return tagged(out, *val.as_table());
    }
}

static void tagged(std::string& out, const toml::Table& table)
{
    out += '{';
    auto first = true;
    for (auto iter = table.iter(); const auto entry = iter.next();)
    {
        out += first ? "" : ",";
        first = false;
        put_str(out, entry->get<0>().as_str());
        out += ':';
        tagged(out, entry->get<1>());
    }
    out += '}';
}

static void diff(std::string& out, const std::string& input)
{
    const auto text = Str{input.data(), input.size()};
    if (str::validate_utf8(text.as_bytes()))
    {
        out += "{\"ok\":false}";
        return;
    }
    const auto table = toml::from_str<toml::Table>(text);
    if (table.is_ok())
    {
        out += "{\"ok\":true,\"value\":";
        tagged(out, *table.as_ok());
        out += ",\"text\":";
        put_str(out, toml::to_string(*table.as_ok()).unwrap().as_str());
        out += ",\"pretty\":";
        put_str(out, toml::to_string_pretty(*table.as_ok()).unwrap().as_str());
    }
    else
    {
        out += "{\"ok\":false,\"error\":";
        put_str(out, string::format("{}", *table.as_err()).as_str());
    }
    const auto doc = toml_edit::DocumentMut::from_str(text);
    out += doc.is_ok() ? ",\"edit_ok\":true,\"edit\":" : ",\"edit_ok\":false,\"edit\":";
    put_str(out, (doc.is_ok() ? doc.as_ok()->to_string() : string::format("{}", *doc.as_err())).as_str());
    out += '}';
}

static double run(const std::string& op, const std::string& input)
{
    const auto text = Str{input.data(), input.size()};
    if (op == "parse")
    {
        return measure([&] { return toml::from_str<toml::Table>(text).unwrap(); });
    }
    if (op == "serialize")
    {
        const auto val = toml::from_str<toml::Table>(text).unwrap();
        return measure([&] { return toml::to_string(val).unwrap(); });
    }
    if (op == "de")
    {
        return measure([&] { return toml::from_str<Data>(text).unwrap(); });
    }
    if (op == "ser")
    {
        const auto val = toml::from_str<Data>(text).unwrap();
        return measure([&] { return toml::to_string(val).unwrap(); });
    }
    if (op == "access")
    {
        const auto val = toml::from_str<toml::Table>(text).unwrap();
        return measure(
            [&]
            {
                keep(val);
                return *val["dependencies"]["crate-3"]["limits"]["high"].as_integer();
            });
    }
    if (op == "edit_parse")
    {
        return measure([&] { return toml_edit::DocumentMut::from_str(text).unwrap(); });
    }
    if (op == "edit_format" || op == "edit_key")
    {
        auto doc = toml_edit::DocumentMut::from_str(text).unwrap();
        auto i = i64{0};
        const auto edit = op == "edit_key";
        return measure(
            [&]
            {
                if (edit)
                {
                    doc["package"]["edition"] = toml_edit::value(++i);
                }
                return doc.to_string();
            });
    }
    return -1;
}

int main(int argc, char** argv)
{
    return drive(argc, argv, diff, run);
}
