# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import os
from pathlib import Path
import subprocess
import sys


sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check_macro_modes import numeric_facts

# Run rejection cases everywhere and execute bridge cases on a native binary128 target.
def main():
	directory = Path(__file__).resolve().parent
	compiler = Path(sys.argv[1]).resolve()
	check = [sys.executable, str(directory.parent / "check.py"), str(compiler)]
	clang = [os.environ.get("WOVE_TEST_CLANG", "clang")]
	env = {**os.environ, "CLANG": clang[0]}
	subprocess.run([*check, directory / "unavailable.tsv"], env=env, check=True)
	facts = numeric_facts(clang)
	long_double_quad = facts["__LDBL_MANT_DIG__"] == 113
	extension_quad = facts["__SIZEOF_FLOAT128__"] > 0
	# Either prototype spelling can provide the target ABI.
	if not (long_double_quad or extension_quad):
		return
	subprocess.run([*check, directory / "supported.tsv"], env=env, check=True)
	# Run the narrower format combinations when the target supports each ABI.
	if facts["__LDBL_MANT_DIG__"] == 64:
		subprocess.run([*check, directory / "extended.tsv"], env=env, check=True)
	if facts["__FLT16_MANT_DIG__"] == 11:
		subprocess.run([*check, directory / "half.tsv"], env=env, check=True)


if __name__ == "__main__":
	main()
