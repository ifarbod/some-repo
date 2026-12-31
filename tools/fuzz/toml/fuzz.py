# SPDX-FileCopyrightText: 2026 iFarbod
#
# SPDX-License-Identifier: LicenseRef-Proprietary
"""Builds the fuzz targets of the TOML crates with libFuzzer, AddressSanitizer and UBSan, and runs them.

usage: python tools/fuzz/toml/fuzz.py [--seconds 20] [--cxx clang++] [--define NAME] [target...]

The targets start with the documents of toml-test. What they find is kept in build/fuzz/toml/corpus, an input that
fails in build/fuzz/toml.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import libfuzzer

TESTS = libfuzzer.ROOT / "src/ibx/toml_parser/testdata/toml-test/tests"

if __name__ == "__main__":
    files = {p.relative_to(TESTS).as_posix(): p.read_bytes() for p in TESTS.rglob("*.toml")}
    sys.exit(libfuzzer.main("toml", __doc__, ["parser", "document", "serde"], files))
