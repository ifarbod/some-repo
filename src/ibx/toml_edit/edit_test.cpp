// Copyright (c) Individual contributors to toml-rs
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: ported from toml-rs' crates/toml_edit/tests/testsuite/edit.rs to the ib standard library (no STL).
// See docs/THIRD_PARTY.md.

#include "ib/test/test.hpp"
#include "toml_edit/rust_debug.hpp"

namespace ib::toml_edit::test
{

struct RoundTrip
{
    Str input;
    Str expected;
};

static auto given(Str input) -> DocumentMut
{
    return DocumentMut::from_str(input).unwrap();
}

IB_TEST(parsed_document_outlives_input)
{
    auto document = DocumentMut{};
    {
        const auto owned = String::from("# leading comment\n"
                                        "[ parent . 'child' ] # header\n"
                                        "value = { dotted . key = [ 1, 2, ], other = 'text' } # value\n"
                                        "\n"
                                        "[[ parent . 'entries' ]] # first\n"
                                        "name = \"first\"\n"
                                        "\n"
                                        "[[ parent . 'entries' ]] # second\n"
                                        "name = \"second\"\n"
                                        "# trailing comment\n");
        document = DocumentMut::from_str(owned.as_str()).unwrap();
    }
    const auto input = Str{"# leading comment\n"
                           "[ parent . 'child' ] # header\n"
                           "value = { dotted . key = [ 1, 2, ], other = 'text' } # value\n"
                           "\n"
                           "[[ parent . 'entries' ]] # first\n"
                           "name = \"first\"\n"
                           "\n"
                           "[[ parent . 'entries' ]] # second\n"
                           "name = \"second\"\n"
                           "# trailing comment\n"};
    ib::assert_eq(document.to_string(), input);

    auto& name = *document["parent"]["entries"][1]["name"].as_value_mut();
    auto decor = name.decor().clone();
    name = Value{"updated"};
    name.decor_mut() = mem::move(decor);

    const auto pos = *input.find("\"second\"");
    ib::assert_eq(document.to_string(),
        string::format("{}\"updated\"{}", input[{0, pos}], input[{pos + Str{"\"second\""}.len(), input.len()}]));
}

IB_TEST(parse_error_outlives_input)
{
    auto res = Option<TomlError>{};
    {
        const auto input = String::from("[table]\n"
                                        "key = 1\n"
                                        "[table]\n"
                                        "key = 2\n");
        res = DocumentMut::from_str(input.as_str()).err();
    }
    ib::assert_eq(res->message(), "duplicate key");
    ib::assert_eq(string::format("{}", *res).contains("[table]"), true);
}

IB_TEST(document_display_propagates_write_errors)
{
    // the writers of ib cannot fail, only the first half of the upstream test applies
    auto document = DocumentMut::from_str("# comment\r\n"
                                          "[table]\r\n"
                                          "value = { dotted.key = [1, 2] }\r\n")
                        .unwrap();
    document["table"]["new key"] = value("new value");
    const auto output = document.to_string();
    ib::assert_eq(output.contains('\r'), false);
    ib::assert_eq(string::format("{}", document), output);
}

IB_TEST(assign_whitespace)
{
    const auto document =
        DocumentMut::from_str("\n"
                              " # top comment\n"
                              " [ grandparent . parent ]  # table comment\n"
                              " # table-value sep comment\n"
                              " key . child = 'value' # key comment\n"
                              " key . inline-empty = { }  # empty inline-table comment\n"
                              " key . inline = { inline . child = 'inline-value' }  # inline-table comment\n"
                              " key . array-empty = [  # inside empty array comment\n"
                              " ] # after empty array comment\n"
                              " key . array = [ # start of array comment\n"
                              "   'one' , # one comment\n"
                              "   'two' , # two comment\n"
                              "] # after array comment\n"
                              " # table-table sep comment\n"
                              " [ another . table ]  # table comment\n"
                              " # final comment\n")
            .unwrap();
    ib::assert_eq(toml_parser::rust_debug::to_string(document),
        Str{"DocumentMut {\n"
            "    root: Table(\n"
            "        Table {\n"
            "            decor: Decor {\n"
            "                prefix: \"default\",\n"
            "                suffix: \"default\",\n"
            "            },\n"
            "            implicit: false,\n"
            "            dotted: false,\n"
            "            doc_position: None,\n"
            "            span: None,\n"
            "            items: {\n"
            "                Key {\n"
            "                    key: \"grandparent\",\n"
            "                    repr: Some(\n"
            "                        \"grandparent\",\n"
            "                    ),\n"
            "                    leaf_decor: Decor {\n"
            "                        prefix: \"default\",\n"
            "                        suffix: \"default\",\n"
            "                    },\n"
            "                    dotted_decor: Decor {\n"
            "                        prefix: empty,\n"
            "                        suffix: \" \",\n"
            "                    },\n"
            "                }: Table(\n"
            "                    Table {\n"
            "                        decor: Decor {\n"
            "                            prefix: \"default\",\n"
            "                            suffix: \"default\",\n"
            "                        },\n"
            "                        implicit: true,\n"
            "                        dotted: false,\n"
            "                        doc_position: None,\n"
            "                        span: None,\n"
            "                        items: {\n"
            "                            Key {\n"
            "                                key: \"parent\",\n"
            "                                repr: Some(\n"
            "                                    \"parent\",\n"
            "                                ),\n"
            "                                leaf_decor: Decor {\n"
            "                                    prefix: \" \",\n"
            "                                    suffix: \" \",\n"
            "                                },\n"
            "                                dotted_decor: Decor {\n"
            "                                    prefix: \" \",\n"
            "                                    suffix: empty,\n"
            "                                },\n"
            "                            }: Table(\n"
            "                                Table {\n"
            "                                    decor: Decor {\n"
            "                                        prefix: \"\\n # top comment\\n \",\n"
            "                                        suffix: \"  # table comment\",\n"
            "                                    },\n"
            "                                    implicit: false,\n"
            "                                    dotted: false,\n"
            "                                    doc_position: Some(\n"
            "                                        1,\n"
            "                                    ),\n"
            "                                    span: None,\n"
            "                                    items: {\n"
            "                                        Key {\n"
            "                                            key: \"key\",\n"
            "                                            repr: Some(\n"
            "                                                \"key\",\n"
            "                                            ),\n"
            "                                            leaf_decor: Decor {\n"
            "                                                prefix: \"default\",\n"
            "                                                suffix: \"default\",\n"
            "                                            },\n"
            "                                            dotted_decor: Decor {\n"
            "                                                prefix: empty,\n"
            "                                                suffix: \" \",\n"
            "                                            },\n"
            "                                        }: Table(\n"
            "                                            Table {\n"
            "                                                decor: Decor {\n"
            "                                                    prefix: \"default\",\n"
            "                                                    suffix: \"default\",\n"
            "                                                },\n"
            "                                                implicit: true,\n"
            "                                                dotted: true,\n"
            "                                                doc_position: None,\n"
            "                                                span: None,\n"
            "                                                items: {\n"
            "                                                    Key {\n"
            "                                                        key: \"child\",\n"
            "                                                        repr: Some(\n"
            "                                                            \"child\",\n"
            "                                                        ),\n"
            "                                                        leaf_decor: Decor {\n"
            "                                                            prefix: \" # table-value sep comment\\n \",\n"
            "                                                            suffix: \" \",\n"
            "                                                        },\n"
            "                                                        dotted_decor: Decor {\n"
            "                                                            prefix: \" \",\n"
            "                                                            suffix: empty,\n"
            "                                                        },\n"
            "                                                    }: Value(\n"
            "                                                        String(\n"
            "                                                            Formatted {\n"
            "                                                                value: \"value\",\n"
            "                                                                repr: \"'value'\",\n"
            "                                                                decor: Decor {\n"
            "                                                                    prefix: \" \",\n"
            "                                                                    suffix: \" # key comment\",\n"
            "                                                                },\n"
            "                                                            },\n"
            "                                                        ),\n"
            "                                                    ),\n"
            "                                                    Key {\n"
            "                                                        key: \"inline-empty\",\n"
            "                                                        repr: Some(\n"
            "                                                            \"inline-empty\",\n"
            "                                                        ),\n"
            "                                                        leaf_decor: Decor {\n"
            "                                                            prefix: \" \",\n"
            "                                                            suffix: \" \",\n"
            "                                                        },\n"
            "                                                        dotted_decor: Decor {\n"
            "                                                            prefix: \" \",\n"
            "                                                            suffix: empty,\n"
            "                                                        },\n"
            "                                                    }: Value(\n"
            "                                                        InlineTable(\n"
            "                                                            InlineTable {\n"
            "                                                                trailing: \" \",\n"
            "                                                                trailing_comma: false,\n"
            "                                                                implicit: false,\n"
            "                                                                decor: Decor {\n"
            "                                                                    prefix: \" \",\n"
            "                                                                    suffix: \"  # empty inline-table "
            "comment\",\n"
            "                                                                },\n"
            "                                                                span: None,\n"
            "                                                                dotted: false,\n"
            "                                                                items: {},\n"
            "                                                            },\n"
            "                                                        ),\n"
            "                                                    ),\n"
            "                                                    Key {\n"
            "                                                        key: \"inline\",\n"
            "                                                        repr: Some(\n"
            "                                                            \"inline\",\n"
            "                                                        ),\n"
            "                                                        leaf_decor: Decor {\n"
            "                                                            prefix: \" \",\n"
            "                                                            suffix: \" \",\n"
            "                                                        },\n"
            "                                                        dotted_decor: Decor {\n"
            "                                                            prefix: \" \",\n"
            "                                                            suffix: empty,\n"
            "                                                        },\n"
            "                                                    }: Value(\n"
            "                                                        InlineTable(\n"
            "                                                            InlineTable {\n"
            "                                                                trailing: empty,\n"
            "                                                                trailing_comma: false,\n"
            "                                                                implicit: false,\n"
            "                                                                decor: Decor {\n"
            "                                                                    prefix: \" \",\n"
            "                                                                    suffix: \"  # inline-table "
            "comment\",\n"
            "                                                                },\n"
            "                                                                span: None,\n"
            "                                                                dotted: false,\n"
            "                                                                items: {\n"
            "                                                                    Key {\n"
            "                                                                        key: \"inline\",\n"
            "                                                                        repr: Some(\n"
            "                                                                            \"inline\",\n"
            "                                                                        ),\n"
            "                                                                        leaf_decor: Decor {\n"
            "                                                                            prefix: \"default\",\n"
            "                                                                            suffix: \"default\",\n"
            "                                                                        },\n"
            "                                                                        dotted_decor: Decor {\n"
            "                                                                            prefix: empty,\n"
            "                                                                            suffix: \" \",\n"
            "                                                                        },\n"
            "                                                                    }: Value(\n"
            "                                                                        InlineTable(\n"
            "                                                                            InlineTable {\n"
            "                                                                                trailing: empty,\n"
            "                                                                                trailing_comma: false,\n"
            "                                                                                implicit: true,\n"
            "                                                                                decor: Decor {\n"
            "                                                                                    prefix: \"default\",\n"
            "                                                                                    suffix: \"default\",\n"
            "                                                                                },\n"
            "                                                                                span: None,\n"
            "                                                                                dotted: true,\n"
            "                                                                                items: {\n"
            "                                                                                    Key {\n"
            "                                                                                        key: \"child\",\n"
            "                                                                                        repr: Some(\n"
            "                                                                                            \"child\",\n"
            "                                                                                        ),\n"
            "                                                                                        leaf_decor: Decor "
            "{\n"
            "                                                                                            prefix: \" "
            "\",\n"
            "                                                                                            suffix: \" "
            "\",\n"
            "                                                                                        },\n"
            "                                                                                        dotted_decor: "
            "Decor {\n"
            "                                                                                            prefix: \" "
            "\",\n"
            "                                                                                            suffix: "
            "empty,\n"
            "                                                                                        },\n"
            "                                                                                    }: Value(\n"
            "                                                                                        String(\n"
            "                                                                                            Formatted {\n"
            "                                                                                                value: "
            "\"inline-value\",\n"
            "                                                                                                repr: "
            "\"'inline-value'\",\n"
            "                                                                                                decor: "
            "Decor {\n"
            "                                                                                                    "
            "prefix: \" \",\n"
            "                                                                                                    "
            "suffix: \" \",\n"
            "                                                                                                },\n"
            "                                                                                            },\n"
            "                                                                                        ),\n"
            "                                                                                    ),\n"
            "                                                                                },\n"
            "                                                                            },\n"
            "                                                                        ),\n"
            "                                                                    ),\n"
            "                                                                },\n"
            "                                                            },\n"
            "                                                        ),\n"
            "                                                    ),\n"
            "                                                    Key {\n"
            "                                                        key: \"array-empty\",\n"
            "                                                        repr: Some(\n"
            "                                                            \"array-empty\",\n"
            "                                                        ),\n"
            "                                                        leaf_decor: Decor {\n"
            "                                                            prefix: \" \",\n"
            "                                                            suffix: \" \",\n"
            "                                                        },\n"
            "                                                        dotted_decor: Decor {\n"
            "                                                            prefix: \" \",\n"
            "                                                            suffix: empty,\n"
            "                                                        },\n"
            "                                                    }: Value(\n"
            "                                                        Array(\n"
            "                                                            Array {\n"
            "                                                                trailing: \"  # inside empty array "
            "comment\\n \",\n"
            "                                                                trailing_comma: false,\n"
            "                                                                decor: Decor {\n"
            "                                                                    prefix: \" \",\n"
            "                                                                    suffix: \" # after empty array "
            "comment\",\n"
            "                                                                },\n"
            "                                                                span: None,\n"
            "                                                                values: [],\n"
            "                                                            },\n"
            "                                                        ),\n"
            "                                                    ),\n"
            "                                                    Key {\n"
            "                                                        key: \"array\",\n"
            "                                                        repr: Some(\n"
            "                                                            \"array\",\n"
            "                                                        ),\n"
            "                                                        leaf_decor: Decor {\n"
            "                                                            prefix: \" \",\n"
            "                                                            suffix: \" \",\n"
            "                                                        },\n"
            "                                                        dotted_decor: Decor {\n"
            "                                                            prefix: \" \",\n"
            "                                                            suffix: empty,\n"
            "                                                        },\n"
            "                                                    }: Value(\n"
            "                                                        Array(\n"
            "                                                            Array {\n"
            "                                                                trailing: \" # two comment\\n\",\n"
            "                                                                trailing_comma: true,\n"
            "                                                                decor: Decor {\n"
            "                                                                    prefix: \" \",\n"
            "                                                                    suffix: \" # after array comment\",\n"
            "                                                                },\n"
            "                                                                span: None,\n"
            "                                                                values: [\n"
            "                                                                    Value(\n"
            "                                                                        String(\n"
            "                                                                            Formatted {\n"
            "                                                                                value: \"one\",\n"
            "                                                                                repr: \"'one'\",\n"
            "                                                                                decor: Decor {\n"
            "                                                                                    prefix: \" # start of "
            "array comment\\n   \",\n"
            "                                                                                    suffix: \" \",\n"
            "                                                                                },\n"
            "                                                                            },\n"
            "                                                                        ),\n"
            "                                                                    ),\n"
            "                                                                    Value(\n"
            "                                                                        String(\n"
            "                                                                            Formatted {\n"
            "                                                                                value: \"two\",\n"
            "                                                                                repr: \"'two'\",\n"
            "                                                                                decor: Decor {\n"
            "                                                                                    prefix: \" # one "
            "comment\\n   \",\n"
            "                                                                                    suffix: \" \",\n"
            "                                                                                },\n"
            "                                                                            },\n"
            "                                                                        ),\n"
            "                                                                    ),\n"
            "                                                                ],\n"
            "                                                            },\n"
            "                                                        ),\n"
            "                                                    ),\n"
            "                                                },\n"
            "                                            },\n"
            "                                        ),\n"
            "                                    },\n"
            "                                },\n"
            "                            ),\n"
            "                        },\n"
            "                    },\n"
            "                ),\n"
            "                Key {\n"
            "                    key: \"another\",\n"
            "                    repr: Some(\n"
            "                        \"another\",\n"
            "                    ),\n"
            "                    leaf_decor: Decor {\n"
            "                        prefix: \"default\",\n"
            "                        suffix: \"default\",\n"
            "                    },\n"
            "                    dotted_decor: Decor {\n"
            "                        prefix: empty,\n"
            "                        suffix: \" \",\n"
            "                    },\n"
            "                }: Table(\n"
            "                    Table {\n"
            "                        decor: Decor {\n"
            "                            prefix: \"default\",\n"
            "                            suffix: \"default\",\n"
            "                        },\n"
            "                        implicit: true,\n"
            "                        dotted: false,\n"
            "                        doc_position: None,\n"
            "                        span: None,\n"
            "                        items: {\n"
            "                            Key {\n"
            "                                key: \"table\",\n"
            "                                repr: Some(\n"
            "                                    \"table\",\n"
            "                                ),\n"
            "                                leaf_decor: Decor {\n"
            "                                    prefix: \" \",\n"
            "                                    suffix: \" \",\n"
            "                                },\n"
            "                                dotted_decor: Decor {\n"
            "                                    prefix: \" \",\n"
            "                                    suffix: empty,\n"
            "                                },\n"
            "                            }: Table(\n"
            "                                Table {\n"
            "                                    decor: Decor {\n"
            "                                        prefix: \" # table-table sep comment\\n \",\n"
            "                                        suffix: \"  # table comment\",\n"
            "                                    },\n"
            "                                    implicit: false,\n"
            "                                    dotted: false,\n"
            "                                    doc_position: Some(\n"
            "                                        2,\n"
            "                                    ),\n"
            "                                    span: None,\n"
            "                                    items: {},\n"
            "                                },\n"
            "                            ),\n"
            "                        },\n"
            "                    },\n"
            "                ),\n"
            "            },\n"
            "        },\n"
            "    ),\n"
            "    trailing: \" # final comment\\n\",\n"
            "}\n"});
}

IB_TEST(test_add_root_decor)
{
    auto doc = given("[package]\n"
                     "name = \"hello\"\n"
                     "version = \"1.0.0\"\n"
                     "\n"
                     "[[bin]]\n"
                     "name = \"world\"\n"
                     "path = \"src/bin/world/main.rs\"\n"
                     "\n"
                     "[dependencies]\n"
                     "nom = \"4.0\" # future is here\n"
                     "\n"
                     "[[bin]]\n"
                     "name = \"delete me please\"\n"
                     "path = \"src/bin/dmp/main.rs\"");
    const auto edit = [](DocumentMut& document)
    {
        document->decor_mut().set_prefix("# Some Header\n\n");
        document->decor_mut().set_suffix("# Some Footer");
        document.set_trailing("\n\ntrailing...");
    };
    edit(doc);
    ib::assert_eq(doc.to_string(), "# Some Header\n"
                                   "\n"
                                   "[package]\n"
                                   "name = \"hello\"\n"
                                   "version = \"1.0.0\"\n"
                                   "\n"
                                   "[[bin]]\n"
                                   "name = \"world\"\n"
                                   "path = \"src/bin/world/main.rs\"\n"
                                   "\n"
                                   "[dependencies]\n"
                                   "nom = \"4.0\" # future is here\n"
                                   "\n"
                                   "[[bin]]\n"
                                   "name = \"delete me please\"\n"
                                   "path = \"src/bin/dmp/main.rs\"\n"
                                   "# Some Footer\n"
                                   "\n"
                                   "trailing...");
}

IB_TEST(test_no_root_decor)
{
    auto doc = given("[package]\n"
                     "name = \"hello\"\n"
                     "version = \"1.0.0\"\n"
                     "\n"
                     "[[bin]]\n"
                     "name = \"world\"\n"
                     "path = \"src/bin/world/main.rs\"\n"
                     "\n"
                     "[dependencies]\n"
                     "nom = \"4.0\" # future is here\n"
                     "\n"
                     "[[bin]]\n"
                     "name = \"delete me please\"\n"
                     "path = \"src/bin/dmp/main.rs\"");
    const auto edit = [](DocumentMut& document)
    {
        ib::assert_eq(document->decor().prefix().is_none(), true);
        ib::assert_eq(document->decor().suffix().is_none(), true);
        document.set_trailing("\n\ntrailing...");
    };
    edit(doc);
    ib::assert_eq(doc.to_string(), "[package]\n"
                                   "name = \"hello\"\n"
                                   "version = \"1.0.0\"\n"
                                   "\n"
                                   "[[bin]]\n"
                                   "name = \"world\"\n"
                                   "path = \"src/bin/world/main.rs\"\n"
                                   "\n"
                                   "[dependencies]\n"
                                   "nom = \"4.0\" # future is here\n"
                                   "\n"
                                   "[[bin]]\n"
                                   "name = \"delete me please\"\n"
                                   "path = \"src/bin/dmp/main.rs\"\n"
                                   "\n"
                                   "\n"
                                   "trailing...");
}

IB_TEST(test_insert_leaf_table)
{
    auto doc = given("[servers]\n"
                     "\n"
                     "        [servers.alpha]\n"
                     "        ip = \"10.0.0.1\"\n"
                     "        dc = \"eqdc10\"\n"
                     "\n"
                     "        [other.table]");
    const auto edit = [](Table& root)
    {
        root["servers"]["beta"] = table();
        root["servers"]["beta"]["ip"] = value("10.0.0.2");
        root["servers"]["beta"]["dc"] = value("eqdc10");
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "[servers]\n"
                                   "\n"
                                   "        [servers.alpha]\n"
                                   "        ip = \"10.0.0.1\"\n"
                                   "        dc = \"eqdc10\"\n"
                                   "\n"
                                   "[servers.beta]\n"
                                   "ip = \"10.0.0.2\"\n"
                                   "dc = \"eqdc10\"\n"
                                   "\n"
                                   "        [other.table]\n");
}

IB_TEST(test_inserted_leaf_table_goes_after_last_sibling)
{
    auto doc = given("\n"
                     "        [package]\n"
                     "        [dependencies]\n"
                     "        [[example]]\n"
                     "        [dependencies.opencl]\n"
                     "        [dev-dependencies]");
    const auto edit = [](Table& root) { root["dependencies"]["newthing"] = table(); };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        [package]\n"
                                   "        [dependencies]\n"
                                   "        [[example]]\n"
                                   "        [dependencies.opencl]\n"
                                   "\n"
                                   "[dependencies.newthing]\n"
                                   "        [dev-dependencies]\n");
}

