# Examples

Small programs that use only the public headers of `ib` and `ibx`. Each one
prints what it does, checks its results, and exits with an error if one is
wrong.

| Target | Source | What it shows |
| --- | --- | --- |
| `example-json5` | [`json5/json5.cpp`](json5/json5.cpp) | a struct from JSON5 and back, every option of the style, errors and their positions |
| `example-tuple` | [`tuple/tuple.cpp`](tuple/tuple.cpp) | `get`, structured bindings, `apply`, `tie`, `tuple_cat`, `make_from_tuple`, comparing, hashing, references, elements that can only be moved, serde |
| `example-array` | [`array/array.cpp`](array/array.cpp) | indexing, slices, `from_fn`, `map`, `zip`, splitting, chunks, changing in place, comparing, hashing, serde |

They are not a part of the usual build:

```shell
xmake f -c -p windows -a x64 -m debug
xmake build -g examples
xmake run -g examples
```

`xmake build example-json5` and `xmake run example-json5` are for one of them.
