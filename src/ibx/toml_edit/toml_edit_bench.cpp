// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"
#include "ib/collections.hpp"
#include "toml_edit.hpp"
#include "toml_parser/bench_documents.hpp"

// Documents that keep their format: reading, writing, and what an edit costs. The argument is the size the document
// aims for.

namespace ib::bench::suites::toml_edit_suite
{

namespace documents = toml_parser::bench_documents;
using toml_edit::DocumentMut;

static void parse(State& state, const String& text)
{
    if (DocumentMut::from_str(text.as_str()).is_err())
    {
        state.skip_with_error("the document is not valid");
        return;
    }
    documents::count_allocations(state, [&] { bench::do_not_optimize(DocumentMut::from_str(text.as_str())); });
    for (auto _ : state)
    {
        auto doc = DocumentMut::from_str(text.as_str());
        bench::do_not_optimize(doc);
    }
    state.set_bytes_processed(state.iterations() * i64(text.len()));
}

/// `edit(doc, i)` changes the document, and then it is written
static void edit_and_format(State& state, const String& text, auto&& edit)
{
    auto doc = DocumentMut::from_str(text.as_str()).unwrap();
    edit(doc, i64{0});
    if (DocumentMut::from_str(doc.to_string().as_str()).is_err())
    {
        state.skip_with_error("the document is not valid after the edit");
        return;
    }
    documents::count_allocations(state, [&] { bench::do_not_optimize(doc.to_string()); });
    auto i = i64{0};
    for (auto _ : state)
    {
        edit(doc, i++);
        auto res = doc.to_string();
        bench::do_not_optimize(res);
    }
    state.set_bytes_processed(state.iterations() * i64(text.len()));
}

#define IB_TOML_BENCH(FN, NAME, ...)            \
    static void FN(State& state)                \
    {                                           \
        const auto len = usize(state.range(0)); \
        __VA_ARGS__;                            \
    }                                           \
    BENCHMARK(FN).name("toml_edit/" NAME).arg(64).arg(4096).arg(262144).unit(TimeUnit::Microsecond)

IB_TOML_BENCH(parse_config, "document/parse_config", parse(state, documents::config(len)));
IB_TOML_BENCH(parse_data, "document/parse_data", parse(state, documents::data(len)));
IB_TOML_BENCH(parse_comments, "document/parse_comments", parse(state, documents::comments(len)));
IB_TOML_BENCH(
    format_config, "document/format_config", edit_and_format(state, documents::config(len), [](DocumentMut&, i64) {}));
IB_TOML_BENCH(
    format_data, "document/format_data", edit_and_format(state, documents::data(len), [](DocumentMut&, i64) {}));
IB_TOML_BENCH(edit_key, "document/edit_key",
    edit_and_format(state, documents::config(len),
        [](DocumentMut& doc, i64 i) { doc["package"]["edition"] = toml_edit::value(i); }));
IB_TOML_BENCH(edit_array_element, "document/edit_array_element",
    edit_and_format(state, documents::data(len),
        [](DocumentMut& doc, i64 i)
        {
            auto row = doc["rows"].as_array_of_tables_mut()->get_mut(0);
            row->get_mut("values")->as_array_mut()->replace(2, toml_edit::Value{i});
        }));

using Tree = collections::BTreeMap<String, Vec<collections::BTreeMap<String, Vec<i64>>>>;

static auto tree(usize target_len) -> Tree
{
    auto rows = Vec<collections::BTreeMap<String, Vec<i64>>>{};
    for (auto len = usize{0}; len < target_len; len += 40)
    {
        auto vals = Vec<i64>{};
        for (auto i = i64{0}; i < 4; ++i)
        {
            vals.push(i64(len) * i);
        }
        auto row = collections::BTreeMap<String, Vec<i64>>{};
        row.insert(String::from("values"), mem::move(vals));
        rows.push(mem::move(row));
    }
    auto res = Tree{};
    res.insert(String::from("rows"), mem::move(rows));
    return res;
}

static void to_document(State& state)
{
    const auto val = tree(usize(state.range(0)));
    for (auto _ : state)
    {
        auto doc = toml_edit::ser::to_document(val);
        bench::do_not_optimize(doc);
    }
    state.set_bytes_processed(state.iterations() * i64(toml_edit::ser::to_string(val).unwrap().len()));
}
BENCHMARK(to_document).name("toml_edit/serde/to_document").arg(64).arg(4096).arg(262144).unit(TimeUnit::Microsecond);

// `from_document` takes the document, so a copy of it is a part of the time
static void from_document(State& state)
{
    const auto text = toml_edit::ser::to_string(tree(usize(state.range(0)))).unwrap();
    const auto doc = DocumentMut::from_str(text.as_str()).unwrap();
    if (toml_edit::de::from_document<Tree>(doc.clone()).is_err())
    {
        state.skip_with_error("the document does not read back");
        return;
    }
    for (auto _ : state)
    {
        auto val = toml_edit::de::from_document<Tree>(doc.clone());
        bench::do_not_optimize(val);
    }
    state.set_bytes_processed(state.iterations() * i64(text.len()));
}
BENCHMARK(from_document)
    .name("toml_edit/serde/from_document")
    .arg(64)
    .arg(4096)
    .arg(262144)
    .unit(TimeUnit::Microsecond);

#undef IB_TOML_BENCH

}  // namespace ib::bench::suites::toml_edit_suite