IB_TEST(test_inserting_tables_from_different_parsed_docs)
{
    auto doc = given("[a]");
    const auto edit = [](Table& root)
    {
        const auto other = DocumentMut::from_str("[b]").unwrap();
        root["b"] = other["b"].clone();
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "[a]\n"
                                   "[b]\n");
}

IB_TEST(test_insert_nonleaf_table)
{
    auto doc = given("\n"
                     "        [other.table]");
    const auto edit = [](Table& root)
    {
        root["servers"] = table();
        root["servers"]["alpha"] = table();
        root["servers"]["alpha"]["ip"] = value("10.0.0.1");
        root["servers"]["alpha"]["dc"] = value("eqdc10");
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        [other.table]\n"
                                   "\n"
                                   "[servers]\n"
                                   "\n"
                                   "[servers.alpha]\n"
                                   "ip = \"10.0.0.1\"\n"
                                   "dc = \"eqdc10\"\n");
}

IB_TEST(test_insert_array)
{
    auto doc = given("\n"
                     "        [package]\n"
                     "        title = \"withoutarray\"");
    const auto edit = [](Table& root)
    {
        root["bin"] = array();
        ib::assert_eq(root["bin"].is_array_of_tables(), true);
        auto& bin = *root["bin"].as_array_of_tables_mut();
        auto first = Table{};
        first["hello"] = value("world");
        bin.push(mem::move(first));
        bin.push(Table{});
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        [package]\n"
                                   "        title = \"withoutarray\"\n"
                                   "\n"
                                   "[[bin]]\n"
                                   "hello = \"world\"\n"
                                   "\n"
                                   "[[bin]]\n");
}

