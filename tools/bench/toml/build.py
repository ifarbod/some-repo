# SPDX-FileCopyrightText: 2026 iFarbod
#
# SPDX-License-Identifier: LicenseRef-Proprietary
"""Builds the drivers of the TOML libraries into build/toml-compare, see README.md.

usage: python tools/bench/toml/build.py --ibx DIR [--cxx clang++] [--cargo cargo] [--toml11 DIR]
       [--tomlplusplus DIR] [--toml-rs DIR]

--ibx is the directory with the release libraries `ib` and `ibx` that xmake built. The other libraries are fetched at
their pinned commits, unless a checkout is given.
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
OUT = ROOT / "build" / "toml-compare"

PINS = {
    "toml-rs": ("https://github.com/toml-rs/toml", "v0.25.22", "4e78d0dd506df435fd16f08224f5d4d746c79b25"),
    "toml11": ("https://github.com/ToruNiina/toml11", "v4.4.0", "be08ba2be2a964edcdb3d3e3ea8d100abc26f286"),
    "tomlplusplus": ("https://github.com/marzer/tomlplusplus", "v3.4.0", "30172438cee64926dc41fdd9c11fb3ba5b2ba9de"),
}


def fetch(name: str, given: Path | None) -> Path:
    url, tag, commit = PINS[name]
    path = given or OUT / name
    if not path.exists():
        subprocess.run(["git", "clone", "-q", "--depth", "1", "--branch", tag, url, str(path)], check=True)
    head = subprocess.run(["git", "-C", str(path), "rev-parse", "HEAD"], capture_output=True, text=True, check=True)
    if head.stdout.strip() != commit:
        sys.exit(f"{path} is not at the pinned commit {commit}")
    return path


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--ibx", type=Path, required=True)
    parser.add_argument("--cxx", default="clang++")
    parser.add_argument("--cargo", default="cargo")
    parser.add_argument("--toml11", type=Path)
    parser.add_argument("--tomlplusplus", type=Path)
    parser.add_argument("--toml-rs", type=Path, help="only for the manifests of its benchmarks")
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)

    windows = os.name == "nt"
    exe = ".exe" if windows else ""
    flags = ["-O3", "-DNDEBUG", f"-I{HERE}"]
    libs = [str(args.ibx / name) for name in (("ibx.lib", "ib.lib") if windows else ("libibx.a", "libib.a"))]
    if windows:
        flags += ["--target=x86_64-pc-windows-msvc", "-fms-runtime-lib=dll", "-DNOMINMAX", "-D_CRT_SECURE_NO_WARNINGS"]
        libs += [f"-l{lib}" for lib in ("ws2_32", "user32", "advapi32", "synchronization", "dbghelp", "bcrypt", "ntdll")]
    else:
        libs += ["-pthread", "-ldl"]

    toml11 = fetch("toml11", args.toml11)
    tomlplusplus = fetch("tomlplusplus", args.tomlplusplus)
    for path in (fetch("toml-rs", args.toml_rs) / "crates/benchmarks/src").glob("Cargo.*.toml"):
        shutil.copy(path, OUT / f"{path.stem.lower().replace('.', '-')}.toml")
    jobs = {
        "ib": [args.cxx, "-std=c++26", *flags, f"-I{ROOT / 'src'}", f"-I{ROOT / 'src/ibx'}", str(HERE / "ib.cpp"), *libs],
        "toml11": [args.cxx, "-std=c++20", *flags, f"-I{toml11 / 'single_include'}", str(HERE / "toml11.cpp")],
        "tomlplusplus": [args.cxx, "-std=c++20", *flags, f"-I{tomlplusplus / 'include'}", str(HERE / "tomlplusplus.cpp")],
    }

    def build(name: str) -> tuple[str, str]:
        if name == "rust":
            cmd = [args.cargo, "build", "--release", "--locked", "--manifest-path", str(HERE / "rust/Cargo.toml"),
                   "--target-dir", str(OUT / "cargo")]
        else:
            cmd = [*jobs[name], "-o", str(OUT / f"{name}{exe}")]
        res = subprocess.run(cmd, capture_output=True, text=True, check=False)
        if res.returncode == 0 and name == "rust":
            shutil.copy(OUT / "cargo/release" / f"toml-driver{exe}", OUT / f"rust{exe}")
        return name, res.stderr if res.returncode else ""

    failed = False
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for name, text in pool.map(build, [*jobs, "rust"]):
            print(f"{name}: {'failed' if text else 'built'}\n{text}".rstrip())
            failed |= bool(text)
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
