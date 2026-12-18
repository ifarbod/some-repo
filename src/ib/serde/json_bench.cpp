// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/alloc.hpp"
#include "ib/bench.hpp"
#include "ib/collections.hpp"
#include "ib/serde/json.hpp"

// JSON, written and read, for documents of the sizes of the plan: about 64 bytes, 4 KB and 256 KB of text. The
// argument of a benchmark is the size it aims for; the rate is over the size the text really has.
//
// A document is one of five shapes, each a value the library can write and read back: an array of integers, of
// floating-point numbers, of strings, of arrays of integers, and an object of integers.

namespace ib::bench::suites
{

// MARK: the documents

// the integer at `i`: all magnitudes up to nine digits, every third one negative
static auto json_int_at(usize i) -> i64
{
    const auto magnitude = i64((u64(i) + 1) * 2654435761ULL % 1000000000ULL) >> (i % 24);
    return (i % 3) == 0 ? -magnitude : magnitude;
}

// Each of the makers below adds elements until the text of the document is as long as `target_len`, give or
// take an element. They count the bytes an element takes instead of writing the document out to see.

static auto ints_of(usize target_len) -> Vec<i64>
{
    auto doc = Vec<i64>{};
    auto len = usize{2};
    for (auto i = usize{0}; len < target_len; ++i)
    {
        doc.push(json_int_at(i));
        len += string::format("{}", json_int_at(i)).len() + 2;
    }
    return doc;
}

static auto floats_of(usize target_len) -> Vec<f64>
{
    auto doc = Vec<f64>{};
    auto len = usize{2};
    for (auto i = usize{0}; len < target_len; ++i)
    {
        const auto value = f64(json_int_at(i)) / 256.0;
        doc.push(value);
        len += serde::json::to_string(value).len() + 2;
    }
    return doc;
}

static auto strings_of(usize target_len) -> Vec<String>
{
    static constexpr Str WORDS[] = {"alpha", "bravo", "charlie", "delta", "echo", "foxtrot", "golf", "hotel"};

    auto doc = Vec<String>{};
    auto len = usize{2};
    for (auto i = usize{0}; len < target_len; ++i)
    {
        auto word = string::format("{}-{}", WORDS[i % 8], i);
        len += word.len() + 4;
        doc.push(mem::move(word));
    }
    return doc;
}

// rows of eight integers
static auto rows_of(usize target_len) -> Vec<Vec<i64>>
{
    auto doc = Vec<Vec<i64>>{};
    auto len = usize{2};
    for (auto i = usize{0}; len < target_len; i += 8)
    {
        auto row = Vec<i64>::with_capacity(8);
        len += 4;
        for (auto j = usize{0}; j < 8; ++j)
        {
            row.push(json_int_at(i + j));
            len += string::format("{}", json_int_at(i + j)).len() + 2;
        }
        doc.push(mem::move(row));
    }
    return doc;
}

static auto dict_of(usize target_len) -> collections::HashMap<String, i64>
{
    auto doc = collections::HashMap<String, i64>{};
    auto len = usize{2};
    for (auto i = usize{0}; len < target_len; ++i)
    {
        auto key = string::format("key{}", i);
        len += key.len() + string::format("{}", json_int_at(i)).len() + 6;
        doc.insert(mem::move(key), json_int_at(i));
    }
    return doc;
}

// MARK: writing and reading

// Writes `doc` out as text, into a string of its own every time.
template <typename Doc>
static void json_serialize(State& state, const Doc& doc)
{
    auto text_len = usize{0};
    for (auto _ : state)
    {
        auto text = serde::json::to_string(doc);
        text_len = text.len();
        bench::do_not_optimize(text);
    }
    state.set_bytes_processed(state.iterations() * i64(text_len));
}

// Reads the text of `doc` back into a value of its type.
template <typename Doc>
static void json_parse(State& state, const Doc& doc)
{
    const auto text = serde::json::to_string(doc);

    // A text that does not read back would be measured as the time it takes to fail, and one that reads back
    // as less than it is as the time it takes to read a part of it. What was read is written out again: it
    // has to come out as long as it went in.
    {
        auto des = serde::json::Deserializer::from_str(text.as_str());
        const auto read = Doc::deserialize(des);
        if (read.is_err())
        {
            state.skip_with_error("the document does not read back");
            return;
        }
        if (serde::json::to_string(*read.as_ok()).len() != text.len())
        {
            state.skip_with_error("the document reads back as another one");
            return;
        }
    }

    bench::do_not_optimize(text);
    for (auto _ : state)
    {
        auto des = serde::json::Deserializer::from_str(text.as_str());
        auto read = Doc::deserialize(des);
        bench::do_not_optimize(read);
    }
    state.set_bytes_processed(state.iterations() * i64(text.len()));
}

static void json_serialize_ints(State& state)
{
    json_serialize(state, ints_of(usize(state.range(0))));
}
BENCHMARK(json_serialize_ints)
    .name("serde/json/serialize_ints")
    .arg(64)
    .arg(4096)
    .arg(262144)
    .unit(TimeUnit::Microsecond);

static void json_parse_ints(State& state)
{
    json_parse(state, ints_of(usize(state.range(0))));
}
BENCHMARK(json_parse_ints).name("serde/json/parse_ints").arg(64).arg(4096).arg(262144).unit(TimeUnit::Microsecond);

static void json_serialize_floats(State& state)
{
    json_serialize(state, floats_of(usize(state.range(0))));
}
BENCHMARK(json_serialize_floats)
    .name("serde/json/serialize_floats")
    .arg(64)
    .arg(4096)
    .arg(262144)
    .unit(TimeUnit::Microsecond);

static void json_parse_floats(State& state)
{
    json_parse(state, floats_of(usize(state.range(0))));
}
BENCHMARK(json_parse_floats).name("serde/json/parse_floats").arg(64).arg(4096).arg(262144).unit(TimeUnit::Microsecond);

static void json_serialize_strings(State& state)
{
    json_serialize(state, strings_of(usize(state.range(0))));
}
BENCHMARK(json_serialize_strings)
    .name("serde/json/serialize_strings")
    .arg(64)
    .arg(4096)
    .arg(262144)
    .unit(TimeUnit::Microsecond);

static void json_parse_strings(State& state)
{
    json_parse(state, strings_of(usize(state.range(0))));
}
BENCHMARK(json_parse_strings)
    .name("serde/json/parse_strings")
    .arg(64)
    .arg(4096)
    .arg(262144)
    .unit(TimeUnit::Microsecond);

static void json_serialize_rows(State& state)
{
    json_serialize(state, rows_of(usize(state.range(0))));
}
BENCHMARK(json_serialize_rows)
    .name("serde/json/serialize_rows")
    .arg(64)
    .arg(4096)
    .arg(262144)
    .unit(TimeUnit::Microsecond);

static void json_parse_rows(State& state)
{
    json_parse(state, rows_of(usize(state.range(0))));
}
BENCHMARK(json_parse_rows).name("serde/json/parse_rows").arg(64).arg(4096).arg(262144).unit(TimeUnit::Microsecond);

static void json_serialize_dict(State& state)
{
    json_serialize(state, dict_of(usize(state.range(0))));
}
BENCHMARK(json_serialize_dict)
    .name("serde/json/serialize_dict")
    .arg(64)
    .arg(4096)
    .arg(262144)
    .unit(TimeUnit::Microsecond);

static void json_parse_dict(State& state)
{
    json_parse(state, dict_of(usize(state.range(0))));
}
BENCHMARK(json_parse_dict).name("serde/json/parse_dict").arg(64).arg(4096).arg(262144).unit(TimeUnit::Microsecond);

}  // namespace ib::bench::suites