IB_TEST(test_insert_values)
{
    auto doc = given("\n"
                     "        [tbl.son]");
    const auto edit = [](Table& root)
    {
        root["tbl"]["key1"] = value("value1");
        root["tbl"]["key2"] = value(42);
        root["tbl"]["key3"] = value(8.1415926);
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "[tbl]\n"
                                   "key1 = \"value1\"\n"
                                   "key2 = 42\n"
                                   "key3 = 8.1415926\n"
                                   "\n"
                                   "        [tbl.son]\n");
}

IB_TEST(test_insert_key_with_quotes)
{
    auto doc = given("\n"
                     "        [package]\n"
                     "        name = \"foo\"\n"
                     "\n"
                     "        [target]\n"
                     "        ");
    const auto edit = [](Table& root)
    {
        root["target"]["cfg(target_os = \"linux\")"] = table();
        root["target"]["cfg(target_os = \"linux\")"]["dependencies"] = table();
        root["target"]["cfg(target_os = \"linux\")"]["dependencies"]["name"] = value("dep");
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        [package]\n"
                                   "        name = \"foo\"\n"
                                   "\n"
                                   "        [target]\n"
                                   "\n"
                                   "[target.'cfg(target_os = \"linux\")']\n"
                                   "\n"
                                   "[target.'cfg(target_os = \"linux\")'.dependencies]\n"
                                   "name = \"dep\"\n"
                                   "        ");
}

