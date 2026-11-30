# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check original body membership, rejected partial parts, and the shared seed subset."""

import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


# Require exact successful compiler streams and the fixture's deliberate exit status.
def checked(command, root, expected=0):
	result = subprocess.run(command, cwd=root, capture_output=True, timeout=180)
	assert result.returncode == expected and not result.stdout and not result.stderr, (
		command, result.returncode, result.stdout, result.stderr)


# Exercise the real renderer's malformed-table boundary and the seed-compatible pure membership constructor.
def main():
	compiler = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	root = fixtures.parents[3]
	clang = os.environ.get("CLANG", "clang")
	with TemporaryDirectory(prefix="wove-prepared-rows-") as temporary:
		directory = Path(temporary)
		# One bounded queue worker is sufficient for these synthetic API fixtures.
		for name in ("rows", "parts"):
			program = directory / name
			checked([compiler, "bin", fixtures / (name + ".wove"), "--jobs", "1", "-o", program], root)
			checked([program], root, 42)
		seed_source = directory / "seed.c"
		# Generate from the same ordinary seed frontend used by the repository's other source probes.
		with seed_source.open("wb") as output:
			result = subprocess.run([sys.executable, "tests/stage-2/emit_source_probe.py", "--make-deps",
				directory / "seed.d", fixtures / "seed.wove"], cwd=root, stdout=output,
				stderr=subprocess.PIPE, timeout=60)
		assert result.returncode == 0 and not result.stderr, result.stderr
		program = directory / "seed"
		checked([clang, "-std=c11", "-O1", "-fno-inline-functions", "-Wall", "-Wextra", "-Werror",
			seed_source, "runtime/wove_runtime.c", "-Iruntime", "-o", program], root)
		checked([program], root, 42)
	print("native nonempty/malformed rows and parts; empty-table seed smoke")


if __name__ == "__main__":
	main()
