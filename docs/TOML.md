# TOML

`src/ibx/` holds a TOML 1.1.0 stack that follows the crates of
[toml-rs](https://github.com/toml-rs/toml). Every crate is a directory and a
namespace: `src/ibx/toml_writer/` is `ib::toml_writer`.

What is ported so far, and where it differs from upstream, is in
[`TOML_PARITY.md`](TOML_PARITY.md).

## Upstream versions

The pin is the tag `v0.25.22`, commit `4e78d0dd506df435fd16f08224f5d4d746c79b25`.
It is the release in which all crates have these versions:

| Crate | Version |
| --- | --- |
| `toml` | 1.2.3+spec-1.1.0 |
| `toml_edit` | 0.25.22+spec-1.1.0 |
| `toml_parser` | 1.1.7+spec-1.1.0 |
| `toml_writer` | 1.2.0+spec-1.1.0 |
| `toml_datetime` | 1.1.3+spec-1.1.0 |
| `serde_spanned` | 1.1.3 |
| `serde_toml` | 0.0.1 |

The compliance corpus is the crate `toml-test-data` 2.14.1, the version in
upstream's `Cargo.lock` at the pin.

Test cases also come from two C++ libraries, and
[`tools/bench/toml`](../tools/bench/toml/README.md) compares with them:

| Library | Tag | Commit |
| --- | --- | --- |
| [toml11](https://github.com/ToruNiina/toml11) | `v4.4.0` | `be08ba2be2a964edcdb3d3e3ea8d100abc26f286` |
| [toml++](https://github.com/marzer/tomlplusplus) | `v3.4.0` | `30172438cee64926dc41fdd9c11fb3ba5b2ba9de` |

## Building

```shell
xmake f -c -p windows -a x64 -m debug
xmake
./build/windows/x64/debug/ibx-test
xmake build ibx-bench
```

| Upstream feature | `ibx` |
| --- | --- |
| `parse`, `display`, `serde` | always there |
| `preserve_order` | `xmake f --ibx_toml_preserve_order=y`, off by default |
| `unbounded` | a setting at run time: `ParseOptions::recursion_limit` |
| `debug` | wrap the receiver and the sink in `DebugEventReceiver` and `DebugErrorSink` |

## Tools

| Tool | What it does |
| --- | --- |
| `tools/toml/embed.py` | writes the documents in `testdata` into C++ sources; `--check` only compares |
| `tools/toml/diff` | compares with the Rust crates, toml11 and toml++ |
| `tools/fuzz/toml/fuzz.py` | builds and runs the fuzz targets, with clang |
| `tools/bench/toml` | the comparison of the speed, see [`BENCHMARKING.md`](BENCHMARKING.md) |

## Foundations in `ib`

- `ib::flt` parses floats with correct rounding, and formats them as the
  shortest text that parses back to the same value. `Str::parse` uses it. The
  default float format of `fmt` is still a fixed precision.
- `collections::IndexMap` iterates in insertion order.
- `collections::BTreeMap` iterates in the order of the keys. It is not a B-tree
  but a sorted vector of sorted blocks, with the same observable behavior.

## Serde protocol

A type is serializable if it has a member `serialize(S& ser)`, and
deserializable if it has a static member
`deserialize(D& des) -> D::Result<T>`. A format may offer more than the
primitives, and a type asks for it with a `requires` expression:

| Hook | Used by | Without it |
| --- | --- | --- |
| `ser.serialize_datetime(const Datetime&)` | `Datetime`, `Date`, `Time` | a string |
| `des.deserialize_datetime()` | `Datetime`, `Date`, `Time` | parsed from a string |
| `des.deserialize_spanned<T>()` | `Spanned<T>` | does not compile |
| `D::custom_error(Str)` | types that reject a value | does not compile |

A struct reads its fields with `serde::deserialize_struct`:

```cpp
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
        auto fields = serde::deserialize_struct(
            des, serde::StructInfo{"Server"}, serde::field("host", res.host), serde::field("port", res.port));
        _TRY(fields);
        return res;
    }
};

auto server = toml::from_str<Server>("host = \"localhost\"");
```
