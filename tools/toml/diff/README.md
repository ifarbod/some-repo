# The differential test

`diff.py` gives the same documents to `ibx`, to the Rust crates `toml` and
`toml_edit`, to toml11 and to toml++, and compares what they do. The documents
are the ones of toml-test, and mutations of them.

```shell
python tools/bench/toml/build.py --ibx build/windows/x64/release
python tools/toml/diff/diff.py --mutations 20000 --seed 1
```

With the Rust crates everything has to be equal: whether a document is valid,
the text of the error, the values, `to_string`, `to_string_pretty`, and what
`toml_edit` prints. A difference makes the exit code 1.

With the C++ libraries, the values and whether a document is valid are compared.
Differences are printed but are not a failure: toml11 lets control characters
in comments pass, for example, and toml++ 3.4.0 does not know TOML 1.1.

`--write` stores what Rust's `toml` does with the documents of toml-test in
`src/ibx/toml/external/upstream_test.cpp`. `ibx-test` checks against that, so
neither a test nor CI needs the other libraries.