IB_TEST(test_remove_leaf_table)
{
    auto doc = given("\n"
                     "        [servers]\n"
                     "\n"
                     "        # Indentation (tabs and/or spaces) is allowed but not required\n"
                     "[servers.alpha]\n"
                     "        ip = \"10.0.0.1\"\n"
                     "        dc = \"eqdc10\"\n"
                     "\n"
                     "        [servers.beta]\n"
                     "        ip = \"10.0.0.2\"\n"
                     "        dc = \"eqdc10\"");
    const auto edit = [](Table& root)
    { ib::assert_eq(root["servers"].as_table_mut()->remove("alpha").is_some(), true); };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        [servers]\n"
                                   "\n"
                                   "        [servers.beta]\n"
                                   "        ip = \"10.0.0.2\"\n"
                                   "        dc = \"eqdc10\"\n");
}

IB_TEST(test_remove_nonleaf_table)
{
    auto doc = given("\n"
                     "        title = \"not relevant\"\n"
                     "\n"
                     "        # comment 1\n"
                     "        [a.b.c] # comment 1.1\n"
                     "        key1 = 1 # comment 1.2\n"
                     "        # comment 2\n"
                     "        [b] # comment 2.1\n"
                     "        key2 = 2 # comment 2.2\n"
                     "\n"
                     "        # comment 3\n"
                     "        [a] # comment 3.1\n"
                     "        key3 = 3 # comment 3.2\n"
                     "        [[a.'array']]\n"
                     "        b = 1\n"
                     "\n"
                     "        [[a.b.c.trololololololo]] # ohohohohoho\n"
                     "        c = 2\n"
                     "        key3 = 42\n"
                     "\n"
                     "           # comment on some other table\n"
                     "           [some.other.table]\n"
                     "\n"
                     "\n"
                     "\n"
                     "\n"
                     "        # comment 4\n"
                     "        [a.b] # comment 4.1\n"
                     "        key4 = 4 # comment 4.2\n"
                     "        key41 = 41 # comment 4.3\n"
                     "\n"
                     "\n"
                     "    ");
    const auto edit = [](Table& root) { ib::assert_eq(root.remove("a").is_some(), true); };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        title = \"not relevant\"\n"
                                   "        # comment 2\n"
                                   "        [b] # comment 2.1\n"
                                   "        key2 = 2 # comment 2.2\n"
                                   "\n"
                                   "           # comment on some other table\n"
                                   "           [some.other.table]\n"
                                   "\n"
                                   "\n"
                                   "    ");
}

