# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check compiler-owned byte ranges and original Wove definition rows."""

from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


# Keep each real build and Wove assertion result independent of generated C syntax.
def checked(command, directory, expected=0):
	result = subprocess.run(command, cwd=directory, capture_output=True, timeout=180)
	assert result.returncode == expected and not result.stdout and not result.stderr, result


# Compile the surviving metadata fixtures through the caller's final compiler.
def main():
	compiler = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	root = fixtures.parents[3]
	with TemporaryDirectory(prefix="wove-emission-metadata-") as temporary:
		for source in (fixtures / "probe.wove", fixtures / "ranges.wove", fixtures.parent / "prepared/rows.wove"):
			program = Path(temporary) / source.stem
			checked([compiler, "bin", source, "--jobs", "1", "-o", program], root)
			checked([program], root, 42)
		program = Path(temporary) / "ranges-sanitized"
		checked([compiler, "bin", fixtures / "ranges.wove", "--jobs", "1", "-o", program,
			"--cflag=-O3", "--cflag=-fsanitize=address,undefined", "--cflag=-fno-omit-frame-pointer"], root)
		checked([program], root, 42)


if __name__ == "__main__":
	main()
