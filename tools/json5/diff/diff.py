# SPDX-FileCopyrightText: 2026 iFarbod
#
# SPDX-License-Identifier: LicenseRef-Proprietary
"""Compares `ib::json5` with Rust's `json5`, see README.md.

usage: python tools/json5/diff/diff.py [--mutations 40000] [--floats 200000] [--seed 1] [--show 5] [--write]

--write stores what the Rust crate does with the documents of json5-tests in src/ibx/json5/external/upstream_test.cpp
"""

import argparse
import collections
import concurrent.futures
import json
import os
import random
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
DRIVERS = ROOT / "build" / "json5-compare"
TESTDATA = ROOT / "src/ibx/json5/testdata"
TESTS = TESTDATA / "json5-tests"

# at least one document for each type of the drivers, and the numbers at the limits of the types
SEEDS = r"""
null
true
[1, -2, 0x10, +3,]
[.5, 5., 1e3, -Infinity, NaN]
[null, true, false]
[5, 'text']
['Z', { Y: 1 }, { X: [1, 2] }, { W: { a: 1, b: 2 } }, { Z: null }]
[[1, 'a'], [{}, []]]
{ X: [1, 2,], }
{ W: { b: 0, 'a': 1, c: [] } }
{ name: 'n', count: -5, ratio: 0.1, items: [1, [2], { k: 'v' }, "x\u0041"], shape: { X: [1, 2] }, 'a tag': 'é' }
{ name: "it's", count: 0x7f, items: [], shape: 'Z', /* extra */ $other: { a: [1, { b: null }] } }
{ a: 255, b: [true, 1.5] }
{ a: 1, a: 2 }
{ a: 1, b: [true, 1], c: 0 }
{ a: 1, b: 2, 'c d': "3", \u0065f: '\x41\'"' }
{ a: 1, b: -2, '\n': 3 }
{ true: 1, false: { x: 1 } }
{ '1': 1, "-1": 2, '0x10': 3, '127': 4 }
{ '1.5': 1, 'NaN': 2, Infinity: 3, '-.5e-3': 4 }
{ null: 1 }
{ Z: 1, 'Z': 2 }
{ W: 1 }
{ '00ff': 1, abcd: 2 }
'4a534f4e35'
'a'
'好'
"tab\tand \"quotes\" 'both' \
next \u2028 \uD83D\uDE00"
/* a */ // b
{ /* c */ }
123
-129
256
2147483648
-2147483649
4294967296
9223372036854775808
-9223372036854775809
18446744073709551616
170141183460469231731687303715884105728
-170141183460469231731687303715884105729
340282366920938463463374607431768211456
-0x80000000000000000000000000000000
0xffffffffffffffffffffffffffffffff
0x20000000000001000000000000001
16777217
9007199254740993
3.4028235677973366e38
1.7976931348623159e308
4.9e-324
123456789012345678901234567890e-10
""".strip().split("\n")
SEEDS = [doc.replace("\x00", "\n") for doc in "\n".join(SEEDS).replace("\\\n", "\\\x00").split("\n")]

TOKENS = ["{", "}", "[", "]", ":", ",", '"', "'", "/", "//", "/*", "*/", "\\", "\\\n", "\\\r\n", "\\u", "\\u00e9", "\\uD83D",
          "\\uDE00", "\\x4", "\\x41", "\\0", "\\01", "\\u{41}", "\n", "\r", "\r\n", "\u2028", "\u2029", "\u00a0", "\ufeff",
          "\u3000", "\u0085", "\t", "\v", " ", "null", "n", "true", "false", "NaN", "Infinity", "-Infinity", "+", "-", ".", "0",
          "00", "0x", "0xF", "1e5", "e", "E+", ".5", "5.", "-0", "9223372036854775808", "18446744073709551615", "$", "_", "a",
          "ab", "é", "你", "\u0301", "\u200d", "\u203f", "😀", "𝒳", "'a'", "'Z'", "{ Y: 1 }", "a: 1,", "[1]", "\x00", "\x7f"]


def mutate(rng: random.Random, doc: str, other: str) -> str:
    for _ in range(rng.randint(1, 3)):
        at = rng.randint(0, len(doc))
        kind = rng.randrange(7)
        if kind == 0:
            doc = doc[:at]
        elif kind == 1:
            doc = doc[:at] + doc[at + rng.randrange(6) :]
        elif kind == 2:
            start = rng.randint(0, len(other))
            doc = doc[:at] + other[start : start + rng.randrange(12)] + doc[at:]
        elif kind == 3:
            open_, close = rng.choice(["[]", "{}", ("{ a: ", "}"), ("[", ",]"), ("[1, ", "]")])
            doc = open_ + doc + close
        else:
            doc = doc[:at] + rng.choice(TOKENS) + doc[at + rng.randrange(2) :]
    return doc