IB_TEST(test_remove_array_entry)
{
    auto doc = given("\n"
                     "        [package]\n"
                     "        name = \"hello\"\n"
                     "        version = \"1.0.0\"\n"
                     "\n"
                     "        [[bin]]\n"
                     "        name = \"world\"\n"
                     "        path = \"src/bin/world/main.rs\"\n"
                     "\n"
                     "        [dependencies]\n"
                     "        nom = \"4.0\" # future is here\n"
                     "\n"
                     "        [[bin]]\n"
                     "        name = \"delete me please\"\n"
                     "        path = \"src/bin/dmp/main.rs\"");
    const auto edit = [](Table& root)
    {
        auto& bin = *root["bin"].as_array_of_tables_mut();
        ib::assert_eq(bin.len(), 2U);
        IB_DISCARD(bin.remove(1));
        ib::assert_eq(bin.len(), 1U);
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        [package]\n"
                                   "        name = \"hello\"\n"
                                   "        version = \"1.0.0\"\n"
                                   "\n"
                                   "        [[bin]]\n"
                                   "        name = \"world\"\n"
                                   "        path = \"src/bin/world/main.rs\"\n"
                                   "\n"
                                   "        [dependencies]\n"
                                   "        nom = \"4.0\" # future is here\n");
}

IB_TEST(test_remove_array)
{
    auto doc = given("\n"
                     "        [package]\n"
                     "        name = \"hello\"\n"
                     "        version = \"1.0.0\"\n"
                     "\n"
                     "        [[bin]]\n"
                     "        name = \"world\"\n"
                     "        path = \"src/bin/world/main.rs\"\n"
                     "\n"
                     "        [dependencies]\n"
                     "        nom = \"4.0\" # future is here\n"
                     "\n"
                     "        [[bin]]\n"
                     "        name = \"delete me please\"\n"
                     "        path = \"src/bin/dmp/main.rs\"");
    const auto edit = [](Table& root) { ib::assert_eq(root.remove("bin").is_some(), true); };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        [package]\n"
                                   "        name = \"hello\"\n"
                                   "        version = \"1.0.0\"\n"
                                   "\n"
                                   "        [dependencies]\n"
                                   "        nom = \"4.0\" # future is here\n");
}

IB_TEST(test_remove_value)
{
    auto doc = given("\n"
                     "        name = \"hello\"\n"
                     "        # delete this\n"
                     "        version = \"1.0.0\" # please\n"
                     "        documentation = \"https://docs.rs/hello\"");
    const auto edit = [](Table& root)
    {
        const auto removed = root.remove("version");
        ib::assert_eq(removed.is_some(), true);
        ib::assert_eq(removed->is_value(), true);
        ib::assert_eq(removed->as_str(), Option<Str>{"1.0.0"});
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        name = \"hello\"\n"
                                   "        documentation = \"https://docs.rs/hello\"\n");
}

IB_TEST(test_remove_last_value_from_implicit)
{
    auto doc = given("\n"
                     "        [a]\n"
                     "        b = 1");
    const auto edit = [](Table& root)
    {
        auto& a = *root["a"].as_table_mut();
        a.set_implicit(true);
        ib::assert_eq(a.remove("b")->as_integer(), Option<i64>{1});
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "");
}

IB_TEST(test_sort_values)
{
    auto doc = given("\n"
                     "        [a.z]\n"
                     "\n"
                     "        [a]\n"
                     "        # this comment is attached to b\n"
                     "        b = 2 # as well as this\n"
                     "        a = 1\n"
                     "        c = 3\n"
                     "\n"
                     "        [a.y]");
    const auto edit = [](Table& root) { root["a"].as_table_mut()->sort_values(); };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        [a.z]\n"
                                   "\n"
                                   "        [a]\n"
                                   "        a = 1\n"
                                   "        # this comment is attached to b\n"
                                   "        b = 2 # as well as this\n"
                                   "        c = 3\n"
                                   "\n"
                                   "        [a.y]\n");
}

IB_TEST(test_sort_values_by)
{
    auto doc = given("\n"
                     "        [a.z]\n"
                     "\n"
                     "        [a]\n"
                     "        # this comment is attached to b\n"
                     "        b = 2 # as well as this\n"
                     "        a = 1\n"
                     "        \"c\" = 3\n"
                     "\n"
                     "        [a.y]");
    const auto edit = [](Table& root)
    {
        // by how the key is written, not by what it is: `"c"` comes before `a` because `"` comes before `a`
        root["a"].as_table_mut()->sort_values_by([](const Key& k1, const Item&, const Key& k2, const Item&) -> i32
            { return k1.display_repr().as_str().cmp(k2.display_repr().as_str()); });
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        [a.z]\n"
                                   "\n"
                                   "        [a]\n"
                                   "        \"c\" = 3\n"
                                   "        a = 1\n"
                                   "        # this comment is attached to b\n"
                                   "        b = 2 # as well as this\n"
                                   "\n"
                                   "        [a.y]\n");
}

IB_TEST(test_set_position)
{
    auto doc = given("\n"
                     "        [package]\n"
                     "        [dependencies]\n"
                     "        [dependencies.opencl]\n"
                     "        [dev-dependencies]");
    const auto edit = [](Table& root)
    {
        for (auto iter = root.iter_mut(); auto entry = iter.next();)
        {
            if (entry->get<0>() == "dependencies")
            {
                auto& tab = *entry->get<1>().as_table_mut();
                tab.set_position(isize{0});
                tab.iter_mut().next()->get<1>().as_table_mut()->set_position(isize{5});
            }
        }
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "        [dependencies]\n"
                                   "\n"
                                   "        [package]\n"
                                   "        [dev-dependencies]\n"
                                   "        [dependencies.opencl]\n");
}

IB_TEST(test_set_position_negative)
{
    auto doc = given("\n"
                     "        edition = \"2015\"\n"
                     "        [dependencies]\n"
                     "        [dependencies.opencl]\n"
                     "        [dev-dependencies]");
    const auto edit = [](Table& root)
    {
        auto entry = root.entry("package");
        auto& package = entry.or_insert_with(
            []
            {
                auto t = Table{};
                t.set_position(isize{-1});
                return Item{mem::move(t)};
            });
        package["edition"] = Item{"2024"};
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        edition = \"2015\"\n"
                                   "\n"
                                   "[package]\n"
                                   "edition = \"2024\"\n"
                                   "        [dependencies]\n"
                                   "        [dependencies.opencl]\n"
                                   "        [dev-dependencies]\n");
}

IB_TEST(test_multiple_zero_positions)
{
    auto doc = given("\n"
                     "        [package]\n"
                     "        [dependencies]\n"
                     "        [dependencies.opencl]\n"
                     "        a=\"\"\n"
                     "        [dev-dependencies]");
    const auto edit = [](Table& root)
    {
        for (auto iter = root.iter_mut(); auto entry = iter.next();)
        {
            entry->get<1>().as_table_mut()->set_position(isize{0});
        }
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        [package]\n"
                                   "        [dependencies]\n"
                                   "        [dev-dependencies]\n"
                                   "        [dependencies.opencl]\n"
                                   "        a=\"\"\n");
}

