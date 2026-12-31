# Repository guide

`ib` is a zero-STL, Rust-inspired foundational library for modern C++. `ibx` holds the extensions to it.

## Layout

| Path | What it has |
| --- | --- |
| `src/ib/` | The library `ib`: `core`, `alloc`, `collections`, `serde`, `io`, `sync`, ... |
| `src/ibx/` | The library `ibx`: the TOML crates, see [`docs/TOML.md`](docs/TOML.md), and JSON5, see [`docs/JSON5.md`](docs/JSON5.md) |
| `examples/` | Small programs that use the public headers: `xmake build -g examples` |
| `tools/` | Generators, comparisons with upstream, fuzz targets and benchmark drivers |
| `bench/` | Benchmark baselines |
| `docs/` | Documentation, and where ported code came from: [`docs/THIRD_PARTY.md`](docs/THIRD_PARTY.md) |

`src/` and `src/ibx/` are include directories: `"ib/core.hpp"`, `"toml.hpp"`, `"toml/de.hpp"`,
`"json5.hpp"`.

## Rules

- No C++ standard headers, no `std::`, no exceptions, no RTTI. Use `ib` and `ibx` only.
- Tests are in `<name>_test.cpp` next to the code, in its namespace, with `IB_TEST` and `ib::assert_eq`.
- Every file has an SPDX header. Ported files keep the license of their upstream.
- Every supported compiler builds without warnings; do not suppress new ones project-wide.
- CI checks the format of every `.hpp` and `.cpp` with clang-format 23.

## Build and test

```shell
xmake f -c -p windows -a x64 -m debug
xmake
./build/windows/x64/debug/ib-test
./build/windows/x64/debug/ibx-test
```

Also keep `--toolchain=clang` and `--ibx_toml_preserve_order=y` green. [`TOOLING.md`](TOOLING.md) has the
analyzers and sanitizers.
