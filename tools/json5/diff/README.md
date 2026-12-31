# The differential test

`diff.py` gives the same documents to `ib::json5` and to the Rust crate `json5`
1.3.9, and compares what they do. The documents are the ones of json5-tests, the
strings in the ported tests, documents for the types of the drivers, random
values, and mutations of all of them.

```shell
xmake f -c -m release --lto=n && xmake build ibx
python tools/bench/json5/build.py --ibx build/windows/x64/release
python tools/json5/diff/diff.py --mutations 40000 --seed 1
```

Everything has to be equal, a difference makes the exit code 1:

- each document read as any value, skipped, and read as about 45 types: the value
  exactly, what `to_string` makes of it, or the text of the error
- the text of 600000 floats, as `f64` and as `f32`
- for each of the 1112064 scalar values: whether it is whitespace, a line break or
  a part of an identifier, how it is escaped in a string and in an error

`--write` stores what the crate does with the documents of json5-tests in
`src/ibx/json5/external/upstream_test.cpp`. `ibx-test` checks against that, so
neither a test nor CI needs Rust.