IB_TEST(test_multiple_max_usize_positions)
{
    auto doc = given("\n"
                     "        [package]\n"
                     "        [dependencies]\n"
                     "        [dependencies.opencl]\n"
                     "        a=\"\"\n"
                     "        [dev-dependencies]");
    const auto edit = [](Table& root)
    {
        for (auto iter = root.iter_mut(); auto entry = iter.next();)
        {
            entry->get<1>().as_table_mut()->set_position(num::Int<isize>::MAX);
        }
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "        [dependencies.opencl]\n"
                                   "        a=\"\"\n"
                                   "\n"
                                   "        [package]\n"
                                   "        [dependencies]\n"
                                   "        [dev-dependencies]\n");
}

IB_TEST(test_insert_replace_into_array)
{
    auto doc = given("\n"
                     "        a = [1,2,3]\n"
                     "        b = []");
    const auto edit = [](Table& root)
    {
        auto& a = *root["a"].as_array_mut();
        ib::assert_eq(a.len(), 3U);
        ib::assert_eq(a.get(2).is_some(), true);
        a.push(4);
        ib::assert_eq(a.len(), 4U);
        a.fmt();

        auto& b = *root["b"].as_array_mut();
        ib::assert_eq(b.is_empty(), true);
        b.push("hello");
        ib::assert_eq(b.len(), 1U);

        b.push(Value{"world"}.decorated("\n", "\n"));
        b.push(Value{"test"}.decorated("", ""));

        b.insert(1, "beep");
        b.insert(2, Value{"boop"}.decorated("   ", "   "));

        // it keeps the format
        ib::assert_eq(b.replace(2, "zoink").as_str(), Option<Str>{"boop"});
        // it does not
        ib::assert_eq(b.replace_formatted(4, Value{"yikes"}.decorated("  ", "")).as_str(), Option<Str>{"test"});
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        a = [1, 2, 3, 4]\n"
                                   "        b = [\"hello\", \"beep\",   \"zoink\"   ,\n"
                                   "\"world\"\n"
                                   ",  \"yikes\"]\n");
}

IB_TEST(test_remove_from_array)
{
    auto doc = given("\n"
                     "        a = [1, 2, 3, 4]\n"
                     "        b = [\"hello\"]");
    const auto edit = [](Table& root)
    {
        auto& a = *root["a"].as_array_mut();
        ib::assert_eq(a.len(), 4U);
        ib::assert_eq(a.remove(3).is_integer(), true);
        ib::assert_eq(a.len(), 3U);

        auto& b = *root["b"].as_array_mut();
        ib::assert_eq(b.len(), 1U);
        ib::assert_eq(b.remove(0).is_str(), true);
        ib::assert_eq(b.is_empty(), true);
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        a = [1, 2, 3]\n"
                                   "        b = []\n");
}

IB_TEST(test_format_array)
{
    auto doc = given("\n"
                     "    a = [\n"
                     "      1,\n"
                     "            \"2\",\n"
                     "      3.0,\n"
                     "    ]\n"
                     "    ");
    const auto edit = [](Table& root)
    {
        for (auto iter = root.iter_mut(); auto entry = iter.next();)
        {
            if (auto x = entry->get<1>().as_array_mut())
            {
                x->fmt();
            }
        }
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "    a = [1, \"2\", 3.0]\n"
                                   "    ");
}

IB_TEST(test_insert_into_inline_table)
{
    auto doc = given("\n"
                     "        a = {a=2,  c = 3}\n"
                     "        b = {}");
    const auto edit = [](Table& root)
    {
        auto& a = *root["a"].as_inline_table_mut();
        ib::assert_eq(a.len(), 2U);
        ib::assert_eq(a.contains_key("a") && a.get("c").is_some() && a.get_mut("c").is_some(), true);
        a.get_or_insert("b", 42);
        ib::assert_eq(a.len(), 3U);
        a.fmt();

        auto& b = *root["b"].as_inline_table_mut();
        ib::assert_eq(b.is_empty(), true);
        b.get_or_insert("hello", "world");
        ib::assert_eq(b.len(), 1U);
        b.fmt();
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        a = { a = 2, c = 3, b = 42 }\n"
                                   "        b = { hello = \"world\" }\n");
}

IB_TEST(test_remove_from_inline_table)
{
    auto doc = given("\n"
                     "        a = {a=2,  c = 3, b = 42}\n"
                     "        b = {'hello' = \"world\"}");
    const auto edit = [](Table& root)
    {
        auto& a = *root["a"].as_inline_table_mut();
        ib::assert_eq(a.len(), 3U);
        ib::assert_eq(a.remove("c").is_some(), true);
        ib::assert_eq(a.len(), 2U);

        auto& b = *root["b"].as_inline_table_mut();
        ib::assert_eq(b.len(), 1U);
        ib::assert_eq(b.remove("hello").is_some(), true);
        ib::assert_eq(b.is_empty(), true);
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "        a = {a=2, b = 42}\n"
                                   "        b = {}\n");
}

IB_TEST(test_as_table_like)
{
    auto doc = given("\n"
                     "        a = {a=2,  c = 3, b = 42}\n"
                     "        x = {}\n"
                     "        [[bin]]\n"
                     "        [b]\n"
                     "        x = \"y\"\n"
                     "        [empty]");
    const auto edit = [](Table& root)
    {
        const auto a = root["a"].as_table_like();
        ib::assert_eq(a.is_some(), true);
        ib::assert_eq(a->iter().count(), 3U);
        ib::assert_eq(a->len(), 3U);
        ib::assert_eq(a->get("a")->as_integer(), Option<i64>{2});

        const auto b = root["b"].as_table_like();
        ib::assert_eq(b.is_some(), true);
        ib::assert_eq(b->iter().count(), 1U);
        ib::assert_eq(b->len(), 1U);
        ib::assert_eq(b->get("x")->as_str(), Option<Str>{"y"});

        ib::assert_eq(root["x"].as_table_like()->iter().count(), 0U);
        ib::assert_eq(root["empty"].as_table_like()->is_empty(), true);
        ib::assert_eq(root["bin"].as_table_like().is_none(), true);
    };
    edit(*doc);
}

IB_TEST(test_inline_table_append)
{
    auto a = InlineTable{};
    a.insert("a", 1);
    a.insert("b", 2);
    a.insert("c", 3);

    auto b = Vec<Tuple<Key, Value>>{};
    b.push(Tuple<Key, Value>{Key::from_str("c").unwrap(), Value{4}});
    b.push(Tuple<Key, Value>{Key::from_str("d").unwrap(), Value{5}});
    b.push(Tuple<Key, Value>{Key::from_str("e").unwrap(), Value{6}});

    a.extend(b);
    ib::assert_eq(a.len(), 5U);
    ib::assert_eq(a["c"].as_integer(), Option<i64>{4});
    ib::assert_eq(a.contains_key("e"), true);
    ib::assert_eq(b.len(), 3U);
}

IB_TEST(test_insert_dotted_into_std_table)
{
    auto doc = given("");
    const auto edit = [](Table& root)
    {
        root["nixpkgs"] = table();

        root["nixpkgs"]["src"] = table();
        root["nixpkgs"]["src"].as_table_like_mut()->set_dotted(true);
        root["nixpkgs"]["src"]["git"] = value("https://github.com/nixos/nixpkgs");
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "[nixpkgs]\n"
                                   "src.git = \"https://github.com/nixos/nixpkgs\"\n");
}

