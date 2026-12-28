// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// the driver for toml11, see README.md

#include <sstream>
#include <toml.hpp>
#include <vector>

#include "measure.hpp"

struct Row
{
    std::int64_t id = 0;
    toml::offset_datetime at;
    std::vector<std::int64_t> values;
    std::vector<double> ratios;
};

static std::vector<Row> to_rows(const toml::value& root)
{
    std::vector<Row> res;
    for (const auto& val : toml::find(root, "rows").as_array())
    {
        res.push_back({toml::find<std::int64_t>(val, "id"), toml::find<toml::offset_datetime>(val, "at"),
            toml::find<std::vector<std::int64_t>>(val, "values"), toml::find<std::vector<double>>(val, "ratios")});
    }
    return res;
}

static toml::value from_rows(const std::vector<Row>& rows)
{
    toml::array list;
    for (const auto& row : rows)
    {
        list.push_back(toml::table{{"id", row.id}, {"at", row.at}, {"values", row.values}, {"ratios", row.ratios}});
    }
    return toml::table{{"rows", std::move(list)}};
}

static toml::value parse(const std::string& text)
{
    return toml::parse_str(text, toml::spec::v(1, 1, 0));
}

template <typename T>
static std::string text_of(const T& val)
{
    std::ostringstream out;
    out << val;
    return std::move(out).str();
}

static void tagged(std::string& out, const toml::value& val)
{
    switch (val.type())
    {
        case toml::value_t::table:
        {
            out += '{';
            auto first = true;
            for (const auto& [key, item] : val.as_table())
            {
                out += first ? "" : ",";
                first = false;
                json_str(out, key);
                out += ':';
                tagged(out, item);
            }
            out += '}';
            return;
        }
        case toml::value_t::array:
            out += "[\"array\"";
            for (const auto& item : val.as_array())
            {
                out += ',';
                tagged(out, item);
            }
            out += ']';
            return;
        case toml::value_t::string:
            return scalar(out, "string", val.as_string());
        case toml::value_t::integer:
            return scalar(out, "integer", std::to_string(val.as_integer()));
        case toml::value_t::floating:
            return scalar(out, "float", float_text(val.as_floating()));
        case toml::value_t::boolean:
            return scalar(out, "bool", val.as_boolean() ? "true" : "false");
        case toml::value_t::offset_datetime:
            return scalar(out, "datetime", text_of(val.as_offset_datetime()));
        case toml::value_t::local_datetime:
            return scalar(out, "datetime", text_of(val.as_local_datetime()));
        case toml::value_t::local_date:
            return scalar(out, "datetime", text_of(val.as_local_date()));
        case toml::value_t::local_time:
            return scalar(out, "datetime", text_of(val.as_local_time()));
        default:
            return scalar(out, "empty", "");
    }
}

static void diff(std::string& out, const std::string& text)
{
    try
    {
        const auto val = parse(text);
        std::string res = "{\"ok\":true,\"value\":";
        tagged(res, val);
        out += res + '}';
    }
    catch (const std::exception&)
    {
        out += "{\"ok\":false}";
    }
}

static double run(const std::string& op, const std::string& text)
{
    if (op == "parse")
    {
        return measure([&] { return parse(text); });
    }
    if (op == "serialize")
    {
        const auto val = parse(text);
        return measure([&] { return toml::format(val); });
    }
    if (op == "de")
    {
        return measure([&] { return to_rows(parse(text)); });
    }
    if (op == "ser")
    {
        const auto val = to_rows(parse(text));
        return measure([&] { return toml::format(from_rows(val)); });
    }
    if (op == "access")
    {
        const auto val = parse(text);
        return measure(
            [&]
            {
                keep(val);
                return val.at("dependencies").at("crate-3").at("limits").at("high").as_integer();
            });
    }
    return -1;
}

int main(int argc, char** argv)
{
    return drive(argc, argv, diff, run);
}
