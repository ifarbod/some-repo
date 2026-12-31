// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/examples/visit.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_edit.hpp"

namespace ib::toml_edit::test
{

/// where a visitor is in a `Cargo.toml`
enum class VisitState : u8
{
    Root,
    Dependencies,  // `dependencies`, `build-dependencies` or `dev-dependencies`, of the root or of a target
    SubDependencies,
    Target,
    TargetWithSpec,  // `target.[TARGET]`
    Other,
};

static auto descend(VisitState state, Str key) -> VisitState
{
    switch (state)
    {
        case VisitState::Root:
        case VisitState::TargetWithSpec:
            if (key == "dependencies" || key == "build-dependencies" || key == "dev-dependencies")
            {
                return VisitState::Dependencies;
            }
            return state == VisitState::Root && key == "target" ? VisitState::Target : VisitState::Other;
        case VisitState::Target:
            return VisitState::TargetWithSpec;
        case VisitState::Dependencies:
        case VisitState::SubDependencies:
            return VisitState::SubDependencies;
        case VisitState::Other:
            break;
    }
    return VisitState::Other;
}

struct DependencyNameVisitor
{
    VisitState state = VisitState::Root;
    collections::BTreeMap<Str, bool> names{};

public:
    void visit_table_like_kv(Str key, const Item& node)
    {
        if (state == VisitState::Dependencies)
        {
            names.insert(key, true);
            return;
        }
        const auto old_state = mem::replace(state, descend(state, key));
        visit::visit_table_like_kv(*this, key, node);
        state = old_state;
    }
};

/// writes every dependency as `dep = { version = "1.0", features = ["foo", "bar"], ... }`
struct NormalizeDependencyTablesVisitor
{
    VisitState state = VisitState::Root;

public:
    void visit_table_mut(Table& node)
    {
        visit_mut::visit_table_mut(*this, node);
        // the tables in it may have become inline ones, which leaves an empty header
        if (state == VisitState::Target || state == VisitState::TargetWithSpec)
        {
            node.set_implicit(true);
        }
    }

    void visit_table_like_kv_mut(KeyMut key, Item& node)
    {
        const auto old_state = mem::replace(state, descend(state, key.get()));
        const auto is_table =
            state == VisitState::Target || state == VisitState::TargetWithSpec || state == VisitState::Dependencies;
        if (is_table && node.is_inline_table())
        {
            node = Item{mem::move(*node.as_inline_table_mut()).into_table()};
            key.fmt();
        }
        else if (state == VisitState::SubDependencies && node.is_table())
        {
            node = Item{mem::move(*node.as_table_mut()).into_inline_table()};
            key.fmt();
        }
        visit_mut::visit_table_like_kv_mut(*this, key, node);
        state = old_state;
    }