IB_TEST(test_insert_dotted_into_implicit_table)
{
    auto doc = given("");
    const auto edit = [](Table& root)
    {
        root["nixpkgs"] = table();

        root["nixpkgs"]["src"]["git"] = value("https://github.com/nixos/nixpkgs");
        root["nixpkgs"]["src"].as_table_like_mut()->set_dotted(true);
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "[nixpkgs]\n"
                                   "src.git = \"https://github.com/nixos/nixpkgs\"\n");
}

IB_TEST(sorting_with_references)
{
    const char* const values[] = {"foo", "qux", "bar"};
    auto x = Array::from_iter(values);
    x.sort_by([](const Value& lhs, const Value& rhs) -> i32 { return lhs.as_str()->cmp(*rhs.as_str()); });
    ib::assert_eq(string::format("{}", x), "[\"bar\", \"foo\", \"qux\"]");
}

IB_TEST(table_str_key_whitespace)
{
    auto document = DocumentMut::from_str("bookmark = 1010").unwrap();
    document->insert("bookmark", array());

    auto bookmark_table = Table{};
    bookmark_table["name"] = value("test.swf");
    document["bookmark"].as_array_of_tables_mut()->push(mem::move(bookmark_table));

    ib::assert_eq(document.to_string(), "[[bookmark]]\n"
                                        "name = \"test.swf\"\n");
}

IB_TEST(table_key_decor_whitespace)
{
    auto document = DocumentMut::from_str("bookmark = 1010").unwrap();
    const auto key = Key::parse("  bookmark   ").unwrap().remove(0);
    document->insert_formatted(key, array());

    auto bookmark_table = Table{};
    bookmark_table["name"] = value("test.swf");
    document[key.get()].as_array_of_tables_mut()->push(mem::move(bookmark_table));

    ib::assert_eq(document.to_string(), "[[  bookmark   ]]\n"
                                        "name = \"test.swf\"\n");
}

IB_TEST(table_into_inline)
{
    auto doc = DocumentMut::from_str("\n"
                                     "[table]\n"
                                     "string = \"value\"\n"
                                     "array = [1, 2, 3]\n"
                                     "inline = { \"1\" = 1, \"2\" = 2 }\n"
                                     "\n"
                                     "[table.child]\n"
                                     "other = \"world\"\n")
                   .unwrap();
    doc["table"].make_value();
    // `table=` because only the value is formatted again, not the key
    ib::assert_eq(doc.to_string(), "table= { string = \"value\", array = [1, 2, 3], inline = { \"1\" = 1, \"2\" = 2 }, "
                                   "child = { other = \"world\" } }\n");
}

IB_TEST(inline_table_to_table)
{
    auto doc = DocumentMut::from_str("table = { string = \"value\", array = [1, 2, 3], inline = { \"1\" = 1, \"2\" = 2 "
                                     "}, child = { other = \"world\" } }\n")
                   .unwrap();
    auto t = doc->remove("table").unwrap();
    doc->insert("table", mem::move(*t.as_inline_table_mut()).into_table());
    ib::assert_eq(doc.to_string(), "[table]\n"
                                   "string = \"value\"\n"
                                   "array = [1, 2, 3]\n"
                                   "inline = { \"1\" = 1, \"2\" = 2 }\n"
                                   "child = { other = \"world\" }\n");
}

IB_TEST(array_of_tables_to_array)
{
    auto doc = DocumentMut::from_str("\n"
                                     "[[table]]\n"
                                     "string = \"value\"\n"
                                     "array = [1, 2, 3]\n"
                                     "inline = { \"1\" = 1, \"2\" = 2 }\n"
                                     "\n"
                                     "[table.child]\n"
                                     "other = \"world\"\n"
                                     "\n"
                                     "[[table]]\n"
                                     "string = \"value\"\n"
                                     "array = [1, 2, 3]\n"
                                     "inline = { \"1\" = 1, \"2\" = 2 }\n"
                                     "\n"
                                     "[table.child]\n"
                                     "other = \"world\"\n")
                   .unwrap();
    doc["table"].make_value();
    // `table=` because only the value is formatted again, not the key
    ib::assert_eq(doc.to_string(), "table= [{ string = \"value\", array = [1, 2, 3], inline = { \"1\" = 1, \"2\" = 2 "
                                   "}, child = { other = \"world\" } }, { string = \"value\", array = [1, 2, 3], "
                                   "inline = { \"1\" = 1, \"2\" = 2 }, child = { other = \"world\" } }]\n");
}

IB_TEST(test_key_from_str)
{
    const auto test_key = [](Str s, Str expected) { ib::assert_eq(Key::from_str(s).unwrap().get(), expected); };
    test_key("a", "a");
    test_key("'hello key'", "hello key");
    test_key("\"Jos\\u00E9\\U000A0000\\n\\t\\r\\f\\b\\\"\"", "Jos\303\251\362\240\200\200\n\t\r\f\b\"");
    test_key("\"\"", "");
    test_key("\"'hello key'bla\"", "'hello key'bla");
    test_key("'C:\\Users\\appveyor\\AppData\\Local\\Temp\\1\\cargo-edit-test.YizxPxxElXn9'",
        "C:\\Users\\appveyor\\AppData\\Local\\Temp\\1\\cargo-edit-test.YizxPxxElXn9");
}

IB_TEST(despan_keys)
{
    auto doc = DocumentMut::from_str("aaaaaa = 1").unwrap();
    const auto key = Key::from_str("bbb").unwrap();
    doc->insert_formatted(key, Item{Value{Formatted<i64>{2}}});
    ib::assert_eq(doc.to_string(), "aaaaaa = 1\nbbb = 2\n");
}

IB_TEST(key_repr_roundtrip)
{
    static constexpr RoundTrip CASES[] = {
        {"\"\"", "\"\""},
        {"\"a\"", "\"a\""},
        {"\"tab \\t tab\"", "\"tab \\t tab\""},
        {"\"lf \\n lf\"", "\"lf \\n lf\""},
        {"\"crlf \\r\\n crlf\"", "\"crlf \\r\\n crlf\""},
        {"\"bell \\b bell\"", "\"bell \\b bell\""},
        {"\"feed \\f feed\"", "\"feed \\f feed\""},
        {"\"backslash \\\\ backslash\"", "\"backslash \\\\ backslash\""},
        {"\"squote ' squote\"", "\"squote ' squote\""},
        {"\"triple squote ''' triple squote\"", "\"triple squote ''' triple squote\""},
        {"\"end squote '\"", "\"end squote '\""},
        {"\"quote \\\" quote\"", "\"quote \\\" quote\""},
        {"\"triple quote \\\"\\\"\\\" triple quote\"", "\"triple quote \\\"\\\"\\\" triple quote\""},
        {"\"end quote \\\"\"", "\"end quote \\\"\""},
        {"\"quoted \\\"content\\\" quoted\"", "\"quoted \\\"content\\\" quoted\""},
        {"\"squoted 'content' squoted\"", "\"squoted 'content' squoted\""},
        {"\"mixed quoted \\\"start\\\" 'end'' mixed quote\"", "\"mixed quoted \\\"start\\\" 'end'' mixed quote\""},
    };
    for (const auto& c : CASES)
    {
        const auto actual = string::format("{}", Key::from_str(c.input).unwrap());
        ib::assert_eq(actual, c.expected);
        ib::assert_eq(Key::from_str(actual.as_str()).is_ok(), true);
    }
}

