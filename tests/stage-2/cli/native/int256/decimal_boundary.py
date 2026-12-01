# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Run the shared library-consumer recipe after the real native 256-bit gate."""

import os
from pathlib import Path
import subprocess
import sys


# Stable test exports let Clang consume the generated public header directly.
def check_decimal_boundaries(compiler, clang):
	directory = Path(__file__).resolve().parent
	subprocess.run([sys.executable, directory.parent / "library/check.py", compiler,
		directory / "decimal-boundary.jsonc"],
		env={**os.environ, "CLANG": clang[0], "WOVE_TEST_CLANG": clang[0]}, check=True)
