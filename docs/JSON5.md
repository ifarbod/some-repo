# JSON5

`ib::json5` in `src/ibx/json5/` reads and writes [JSON5](https://spec.json5.org).
It is a port of the crate [json5](https://github.com/callum-oakley/json5-rs),
version 1.3.9, commit `7622a2bc3ccaf930f2b7281276000bdec1eec5b2`, and does what
the crate does: which documents are valid, the values, the text that is
written, and the errors. Where it differs is in [`JSON5_PARITY.md`](JSON5_PARITY.md).

## Reading and writing

```cpp
#include "json5.hpp"

struct Server
{
    String host{};
    Option<i64> port{};

public:
    void serialize(auto& ser) const
    {
        auto obj = ser.serialize_obj();
        obj.serialize_entry("host", host);
        obj.serialize_entry("port", port);
    }

    template <typename D>
    static auto deserialize(D& des) -> D::template Result<Server>
    {
        auto res = Server{};
        _TRY(serde::deserialize_struct(
            des, serde::StructInfo{"Server"}, serde::field("host", res.host), serde::field("port", res.port)));
        return res;
    }
};

auto server = json5::from_str<Server>("{ host: 'localhost', /* the default */ port: 0x50, }");
auto text = json5::to_string(*server.as_ok());
```

The types are the ones of `ib::serde`, whose protocol is in
[`TOML.md`](TOML.md#serde-protocol). There is no type for a JSON5 value:
`serde::Content` holds any of them, with the keys in their order.

| Function | |
| --- | --- |
| `from_str<T>(Str)` | reads a `T` |
| `to_string(val)`, `to_string_with(val, Options)` | the text |
| `to_writer(w, val)`, `to_writer_with(w, val, Options)` | writes to anything with `write_str` |

[`examples/json5`](../examples/json5/json5.cpp) is a program with all of it.

## How values are written

| Value | JSON5 |
| --- | --- |
| `f32`, `f64` | the shortest text that is read as the same float, never with an exponent. `Infinity`, `-Infinity`, `NaN` |
| integers | up to 128 bits, as far as the compiler has them |
| `char32_t`, `String`, `Str` | a string |
| bytes (`serialize_bytes`) | a string of hexadecimal digits |
| `None`, `Unit` | `null` |
| a variant of an enum | the name if it has no value, an object with the name as its key otherwise |
| the keys of maps | without quotes if they are identifiers. Numbers, `bool`, `char32_t` and unit are strings |

A key that is an array or an object is an error.

## Options

The default is the style of the crate. `Options` changes it:

| Field | Default | |
| --- | --- | --- |
| `indent` | `2` | spaces for each level. With `0` everything is on one line, without any space |
| `trailing_commas` | `true` | a comma after the last element |
| `key_style` | `Auto` | `Auto`: quotes only where they are needed. `AlwaysQuote` |
| `quote_style` | `Auto` | `Auto`: `'` for a string that has a `"` but no `'`, `"` for the others. `AlwaysDouble`, `AlwaysSingle` |

`Options::json()` is for JSON parsers: no comma at the end, and double quotes
around strings and all keys. `Infinity` and `NaN` have no JSON, they are
written as in JSON5, and so are control characters, that JSON wants to be
escaped.

## Errors

An `Error` has a `code()`, or a message if it is about the type that is read,
like `invalid type: string "a", expected i32`. `position()` has the line and the
column, which count from 0 and in Unicode scalar values. The text of the error
counts from 1: `expected comma at line 3 column 11`. An input that ends too
early has no position, unless it ends in an array or an object: then it is the
start of that.

## Nesting

There is no limit for the depth, as in the crate. What is nested too deeply for
the stack ends the program, so do not read documents of strangers on a small
stack. The depth that fits into 1 MB, reading and writing, with clang at `-O3`:

| | `ib` | Rust |
| --- | --- | --- |
| arrays in any value | 1766 | 1571 |
| objects in any value | 1785 | 1668 |
| a struct with an `Option<Box<Self>>` | 799 | 2156 |
| a struct with a `Vec<Self>` | 731 | 1259 |

A value that is skipped, like a field that the struct does not have, takes no
stack.

## Tools

| Tool | What it does |
| --- | --- |
| `tools/json5/embed.py` | writes the documents in `testdata` into a C++ source; `--check` only compares |
| `tools/json5/unicode.py` | writes `unicode.cpp` from the tables of the crate |
| [`tools/json5/diff`](../tools/json5/diff/README.md) | compares with the crate |
| `tools/fuzz/json5/fuzz.py` | builds and runs the fuzz targets, with clang |
| [`tools/bench/json5`](../tools/bench/json5/README.md) | compares the speed, the results are in [`BENCHMARKING.md`](BENCHMARKING.md#json5) |
