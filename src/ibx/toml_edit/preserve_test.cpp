// SPDX-FileCopyrightText: 2026 iFarbod
//
// SPDX-License-Identifier: LicenseRef-Proprietary

#include "ib/test/test.hpp"
#include "toml_edit.hpp"
#include "toml_edit/testdata.hpp"

/// an edit changes nothing but the edited value or key, in every valid document of the test suites
namespace ib::toml_edit::test::preserve
{

/// the ranges of the values in a document, containers are in front of what is in them
struct FindSpans
{
    Vec<Range<usize>> spans{};

public:
    void visit_value(const Value& node)
    {
        // a table that is only a part of a dotted key is not written anywhere
        const auto table = node.as_inline_table();
        if (!table || !table->is_dotted())
        {
            spans.push(*node.span());
        }
        visit::visit_value(*this, node);
    }
};

/// replaces the value with an index, but keeps what is around it
struct Replace
{
    static constexpr auto TEXT = Str{"'changed'"};

    usize index;
    usize pos = 0;

public:
    void visit_value_mut(Value& node)
    {
        const auto table = node.as_inline_table();
        if (table && table->is_dotted())
        {
            return visit_mut::visit_value_mut(*this, node);
        }
        if (pos++ != index)
        {
            return visit_mut::visit_value_mut(*this, node);
        }
        auto val = Value::from_str(TEXT).unwrap();
        val.decor_mut() = node.decor().clone();
        node = mem::move(val);
    }
};

/// what is done with the keys of a table, `f(table)` for the one with an index
template <typename F>
struct AtTable
{
    F& f;
    usize index;
    usize pos = 0;

public:
    void visit_table_mut(Table& node)
    {
        if (pos++ == index)
        {
            return f(node);
        }
        visit_mut::visit_table_mut(*this, node);
    }
};

struct CountTables
{
    usize count = 0;

public:
    void visit_table(const Table& node)
    {
        ++count;
        visit::visit_table(*this, node);
    }
};

static auto parse(Str input) -> DocumentMut
{
    return DocumentMut::from_str(input).unwrap();
}

/// `f(path, input)` for the documents that are written like they were read. the others have a byte order mark, a
/// carriage return, or no line break at their end
static auto for_each_document(auto&& f) -> usize
{
    auto count = usize{0};
    const auto visit = [&](Slice<const testdata::File> files, bool check_version)
    {
        for (const auto& file : files)
        {
            if (!file.path.starts_with("valid/") || !file.path.ends_with(".toml") ||
                (check_version && !toml_parser::testdata::is_toml_1_1(file.path)) ||
                parse(file.data).to_string() != file.data)
            {
                continue;
            }
            f(file.path, file.data);
            ++count;
        }
    };
    visit(toml_parser::testdata::toml_test(), true);
    visit(testdata::fixtures(), false);
    return count;
}

IB_TEST(replace_value)
{
    auto values = usize{0};
    const auto documents = for_each_document(
        [&](Str path, Str input)
        {
            const auto source = Document<Str>::parse(input).unwrap();
            auto find = FindSpans{};
            visit::visit_table(find, source.as_table());
            for (auto i = usize{0}; i < find.spans.len(); ++i)
            {
                auto doc = parse(input);
                auto replace = Replace{i};
                visit_mut::visit_document_mut(replace, doc);

                const auto span = find.spans[i];
                const auto expected =
                    string::format("{}{}{}", input[{0, span.m_start}], Replace::TEXT, input[{span.m_end, input.len()}]);
                const auto actual = doc.to_string();
                ib::assert_(actual == expected, "{} [{}..{}]:\n{}", path, span.m_start, span.m_end, actual);
            }
            values += find.spans.len();
        });
    ib::assert_(documents > 150 && values > 1000, "{} documents, {} values", documents, values);
}

/// the text that is not in `other`, if the rest is the same in both
static auto only_difference(Str text, Str other) -> Option<Range<usize>>
{
    if (text.len() < other.len())
    {
        return {};
    }
    auto start = usize{0};
    while (start < other.len() && text[start] == other[start])
    {
        ++start;
    }
    const auto end = start + (text.len() - other.len());
    return text[{end, text.len()}] == other[{start, other.len()}] ? Option<Range<usize>>{Range<usize>{start, end}}
                                                                  : Option<Range<usize>>{};
}

static void at_table(DocumentMut& doc, usize index, auto&& f)
{
    auto visitor = AtTable{f, index};
    visitor.visit_table_mut(doc.as_table_mut());
}

IB_TEST(insert_and_remove_key)
{
    auto tables = usize{0};
    for_each_document(
        [&](Str path, Str input)
        {
            auto count = CountTables{};
            const auto source = parse(input);
            count.visit_table(source.as_table());
            for (auto i = usize{0}; i < count.count; ++i)
            {
                auto doc = parse(input);
                auto is_dotted = false;
                at_table(doc, i,
                    [&](Table& table)
                    {
                        is_dotted = table.is_dotted();
                        table.insert("new_key", Item{Value{1}});
                    });
                const auto text = doc.to_string();
                const auto range = only_difference(text.as_str(), input);
                ib::assert_(range.is_some(), "{} table {}:\n{}", path, i, text);
                const auto added = text.as_str()[*range];
                ib::assert_(added.contains("new_key = 1\n"), "{} table {}: `{}`", path, i, added);

                at_table(doc, i, [&](Table& table) { table.remove("new_key").unwrap(); });
                ib::assert_(doc.to_string() == input, "{} table {}:\n{}", path, i, doc.to_string());
            }
            tables += count.count;
        });
    ib::assert_(tables > 300, "{} tables", tables);
}

IB_TEST(remove_value)
{
    auto values = usize{0};
    for_each_document(
        [&](Str path, Str input)
        {
            auto count = CountTables{};
            const auto source = parse(input);
            count.visit_table(source.as_table());
            for (auto i = usize{0}; i < count.count; ++i)
            {
                auto keys = Vec<String>{};
                auto first = parse(input);
                at_table(first, i,
                    [&](Table& table)
                    {
                        for (auto iter = table.iter(); const auto entry = iter.next();)
                        {
                            if (entry->get<1>().is_value())
                            {
                                keys.push(String::from(entry->get<0>()));
                            }
                        }
                    });
                for (const auto& key : keys)
                {
                    auto doc = parse(input);
                    at_table(doc, i, [&](Table& table) { table.remove(key.as_str()).unwrap(); });
                    const auto text = doc.to_string();
                    const auto range = only_difference(input, text.as_str());
                    ib::assert_(range.is_some(), "{} key `{}`:\n{}", path, key, text);
                    ib::assert_(input[*range].contains('='), "{} key `{}`: {}", path, key, input[*range]);
                }
                values += keys.len();
            }
        });
    ib::assert_(values > 500, "{} values", values);
}

}  // namespace ib::toml_edit::test::preserve
