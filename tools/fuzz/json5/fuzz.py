# SPDX-FileCopyrightText: 2026 iFarbod
#
# SPDX-License-Identifier: LicenseRef-Proprietary
"""Builds the fuzz targets of `ib::json5` with libFuzzer, AddressSanitizer and UBSan, and runs them.

usage: python tools/fuzz/json5/fuzz.py [--seconds 20] [--cxx clang++] [--define NAME] [target...]

The targets start with the documents of json5-tests. What they find is kept in build/fuzz/json5/corpus, an input that
fails in build/fuzz/json5.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import libfuzzer

TESTS = libfuzzer.ROOT / "src/ibx/json5/testdata/json5-tests"

if __name__ == "__main__":
    files = {p.relative_to(TESTS).as_posix(): p.read_bytes() for p in TESTS.rglob("*.js*")}
    sys.exit(libfuzzer.main("json5", __doc__, ["parser", "serde", "round_trip"], files))