    void visit_array_mut(Array& node)
    {
        if (state == VisitState::Dependencies || state == VisitState::SubDependencies)
        {
            node.fmt();
        }
    }
};

static constexpr auto INPUT = Str{"\n"
                                  "[package]\n"
                                  "name = \"my-package\"\n"
                                  "\n"
                                  "[package.metadata.foo]\n"
                                  "bar = 42\n"
                                  "\n"
                                  "[dependencies]\n"
                                  "atty = \"0.2\"\n"
                                  "cargo-platform = { path = \"crates/cargo-platform\", version = \"0.1.2\" }\n"
                                  "\n"
                                  "[dependencies.pretty_env_logger]\n"
                                  "version = \"0.4\"\n"
                                  "optional = true\n"
                                  "\n"
                                  "[target.'cfg(windows)'.dependencies]\n"
                                  "fwdansi = \"1.1.0\"\n"
                                  "\n"
                                  "[target.'cfg(windows)'.dependencies.winapi]\n"
                                  "version = \"0.3\"\n"
                                  "features = [\n"
                                  "\"handleapi\",\n"
                                  "\"jobapi\",\n"
                                  "]\n"
                                  "\n"
                                  "[target.'cfg(unix)']\n"
                                  "dev-dependencies = { miniz_oxide = \"0.5\" }\n"
                                  "\n"
                                  "[dev-dependencies.cargo-test-macro]\n"
                                  "path = \"crates/cargo-test-macro\"\n"
                                  "\n"
                                  "[build-dependencies.flate2]\n"
                                  "version = \"0.4\"\n"};

static constexpr auto VISIT_MUT_OUTPUT =
    Str{"\n"
        "[package]\n"
        "name = \"my-package\"\n"
        "\n"
        "[package.metadata.foo]\n"
        "bar = 42\n"
        "\n"
        "[dependencies]\n"
        "atty = \"0.2\"\n"
        "cargo-platform = { path = \"crates/cargo-platform\", version = \"0.1.2\" }\n"
        "pretty_env_logger = { version = \"0.4\", optional = true }\n"
        "\n"
        "[target.'cfg(windows)'.dependencies]\n"
        "fwdansi = \"1.1.0\"\n"
        "winapi = { version = \"0.3\", features = [\"handleapi\", \"jobapi\"] }\n"
        "\n"
        "[target.'cfg(unix)'.dev-dependencies]\n"
        "miniz_oxide = \"0.5\"\n"
        "\n"
        "[dev-dependencies]\n"
        "cargo-test-macro = { path = \"crates/cargo-test-macro\" }\n"
        "\n"
        "[build-dependencies]\n"
        "flate2 = { version = \"0.4\" }\n"};

IB_TEST(visit_correct)
{
    const auto document = DocumentMut::from_str(INPUT).unwrap();
    auto visitor = DependencyNameVisitor{};
    visit::visit_document(visitor, document);

    auto names = String{};
    visitor.names.iter().for_each(
        [&](const auto& entry)
        {
            names.push_str(entry.template get<0>());
            names.push_str(" ");
        });
    ib::assert_eq(names, "atty cargo-platform cargo-test-macro flate2 fwdansi miniz_oxide pretty_env_logger winapi ");
}

IB_TEST(visit_mut_correct)
{
    auto document = DocumentMut::from_str(INPUT).unwrap();
    auto visitor = NormalizeDependencyTablesVisitor{};
    visit_mut::visit_document_mut(visitor, document);
    ib::assert_eq(document.to_string(), VISIT_MUT_OUTPUT);
}

struct ScalarCounter
{
    usize strings = 0;
    usize integers = 0;
    usize floats = 0;
    usize booleans = 0;
    usize datetimes = 0;
    usize arrays_of_tables = 0;
    usize inline_tables = 0;

public:
    void visit_string(const Formatted<String>&) { ++strings; }

    void visit_integer(const Formatted<i64>&) { ++integers; }

    void visit_float(const Formatted<f64>&) { ++floats; }

    void visit_boolean(const Formatted<bool>&) { ++booleans; }

    void visit_datetime(const Formatted<Datetime>&) { ++datetimes; }

    void visit_array_of_tables(const ArrayOfTables& node)
    {
        ++arrays_of_tables;
        visit::visit_array_of_tables(*this, node);
    }

    void visit_inline_table(const InlineTable& node)
    {
        ++inline_tables;
        visit::visit_inline_table(*this, node);
    }
};

struct Doubler
{
    void visit_integer_mut(Formatted<i64>& node)
    {
        auto decor = node.decor().clone();
        node = Formatted<i64>{node.value() * 2};
        node.decor_mut() = mem::move(decor);
    }
};

static constexpr auto SCALARS =
    Str{"a = [1, 0x2, { b = 3 }] # c\nd = 1.5\n[[e]]\nf = true\ng = 1979-05-27\n[[e]]\nh = 'i'\n"};

IB_TEST(visit_scalars)
{
    const auto document = DocumentMut::from_str(SCALARS).unwrap();
    auto counter = ScalarCounter{};
    visit::visit_document(counter, document);
    ib::assert_eq(counter.strings, 1U);
    ib::assert_eq(counter.integers, 3U);
    ib::assert_eq(counter.floats, 1U);
    ib::assert_eq(counter.booleans, 1U);
    ib::assert_eq(counter.datetimes, 1U);
    ib::assert_eq(counter.arrays_of_tables, 1U);
    ib::assert_eq(counter.inline_tables, 1U);
}

IB_TEST(visit_mut_scalars)
{
    auto document = DocumentMut::from_str(SCALARS).unwrap();
    auto doubler = Doubler{};
    visit_mut::visit_document_mut(doubler, document);
    ib::assert_eq(
        document.to_string(), "a = [2, 4, { b = 6 }] # c\nd = 1.5\n[[e]]\nf = true\ng = 1979-05-27\n[[e]]\nh = 'i'\n");
}

}  // namespace ib::toml_edit::test
