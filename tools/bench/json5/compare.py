# SPDX-FileCopyrightText: 2026 iFarbod
#
# SPDX-License-Identifier: LicenseRef-Proprietary
"""Runs the drivers that build.py made, and writes a table, see README.md.

usage: python tools/bench/json5/compare.py [--rounds 5] [--filter TEXT] [--json FILE]
"""

import argparse
import json
import os
import platform
import statistics
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "build" / "json5-compare"
LIBRARIES = ["ib", "json5", "serde_json"]


def config(target: int) -> str:
    """what a person writes"""
    text = "// the manifest\n{\n  package: { name: 'demo', version: '0.1.0', edition: 2024 },\n"
    i = 0
    while len(text) < target:
        text += (f"  'crate-{i}': {{\n    version: '1.{i % 40}.0', // pinned\n    features: ['std', \"alloc\"],\n"
                 f"    optional: {str(i % 3 == 0).lower()},\n    weight: {i % 100}.5,\n    limits: {{ low: {i}, high: 0x{i * 2 + 1:x} }},\n  }},\n")
        i += 1
    return text + "}\n"


def data(target: int) -> str:
    """JSON, for the other libraries too"""
    rows, size, i = [], 0, 0
    while size < target:
        rows.append(f'{{"id": {i}, "name": "row {i}", "values": [{i}, {i * 7}, {i * 7919}, {i * 31}, {i * 1009}, {i * 65537}], '
                    f'"ratios": [{i % 1000}.25, 6.626e-34, -0.01]}}')
        size += len(rows[-1])
        i += 1
    return '{"rows": [' + ",\n".join(rows) + "]}\n"


def comments(target: int) -> str:
    text, i = "{\n", 0
    while len(text) < target:
        text += ("  // what the option below does, in a line that is as long as such lines are\n  /* - and an item of a list */\n\n"
                 f"  option_{i}: {i},  // the default\n")
        i += 1
    return text + "}\n"


def escapes(target: int) -> str:
    items, size, i = [], 0, 0
    while size < target:
        items.append(f'"key \\"{i}\\"": "C:\\\\dir\\t\\u00E9\\n\\"quoted\\" \\uD83D\\uDE00"')
        size += len(items[-1])
        i += 1
    return "{" + ",\n".join(items) + "}\n"


# chromium.json5 is the document of upstream's tests
FIXTURES = {"config-64": (config, 64), "config-4k": (config, 4096), "config-256k": (config, 262144), "data-4k": (data, 4096),
            "data-256k": (data, 262144), "comments-256k": (comments, 262144), "escapes-256k": (escapes, 262144)}
CASES = [("parse", "config-64"), ("parse", "config-4k"), ("parse", "config-256k"), ("parse", "chromium"), ("parse", "data-4k"),
         ("parse", "data-256k"), ("parse", "comments-256k"), ("parse", "escapes-256k"), ("skip", "config-256k"),
         ("skip", "data-256k"), ("serialize", "config-256k"), ("serialize", "chromium"), ("serialize", "data-256k"),
         ("serialize", "escapes-256k"), ("de", "data-256k"), ("ser", "data-256k")]


def time_text(ns: float) -> str:
    return f"{ns:.1f} ns" if ns < 1e3 else f"{ns / 1e3:.1f} us" if ns < 1e6 else f"{ns / 1e6:.2f} ms"


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--rounds", type=int, default=5)
    parser.add_argument("--filter", default="")
    parser.add_argument("--libraries", default=",".join(LIBRARIES))
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    libraries = args.libraries.split(",")

    for name, (make, size) in FIXTURES.items():
        (OUT / f"{name}.json5").write_text(make(size), encoding="utf-8", newline="\n")
    chromium = ROOT / "src/ibx/json5/testdata/chromium_example.json5"
    (OUT / "chromium.json5").write_bytes(chromium.read_bytes())
    cases = [c for c in CASES if args.filter in "/".join(c)]
    times: dict[tuple[str, str, str], list[float]] = {}
    # one process at a time, and the libraries take turns, so that a slow moment of the machine hits all of them
    for _ in range(args.rounds):
        for op, fixture in cases:
            for library in libraries:
                exe = OUT / (("ib" if library == "ib" else "rust") + (".exe" if os.name == "nt" else ""))
                mode = "bench-serde-json" if library == "serde_json" else "bench"
                res = subprocess.run([str(exe), mode, op, str(OUT / f"{fixture}.json5")], capture_output=True, text=True, check=True)
                if res.stdout.strip() != "none":
                    times.setdefault((op, fixture, library), []).append(float(res.stdout))

    print(f"{platform.platform()}, {platform.processor()}, {args.rounds} runs each: the median (and half the spread)\n")
    print(f"| Operation | {' | '.join(libraries)} |\n| --- |{' --- |' * len(libraries)}")
    for op, fixture in cases:
        row = []
        for library in libraries:
            runs = times.get((op, fixture, library))
            if not runs:
                row.append("")
                continue
            median = statistics.median(runs)
            row.append(f"{time_text(median)} (±{(max(runs) - min(runs)) / 2 / median * 100:.0f}%)")
        print(f"| {op} {fixture} | {' | '.join(row)} |")
    if args.json:
        args.json.write_text(json.dumps({"/".join(k): v for k, v in times.items()}, indent=1), encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
