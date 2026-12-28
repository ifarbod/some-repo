// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

// the driver for toml++, see README.md

#include <sstream>
#include <toml++/toml.hpp>
#include <vector>

#include "measure.hpp"

struct Row
{
    std::int64_t id = 0;
    toml::date_time at;
    std::vector<std::int64_t> values;
    std::vector<double> ratios;
};

static std::vector<Row> to_rows(const toml::table& root)
{
    std::vector<Row> res;
    for (const auto& node : *root["rows"].as_array())
    {
        const auto& table = *node.as_table();
        Row row;
        row.id = table["id"].value<std::int64_t>().value();
        row.at = table["at"].value<toml::date_time>().value();
        for (const auto& val : *table["values"].as_array())
        {
            row.values.push_back(val.value<std::int64_t>().value());
        }
        for (const auto& val : *table["ratios"].as_array())
        {
            row.ratios.push_back(val.value<double>().value());
        }
        res.push_back(std::move(row));
    }
    return res;
}

static toml::table from_rows(const std::vector<Row>& rows)
{
    toml::array list;
    for (const auto& row : rows)
    {
        toml::array values;
        for (const auto val : row.values)
        {
            values.push_back(val);
        }
        toml::array ratios;
        for (const auto val : row.ratios)
        {
            ratios.push_back(val);
        }
        list.push_back(
            toml::table{{"id", row.id}, {"at", row.at}, {"values", std::move(values)}, {"ratios", std::move(ratios)}});
    }
    return toml::table{{"rows", std::move(list)}};
}

static std::string to_text(const toml::table& table)
{
    std::ostringstream out;
    out << table;
    return std::move(out).str();
}

template <typename T>
static std::string text_of(const T& val)
{
    std::ostringstream out;
    out << val;
    return std::move(out).str();
}

static void tagged(std::string& out, const toml::node& node)
{
    if (const auto* table = node.as_table())
    {
        out += '{';
        auto first = true;
        for (const auto& [key, val] : *table)
        {
            out += first ? "" : ",";
            first = false;
            json_str(out, std::string(key.str()));
            out += ':';
            tagged(out, val);
        }
        out += '}';
    }
    else if (const auto* array = node.as_array())
    {
        out += "[\"array\"";
        for (const auto& val : *array)
        {
            out += ',';
            tagged(out, val);
        }
        out += ']';
    }
    else if (const auto* s = node.as_string())
    {
        scalar(out, "string", s->get());
    }
    else if (const auto* i = node.as_integer())
    {
        scalar(out, "integer", std::to_string(i->get()));
    }
    else if (const auto* f = node.as_floating_point())
    {
        scalar(out, "float", float_text(f->get()));
    }
    else if (const auto* b = node.as_boolean())
    {
        scalar(out, "bool", b->get() ? "true" : "false");
    }
    else if (const auto* d = node.as_date())
    {
        scalar(out, "datetime", text_of(d->get()));
    }
    else if (const auto* t = node.as_time())
    {
        scalar(out, "datetime", text_of(t->get()));
    }
    else if (const auto* dt = node.as_date_time())
    {
        scalar(out, "datetime", text_of(dt->get()));
    }
}

static void diff(std::string& out, const std::string& text)
{
    try
    {
        const auto table = toml::parse(text);
        out += "{\"ok\":true,\"value\":";
        tagged(out, table);
        out += '}';
    }
    catch (const toml::parse_error&)
    {
        out += "{\"ok\":false}";
    }
}

static double run(const std::string& op, const std::string& text)
{
    if (op == "parse")
    {
        return measure([&] { return toml::parse(text); });
    }
    if (op == "serialize")
    {
        const toml::table val = toml::parse(text);
        return measure([&] { return to_text(val); });
    }
    if (op == "de")
    {
        return measure([&] { return to_rows(toml::parse(text)); });
    }
    if (op == "ser")
    {
        const auto val = to_rows(toml::parse(text));
        return measure([&] { return to_text(from_rows(val)); });
    }
    if (op == "access")
    {
        const toml::table val = toml::parse(text);
        return measure(
            [&]
            {
                keep(val);
                return *val["dependencies"]["crate-3"]["limits"]["high"].value<std::int64_t>();
            });
    }
    return -1;
}

int main(int argc, char** argv)
{
    return drive(argc, argv, diff, run);
}