IB_TEST(key_value_roundtrip)
{
    static constexpr RoundTrip CASES[] = {
        {"\"\"", "\"\""},
        {"\"a\"", "a"},
        {"\"tab \\t tab\"", "\"tab \\t tab\""},
        {"\"lf \\n lf\"", "\"lf \\n lf\""},
        {"\"crlf \\r\\n crlf\"", "\"crlf \\r\\n crlf\""},
        {"\"bell \\b bell\"", "\"bell \\b bell\""},
        {"\"feed \\f feed\"", "\"feed \\f feed\""},
        {"\"backslash \\\\ backslash\"", "'backslash \\ backslash'"},
        {"\"squote ' squote\"", "\"squote ' squote\""},
        {"\"triple squote ''' triple squote\"", "\"triple squote ''' triple squote\""},
        {"\"end squote '\"", "\"end squote '\""},
        {"\"quote \\\" quote\"", "'quote \" quote'"},
        {"\"triple quote \\\"\\\"\\\" triple quote\"", "'triple quote \"\"\" triple quote'"},
        {"\"end quote \\\"\"", "'end quote \"'"},
        {"\"quoted \\\"content\\\" quoted\"", "'quoted \"content\" quoted'"},
        {"\"squoted 'content' squoted\"", "\"squoted 'content' squoted\""},
        {"\"mixed quoted \\\"start\\\" 'end'' mixed quote\"", "\"mixed quoted \\\"start\\\" 'end'' mixed quote\""},
    };
    for (const auto& c : CASES)
    {
        // without the way it was written
        const auto key = Key{Key::from_str(c.input).unwrap().get()};
        const auto actual = string::format("{}", key);
        ib::assert_eq(actual, c.expected);
        ib::assert_eq(Key::from_str(actual.as_str()).unwrap().get(), key.get());
    }
}

IB_TEST(table_under_inline)
{
    auto doc = DocumentMut{};
    doc["tool"]["typst-test"] = table();
    doc["tool"]["typst-test"]["tests"] = value("tests");
    ib::assert_eq(doc.to_string(), "tool = { typst-test.tests = \"tests\" }\n");
}

IB_TEST(array_of_tables_insert_at_beginning)
{
    auto doc = given("[[fruit]]\n"
                     "name = \"apple\"\n"
                     "\n"
                     "[[fruit]]\n"
                     "name = \"banana\"\n");
    const auto edit = [](Table& root)
    {
        auto& fruit = *root["fruit"].as_array_of_tables_mut();
        auto new_table = Table{};
        new_table.insert("name", value("cherry"));
        fruit.insert(0, mem::move(new_table));
        // the one that was the first has no blank line in front of it
        fruit.get_mut(1)->decor_mut().set_prefix("\n");
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "[[fruit]]\n"
                                   "name = \"cherry\"\n"
                                   "\n"
                                   "[[fruit]]\n"
                                   "name = \"apple\"\n"
                                   "\n"
                                   "[[fruit]]\n"
                                   "name = \"banana\"\n");
}

IB_TEST(array_of_tables_insert_in_middle)
{
    auto doc = given("[[fruit]]\n"
                     "name = \"apple\"\n"
                     "\n"
                     "[[fruit]]\n"
                     "name = \"banana\"\n");
    const auto edit = [](Table& root)
    {
        auto new_table = Table{};
        new_table.insert("name", value("cherry"));
        new_table.decor_mut().set_prefix("\n");
        root["fruit"].as_array_of_tables_mut()->insert(1, mem::move(new_table));
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "[[fruit]]\n"
                                   "name = \"apple\"\n"
                                   "\n"
                                   "[[fruit]]\n"
                                   "name = \"cherry\"\n"
                                   "\n"
                                   "[[fruit]]\n"
                                   "name = \"banana\"\n");
}

IB_TEST(array_of_tables_insert_at_end)
{
    auto doc = given("[[fruit]]\n"
                     "name = \"apple\"\n"
                     "\n"
                     "[[fruit]]\n"
                     "name = \"banana\"\n");
    const auto edit = [](Table& root)
    {
        auto new_table = Table{};
        new_table.insert("name", value("cherry"));
        new_table.decor_mut().set_prefix("\n");
        root["fruit"].as_array_of_tables_mut()->insert(2, mem::move(new_table));
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "[[fruit]]\n"
                                   "name = \"apple\"\n"
                                   "\n"
                                   "[[fruit]]\n"
                                   "name = \"banana\"\n"
                                   "\n"
                                   "[[fruit]]\n"
                                   "name = \"cherry\"\n");
}

IB_TEST(inline_table_to_table_with_comment)
{
    auto doc = given("\n"
                     "# hello i'm a comment\n"
                     "foo = { bar = 1 }\n");
    const auto edit = [](Table& root)
    {
        auto new_foo = Table{};
        new_foo.insert("bar", 1);
        new_foo.insert("baz", 2);
        root["foo"] = Item{mem::move(new_foo)};
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "# hello i'm a comment\n"
                                   "[foo]\n"
                                   "bar = 1\n"
                                   "baz = 2\n");
}

IB_TEST(inline_table_to_array_of_tables_with_comment)
{
    auto doc = given("\n"
                     "# hello i'm a comment\n"
                     "foo = [{ bar = 1 }]\n");
    const auto edit = [](Table& root)
    {
        auto new_foo_entry = Table{};
        new_foo_entry.insert("bar", 1);
        new_foo_entry.insert("baz", 2);
        auto arr = ArrayOfTables{};
        arr.push(mem::move(new_foo_entry));
        root["foo"] = Item{mem::move(arr)};
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "\n"
                                   "# hello i'm a comment\n"
                                   "[[foo]]\n"
                                   "bar = 1\n"
                                   "baz = 2\n");
}

IB_TEST(array_of_tables_replace)
{
    auto doc = given("[[fruit]]\n"
                     "name = \"apple\"\n"
                     "\n"
                     "# tropical\n"
                     "[[fruit]]\n"
                     "name = \"banana\"\n");
    const auto edit = [](Table& root)
    {
        auto new_table = Table{};
        new_table.insert("name", value("cherry"));
        const auto old = root["fruit"].as_array_of_tables_mut()->replace(1, mem::move(new_table));
        ib::assert_eq(old["name"].as_str(), Option<Str>{"banana"});
    };
    edit(*doc);
    ib::assert_eq(doc.to_string(), "[[fruit]]\n"
                                   "name = \"apple\"\n"
                                   "\n"
                                   "[[fruit]]\n"
                                   "name = \"cherry\"\n");
}

}  // namespace ib::toml_edit::test
