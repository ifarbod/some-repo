# SPDX-FileCopyrightText: 2026 iFarbod
#
# SPDX-License-Identifier: LicenseRef-Proprietary
"""Builds the drivers of the JSON5 libraries into build/json5-compare, see README.md.

usage: python tools/bench/json5/build.py --ibx DIR [--cxx clang++] [--cargo cargo]

--ibx is the directory with the release libraries `ib` and `ibx` that xmake built.
"""

import argparse
import concurrent.futures
import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
OUT = ROOT / "build" / "json5-compare"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--ibx", type=Path, required=True)
    parser.add_argument("--cxx", default="clang++")
    parser.add_argument("--cargo", default="cargo")
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)

    windows = os.name == "nt"
    exe = ".exe" if windows else ""
    flags = ["-std=c++26", "-O3", "-DNDEBUG", f"-I{ROOT / 'src'}", f"-I{ROOT / 'src/ibx'}"]
    libs = [str(args.ibx / name) for name in (("ibx.lib", "ib.lib") if windows else ("libibx.a", "libib.a"))]
    if windows:
        flags += ["--target=x86_64-pc-windows-msvc", "-fms-runtime-lib=dll", "-DNOMINMAX", "-D_CRT_SECURE_NO_WARNINGS"]
        libs += [f"-l{lib}" for lib in ("ws2_32", "user32", "advapi32", "synchronization", "dbghelp", "bcrypt", "ntdll")]
    else:
        libs += ["-pthread", "-ldl"]
    commands = {
        "ib": [args.cxx, *flags, str(HERE / "ib.cpp"), *libs, "-o", str(OUT / f"ib{exe}")],
        "rust": [args.cargo, "build", "--release", "--locked", "--manifest-path", str(HERE / "rust/Cargo.toml"),
                 "--target-dir", str(OUT / "cargo")],
    }

    def build(name: str) -> tuple[str, int, str]:
        res = subprocess.run(commands[name], capture_output=True, text=True, check=False)
        if res.returncode == 0 and name == "rust":
            shutil.copy(OUT / "cargo/release" / f"json5-driver{exe}", OUT / f"rust{exe}")
        return name, res.returncode, res.stderr

    failed = False
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        for name, code, text in pool.map(build, commands):
            print(f"{name}: {'failed' if code else 'built'}\n{text if code else ''}".rstrip())
            failed |= code != 0
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
