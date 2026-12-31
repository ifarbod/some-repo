// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"
#include "ib/collections.hpp"
#include "toml.hpp"
#include "toml_parser/bench_documents.hpp"

// TOML to values and structs, and back. The argument is the size the document aims for: a small file, a manifest, and
// a file of data. The rate is over the size the text really has.

namespace ib::bench::suites::toml_suite
{

namespace documents = toml_parser::bench_documents;

// MARK: the documents as structs

struct Row
{
    i64 id = 0;
    Option<toml::Datetime> at{};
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

// MARK: reading and writing

template <typename T>
static void parse(State& state, const String& text)
{
    if (toml::from_str<T>(text.as_str()).is_err())
    {
        state.skip_with_error("the document is not valid");
        return;
    }
    documents::count_allocations(state, [&] { bench::do_not_optimize(toml::from_str<T>(text.as_str())); });
    for (auto _ : state)
    {
        auto res = toml::from_str<T>(text.as_str());
        bench::do_not_optimize(res);
    }
    state.set_bytes_processed(state.iterations() * i64(text.len()));
}

template <typename T>
static void format(State& state, const String& text, bool pretty)
{
    const auto val = toml::from_str<T>(text.as_str()).unwrap();
    const auto write = [&] { return pretty ? toml::to_string_pretty(val) : toml::to_string(val); };
    const auto first = write();
    if (first.is_err() || toml::from_str<T>(first.as_ok()->as_str()).is_err())
    {
        state.skip_with_error("what is written does not read back");
        return;
    }
    const auto len = first.as_ok()->len();
    documents::count_allocations(state, [&] { bench::do_not_optimize(write()); });
    for (auto _ : state)
    {
        auto res = write();
        bench::do_not_optimize(res);
    }
    state.set_bytes_processed(state.iterations() * i64(len));
}

#define IB_TOML_BENCH(FN, NAME, ...)            \
    static void FN(State& state)                \
    {                                           \
        const auto len = usize(state.range(0)); \
        __VA_ARGS__;                            \
    }                                           \
    BENCHMARK(FN).name("toml/" NAME).arg(64).arg(4096).arg(262144).unit(TimeUnit::Microsecond)

IB_TOML_BENCH(parse_config, "value/parse_config", parse<toml::Table>(state, documents::config(len)));
IB_TOML_BENCH(parse_data, "value/parse_data", parse<toml::Table>(state, documents::data(len)));
IB_TOML_BENCH(parse_comments, "value/parse_comments", parse<toml::Table>(state, documents::comments(len)));
IB_TOML_BENCH(parse_escapes, "value/parse_escapes", parse<toml::Table>(state, documents::escapes(len)));
IB_TOML_BENCH(format_config, "value/format_config", format<toml::Table>(state, documents::config(len), false));
IB_TOML_BENCH(format_data, "value/format_data", format<toml::Table>(state, documents::data(len), false));
IB_TOML_BENCH(format_escapes, "value/format_escapes", format<toml::Table>(state, documents::escapes(len), false));
IB_TOML_BENCH(pretty_config, "value/pretty_config", format<toml::Table>(state, documents::config(len), true));
IB_TOML_BENCH(parse_struct, "serde/parse_data", parse<Data>(state, documents::data(len)));
IB_TOML_BENCH(format_struct, "serde/format_data", format<Data>(state, documents::data(len), false));
IB_TOML_BENCH(pretty_struct, "serde/pretty_data", format<Data>(state, documents::data(len), true));

#undef IB_TOML_BENCH

}  // namespace ib::bench::suites::toml_suite
