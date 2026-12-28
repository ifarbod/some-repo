# SPDX-FileCopyrightText: 2026 iFarbod
#
# SPDX-License-Identifier: LicenseRef-Proprietary
"""Runs the drivers that build.py made, and writes a table, see README.md.

usage: python tools/bench/toml/compare.py [--rounds 5] [--filter TEXT] [--json FILE]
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
OUT = ROOT / "build" / "toml-compare"
LIBRARIES = ["ib", "rust", "toml11", "tomlplusplus"]


def config(target: int) -> str:
    text = '# the manifest\n[package]\nname = "demo"\nversion = "0.1.0"\nedition = 2024\n'
    i = 0
    while len(text) < target:
        text += (f'\n[dependencies.crate-{i}]\nversion = "1.{i % 40}.0" # pinned\nfeatures = ["std", "alloc"]\n'
                 f"optional = {str(i % 3 == 0).lower()}\nweight = {i % 100}.5\nlimits = {{ low = {i}, high = {i * 2 + 1} }}\n")
        i += 1
    return text


def data(target: int) -> str:
    text, i = "", 0
    while len(text) < target:
        text += (f"[[rows]]\nid = {i}\nat = 1979-05-27T07:32:00Z\nvalues = [{i}, {i * 7}, {i * 7919}, {i * 31}, {i * 1009}, "
                 f"{i * 65537}]\nratios = [{i % 1000}.25, 6.626e-34, -0.01]\n")
        i += 1
    return text


def comments(target: int) -> str:
    text, i = "", 0
    while len(text) < target:
        text += ("# what the option below does, in a line that is as long as such lines are\n#   - and an item of a list\n\n"
                 f"option-{i} = {i}  # the default\n")
        i += 1
    return text


def escapes(target: int) -> str:
    text, i = "", 0
    while len(text) < target:
        text += f'"key \\"{i}\\"" = "C:\\\\dir\\t\\u00E9\\n\\"quoted\\" \\U0001F600"\n'
        i += 1
    return text


# the files cargo-*.toml are the manifests of upstream's benchmarks, build.py copies them
FIXTURES = {"config-64": (config, 64), "config-4k": (config, 4096), "config-256k": (config, 262144), "data-256k": (data, 262144),
            "comments-256k": (comments, 262144), "escapes-256k": (escapes, 262144)}
CASES = [("parse", "config-64"), ("parse", "cargo-cargo"), ("parse", "cargo-tokio"), ("parse", "cargo-web-sys"),
         ("parse", "config-4k"), ("parse", "config-256k"), ("parse", "data-256k"), ("parse", "comments-256k"),
         ("parse", "escapes-256k"), ("serialize", "config-256k"), ("serialize", "data-256k"), ("de", "data-256k"),
         ("ser", "data-256k"), ("access", "config-4k"), ("edit_parse", "cargo-cargo"), ("edit_parse", "cargo-web-sys"),
         ("edit_parse", "config-4k"), ("edit_parse", "config-256k"),
         ("edit_format", "config-256k"), ("edit_key", "config-4k"), ("edit_key", "config-256k")]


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
        (OUT / f"{name}.toml").write_text(make(size), encoding="utf-8", newline="\n")
    cases = [c for c in CASES if args.filter in "/".join(c)]
    times: dict[tuple[str, str, str], list[float]] = {}
    # one process at a time, and the libraries take turns, so that a slow moment of the machine hits all of them
    for _ in range(args.rounds):
        for op, fixture in cases:
            for library in libraries:
                if op.startswith("edit") and library not in ("ib", "rust"):
                    continue
                exe = OUT / (library + (".exe" if os.name == "nt" else ""))
                res = subprocess.run([str(exe), "bench", op, str(OUT / f"{fixture}.toml")], capture_output=True, text=True, check=True)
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