def generate(rng: random.Random, depth: int = 0) -> str:
    """A value that is valid most of the time."""
    space = rng.choice(["", "", " ", "\n", "/* c */", "// c\n", "\u00a0"])
    kind = rng.randrange(9 if depth < 4 else 6)
    if kind == 0:
        return space + rng.choice(["null", "true", "false", "NaN", "-NaN", "Infinity", "-Infinity", "-0", "+0"])
    if kind == 1:
        digits = "".join(rng.choice("0123456789") for _ in range(rng.choice([1, 3, 10, 19, 20, 38, 40])))
        return space + rng.choice(["", "-", "+"]) + (digits.lstrip("0") or "0")
    if kind == 2:
        return space + rng.choice(["", "-", "+"]) + "0x" + "".join(rng.choice("0123456789abcdefABCDEF") for _ in range(rng.choice([1, 8, 16, 17, 32])))
    if kind == 3:
        return space + repr(rng.choice([rng.uniform(-10, 10), rng.uniform(-1, 1) * 10.0 ** rng.randint(-320, 308)]))
    if kind in (4, 5):
        quote = rng.choice("'\"")
        parts = ["a", "bc", "4f", " ", "é", "好", "\\n", "\\u4f60", "\\\n", "\\'", '\\"', "\\\\", "\t", "\u2028", "\\uD83D\\uDE00", "\\x41"]
        return space + quote + "".join(rng.choice(parts) for _ in range(rng.randrange(5))) + quote
    comma = rng.choice(["", ","])
    if kind == 6:
        items = [generate(rng, depth + 1) for _ in range(rng.randrange(4))]
        return space + "[" + ",".join(items) + (comma if items else "") + space + "]"
    keys = ["a", "b", "name", "count", "items", "shape", "'a tag'", "true", "null", "'1'", "'-5'", "$", "\\u0061b", "é", "Z", "W", "'00'"]
    entries = [f"{space}{rng.choice(keys)}{space}:{generate(rng, depth + 1)}" for _ in range(rng.randrange(4))]
    return space + "{" + ",".join(entries) + (comma if entries else "") + space + "}"


def driver(name: str, *args: str) -> str:
    exe = DRIVERS / (name + (".exe" if os.name == "nt" else ""))
    res = subprocess.run([str(exe), *args], capture_output=True, check=False, timeout=120)
    if res.returncode:
        sys.exit(f"{name} {' '.join(args)} failed with {res.returncode}: {res.stderr[-2000:].decode(errors='replace')}")
    # the C++ runtime may write \r\n, a line break in a text is always escaped
    return res.stdout.decode("utf-8", "replace").replace("\r\n", "\n")


def compare_documents(name: str, docs: list[bytes], part: int) -> list[dict]:
    pack = DRIVERS / f"diff-{name}-{part}.pack"
    pack.write_bytes(b"".join(struct.pack("<I", len(d)) + d for d in docs))
    lines = driver(name, "diff", str(pack)).split("\n")[:-1]
    if len(lines) != len(docs):
        sys.exit(f"{name}: {len(lines)} results for {len(docs)} documents")
    return [json.loads(line) for line in lines]


