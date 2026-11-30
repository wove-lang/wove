# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check canonical bytes and original definition boundaries in both writer modes."""

from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


# Require empty successful compiler streams and the probe's deliberate exit status.
def checked(command, root, expected=0):
	result = subprocess.run(command, cwd=root, capture_output=True, timeout=180)
	assert result.returncode == expected and not result.stdout and not result.stderr, (
		command, result.returncode, result.stdout, result.stderr)


# Exercise real graph preparation, guard bytes, short metadata, and prototype row identity.
def main():
	compiler = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	root = fixtures.parents[3]
	with TemporaryDirectory(prefix="wove-canonical-catalog-") as temporary:
		program = Path(temporary) / "probe"
		checked([compiler, "bin", fixtures / "probe.wove", "--jobs", "1", "-o", program], root)
		checked([program], root, 42)
	print("canonical bytes, original definition rows, guarded capacity, and private writer mode")


if __name__ == "__main__":
	main()
