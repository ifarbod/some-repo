# Test data

Copied without changes, see [`docs/THIRD_PARTY.md`](../../../docs/THIRD_PARTY.md):

- `snapshots`: the expected output of the tests of `toml_parser`, from toml-rs
- `toml-test`: the documents of the [toml-test](https://github.com/toml-lang/toml-test) conformance suite, from the
  crate `toml-test-data`

The versions are in [`docs/TOML.md`](../../../docs/TOML.md). The tests do not read these files, they are compiled into
the test program. After a change, run

```shell
python tools/toml/embed.py
```
