# The JSON5 comparison

Two programs do the same operations on the same files:

| Program | Library |
| --- | --- |
| `ib` | `ib::json5` |
| `rust` | the crate `json5` at the pin in [`docs/JSON5.md`](../../../docs/JSON5.md), and `serde_json` for the documents that are JSON |

This is a development tool. It uses the C++ standard library, Python and Cargo,
it is not part of the xmake build, and nothing of it is linked into `ibx`.

```shell
xmake f -c -m release --lto=n && xmake build ibx
python tools/bench/json5/build.py --ibx build/windows/x64/release
python tools/bench/json5/compare.py
```

Everything goes to `build/json5-compare`. `compare.py` runs one program at a time,
and the libraries take turns. A run finds how many iterations take 10 ms, measures
11 such batches, and gives the median. The table has the median of the runs, and
half of their spread.

The same programs are what [`tools/json5/diff`](../../json5/diff/README.md)
compares the results of. `ib nested KIND DEPTH` and `rust nested KIND DEPTH` read
and write a value that is nested that deeply, `KIND` is `seq`, `map`, `tree` or
`items`: they crash if the stack is too small.
