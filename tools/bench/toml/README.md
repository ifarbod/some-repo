# The TOML comparison

One small program per library does the same operations on the same files:

| Program | Library |
| --- | --- |
| `ib` | `ibx`: `toml` and `toml_edit` |
| `rust` | the crates `toml` and `toml_edit`, at the versions of the pin in [`docs/TOML.md`](../../../docs/TOML.md) |
| `toml11` | toml11 4.4.0 |
| `tomlplusplus` | toml++ 3.4.0 |

This is a development tool. It uses the C++ standard library, Python and Cargo,
it is not part of the xmake build, and nothing of it is linked into `ibx`.

```shell
xmake f -c -m release --lto=n && xmake build ibx
python tools/bench/toml/build.py --ibx build/windows/x64/release
python tools/bench/toml/compare.py
```

`build.py` fetches the C++ libraries at their pinned commits, or takes a
checkout with `--toml11` and `--tomlplusplus`, which has to be at that commit.
Everything goes to `build/toml-compare`. On Windows it uses clang with the
runtime library as a DLL, like xmake.

`compare.py` runs one program at a time, and the libraries take turns. A run
finds how many iterations take 10 ms, measures 11 such batches, and gives the
median. The table has the median of the runs, and half of their spread.

The same programs are what [`tools/toml/diff`](../../toml/diff/README.md)
compares the results of.
