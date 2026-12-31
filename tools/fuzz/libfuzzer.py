# SPDX-FileCopyrightText: 2026 iFarbod
#
# SPDX-License-Identifier: LicenseRef-Proprietary
"""Builds the fuzz targets in a directory next to this file with libFuzzer, AddressSanitizer and UBSan, and runs them.

This is what toml/fuzz.py and json5/fuzz.py share.
"""

import argparse
import concurrent.futures
import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def main(name: str, doc: str, targets: list[str], seed_files: dict[str, bytes]) -> int:
    """`seed_files` are the documents that the targets start with"""
    out_dir = ROOT / "build" / "fuzz" / name
    parser = argparse.ArgumentParser(description=doc, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("target", nargs="*", default=targets)
    parser.add_argument("--seconds", type=int, default=20, help="for each target")
    parser.add_argument("--cxx", default="clang++")
    parser.add_argument("--define", action="append", default=[], help="IB_TOML_PRESERVE_ORDER for example")
    args = parser.parse_args()

    windows = os.name == "nt"
    flags = ["-std=c++26", "-O1", "-g", "-Isrc", "-Isrc/ibx", "-DNOMINMAX", "-fno-omit-frame-pointer"]
    flags += [f"-D{define}" for define in args.define]
    flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=undefined"]
    link = []
    if windows:
        # libFuzzer is built for the static C runtime
        flags += ["--target=x86_64-pc-windows-msvc"]
        link = [f"-l{lib}" for lib in ("ws2_32", "user32", "advapi32", "synchronization", "dbghelp", "bcrypt", "ntdll")]
        # the parsers recurse, and the frames are large with the sanitizers. it is 8 MB elsewhere
        link.append("-Wl,/STACK:67108864")
    else:
        link = ["-pthread", "-ldl"]

    # the benchmarks are not used, and their `cpuid` does not compile with AddressSanitizer on Windows
    skip = {"bench", "posix" if windows else "windows"}
    sources = [p for d in ("src/ib", "src/ibx") for p in sorted((ROOT / d).rglob("*.cpp"))
               if not p.name.endswith(("_test.cpp", "_bench.cpp")) and p.parent.name not in skip]
    objects = out_dir / "obj" / "-".join(args.define or ["default"])
    objects.mkdir(parents=True, exist_ok=True)

    def compile_one(path: Path) -> tuple[Path, str]:
        out = objects / (path.relative_to(ROOT).as_posix().replace("/", "_") + ".o")
        cmd = [args.cxx, *flags, "-fsanitize=fuzzer-no-link", "-c", str(path), "-o", str(out)]
        res = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, check=False)
        return out, res.stderr if res.returncode else ""

    with concurrent.futures.ThreadPoolExecutor(max(1, (os.cpu_count() or 4) // 2)) as pool:
        built = list(pool.map(compile_one, sources))
        mains = dict(zip(args.target, pool.map(compile_one, [ROOT / "tools/fuzz" / name / f"{t}.cpp" for t in args.target])))
    errors = [text for _, text in [*built, *mains.values()] if text]
    if errors:
        print("\n".join(errors))
        return 1

    response = out_dir / f"{objects.name}.rsp"
    response.write_text("\n".join(f'"{o.as_posix()}"' for o, _ in built), encoding="utf-8")
    seeds = out_dir / "seeds"
    seeds.mkdir(exist_ok=True)
    for path, content in seed_files.items():
        (seeds / path.replace("/", "_")).write_bytes(content)

    def run(target: str) -> tuple[str, int, str]:
        exe = out_dir / f"{target}-{objects.name}{'.exe' if windows else ''}"
        cmd = [args.cxx, *flags, "-fsanitize=fuzzer", str(mains[target][0]), f"@{response}", "-o", str(exe), *link]
        res = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, check=False)
        if res.returncode:
            return target, res.returncode, res.stderr
        corpus = out_dir / "corpus" / target
        corpus.mkdir(parents=True, exist_ok=True)
        env = dict(os.environ)
        if windows:
            # the runtime of AddressSanitizer is a DLL next to the compiler's libraries
            lib = subprocess.run([args.cxx, "-print-resource-dir"], capture_output=True, text=True, check=True).stdout.strip()
            env["PATH"] = str(Path(lib) / "lib" / "windows") + os.pathsep + env["PATH"]
        cmd = [str(exe), f"-max_total_time={args.seconds}", "-max_len=4096", f"-artifact_prefix={out_dir.as_posix()}/{target}-",
               str(corpus), str(seeds)]
        res = subprocess.run(cmd, env=env, capture_output=True, text=True, errors="replace", check=False)
        return target, res.returncode, res.stderr

    failed = 0
    with concurrent.futures.ThreadPoolExecutor(len(args.target)) as pool:
        for target, code, text in pool.map(run, args.target):
            lines = text.strip().splitlines()
            print(f"== {target}: exit {code}\n" + "\n".join(lines[-1:] if code == 0 else lines[-45:]))
            failed |= code != 0
    return int(failed)