def expectations(docs: list[tuple[str, bytes]], results: list[dict]) -> str:
    sys.path.insert(0, str(ROOT / "tools/toml"))
    from embed import literal

    out = ["""\
// Copyright (c) 2025 Callum Oakley
// SPDX-License-Identifier: MIT
//
// SPDX-FileCopyrightText: 2026 iFarbod
// Modified: what the crate json5 1.3.9 does with the documents of the json5-tests suite.
// See docs/THIRD_PARTY.md.

// generated by tools/json5/diff/diff.py --write, do not edit
// clang-format off

#include "json5/external/upstream.hpp"

namespace ib::json5::test::external
{

static constexpr UpstreamCase UPSTREAM[] = {
"""]
    for (path, _), res in zip(docs, results):
        ok = res["any"].startswith("ok: ")
        dump, text = (f"     {{\n{literal(t.encode())},\n        {len(t.encode())}}}"
                      for t in (res["dump"], res["any"].split(": ", 1)[1]))
        out.append(f'    {{"{path}", {str(ok).lower()},\n{dump},\n{text}}},\n')
    out.append("""\
};

auto upstream_cases() -> Slice<const UpstreamCase>
{
    return UPSTREAM;
}

}  // namespace ib::json5::test::external
""")
    return "".join(out)


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--mutations", type=int, default=40000)
    parser.add_argument("--floats", type=int, default=200000)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--show", type=int, default=5, help="how many differences of a kind are shown")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    rng = random.Random(args.seed)

    corpus = [(p.relative_to(TESTS).as_posix(), p.read_bytes()) for p in sorted(TESTS.glob("*/*"), key=lambda p: p.as_posix())
              if p.suffix in {".json", ".json5", ".js", ".txt"}]
    # the raw strings and the plain ones of the ported tests
    cases = []
    for source in ("de_test.cpp", "ser_test.cpp"):
        text = (ROOT / "src/ibx/json5" / source).read_text(encoding="utf-8")
        cases += re.findall(r'R"\((.*?)\)"', text, re.S) + re.findall(r'(?<!R)"((?:[^"\\\n]|\\["n])*)"', text)
    docs = corpus + [("chromium", (TESTDATA / "chromium_example.json5").read_bytes())]
    docs += [("case", c.replace('\\"', '"').encode()) for c in dict.fromkeys(cases)] + [("seed", s.encode()) for s in SEEDS]
    small = [d.decode() for _, d in docs if len(d) < 1000] + SEEDS * 5
    for i in range(args.mutations):
        doc = generate(rng) if i % 4 == 0 else rng.choice(small)
        docs.append((f"generated {i}", (mutate(rng, doc, rng.choice(small)) if i % 8 else doc).encode()))

    bits = b"".join(struct.pack("<Q", rng.getrandbits(64)) for _ in range(args.floats))
    bits += b"".join(struct.pack("<d", rng.randint(-10**6, 10**6) / 10 ** rng.randint(0, 6)) for _ in range(args.floats))
    bits += b"".join(struct.pack("<fI", rng.randint(-10**6, 10**6) / 10 ** rng.randint(0, 6), 0) for _ in range(args.floats))
    bits += b"".join(struct.pack("<Q", (e << 52) + d) for e in range(2048) for d in (0, 1, (1 << 52) - 1))
    (DRIVERS / "floats.bin").write_bytes(bits)

    parts = max(1, (os.cpu_count() or 4) // 4)
    size = -(-len(docs) // parts)
    results: dict[str, list[dict]] = {}
    lines: dict[tuple[str, str], list[str]] = {}
    with concurrent.futures.ThreadPoolExecutor(parts * 2) as pool:
        jobs = {n: [pool.submit(compare_documents, n, [d for _, d in docs[i * size : (i + 1) * size]], i) for i in range(parts)]
                for n in ("ib", "rust")}
        others = {(n, mode[0]): pool.submit(driver, n, *mode)
                  for n in ("ib", "rust") for mode in (("floats", str(DRIVERS / "floats.bin")), ("chars",))}
        for name, futures in jobs.items():
            results[name] = [r for f in futures for r in f.result()]
        for key, future in others.items():
            lines[key] = future.result().split("\n")

    if args.write:
        path = ROOT / "src/ibx/json5/external/upstream_test.cpp"
        path.parent.mkdir(exist_ok=True)
        path.write_text(expectations(corpus, results["rust"][: len(corpus)]), encoding="utf-8", newline="\n")
        print(f"wrote {path}")

    differences = collections.defaultdict(list)
    accepted: collections.Counter = collections.Counter()
    for (path, doc), ours, theirs in zip(docs, results["ib"], results["rust"]):
        for key in theirs.keys() | ours.keys():
            accepted[key] += str(theirs.get(key)).startswith("ok: ")
            if ours.get(key) != theirs.get(key):
                differences[key].append((f"{path}: {doc[:300]!r}", ours.get(key), theirs.get(key)))
    for mode in ("floats", "chars"):
        ours, theirs = lines["ib", mode], lines["rust", mode]
        if len(ours) != len(theirs):
            differences[mode].append(("number of lines", len(ours), len(theirs)))
        differences[mode] += [(f"line {i}", a, b) for i, (a, b) in enumerate(zip(ours, theirs)) if a != b]

    print(f"{len(docs)} documents, {accepted['any']} are valid, {len(lines['ib', 'floats']) - 1} pairs of floats, "
          f"{len(lines['ib', 'chars']) - 1} chars")
    print("documents that are valid for a type: " + ", ".join(f"{k} {n}" for k, n in sorted(accepted.items()) if k not in ("dump", "ignored")))
    failed = False
    for kind, items in sorted(differences.items()):
        if not items:
            continue
        failed = True
        print(f"== {kind}: {len(items)}")
        for what, ours, theirs in items[: args.show]:
            print(f"  {what}\n    ib:   {str(ours)[:400]!r}\n    rust: {str(theirs)[:400]!r}")
    print("there are differences" if failed else "no differences")
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
